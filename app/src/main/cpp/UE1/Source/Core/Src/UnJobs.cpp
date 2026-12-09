/*=============================================================================
	UnJobs.cpp: Bounded worker pool for independent render work.

	The pool is deliberately small (caller + up to 3 workers) and is used only
	for work whose inputs are read-only and whose outputs are disjoint array
	slots. Workers never allocate from GMem/GDynMem, touch UObjects' script
	state, the audio mixer, or renderer state; a caller that cannot preserve
	that rule must stay on the serial path.

	Wake policy follows the EF2 7d4d060 lesson rather than a blind broadcast:
	  * a worker that finished a chunk looks at a mutex-published live flag for
	    a bounded number of pause iterations before it parks;
	  * the producer looks at the done count before it parks;
	  * only workers that are actually parked are signalled, and every worker
	    participates in the batch so the done count is exact;
	  * the last worker to finish signals the producer once.
	Chunks are claimed under the same mutex as the state transitions, so every
	index is visited exactly once and no chunk atomic is shared between workers.
	The one status flag that is polled without the mutex only decides whether to
	sleep, never what work to run.
=============================================================================*/

#include "CorePrivate.h"
#include "UnJobs.h"

#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <exception>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

#if defined(__linux__) || defined(__ANDROID__)
#include <pthread.h>
#include <sched.h>
#include <unistd.h>
#endif

namespace
{
	thread_local bool TlsIsWorker = false;
	thread_local bool TlsInJob = false;
	std::atomic<int>  GKhgJobPhase { 0 };

	inline void CpuPause()
	{
#if defined(__aarch64__) || defined(__arm__)
		__asm__ __volatile__( "yield" ::: "memory" );
#elif defined(__x86_64__) || defined(__i386__)
		__asm__ __volatile__( "pause" ::: "memory" );
#else
		std::atomic_signal_fence( std::memory_order_seq_cst );
#endif
	}

	// Compile-time experiment only; the release build leaves placement to the
	// scheduler (thermal/cpuset policy on Android can make a static guess wrong).
	void ApplyWorkerAffinity( int WorkerIndex, int NumWorkers )
	{
#if KHG_JOB_AFFINITY && (defined(__linux__) || defined(__ANDROID__))
		int CpuList[16];
		int Count = 0;
		long Hw = sysconf( _SC_NPROCESSORS_ONLN );
		if( Hw <= 1 )
			return;
		for( int i = 0; i < NumWorkers && Count < 16; i++ )
		{
			int Cpu = (int)Hw - 1 - i;
			if( Cpu > 0 )
				CpuList[Count++] = Cpu;
		}
		if( Count <= 0 )
			return;
		cpu_set_t Set;
		CPU_ZERO( &Set );
		for( int i = 0; i < Count; i++ )
			CPU_SET( CpuList[i], &Set );
		sched_setaffinity( 0, sizeof(Set), &Set );
		(void)WorkerIndex;
#else
		(void)WorkerIndex;
		(void)NumWorkers;
#endif
	}
}

class FKhgJobPool
{
public:
	FKhgJobPool()
	{
		INT Requested = KHG_JOB_WORKERS;
		INT Hw = (INT)std::thread::hardware_concurrency();
		if( Requested < 0 )
			Requested = Hw > 1 ? Min( KHG_RENDER_THREAD ? 2 : 3, Hw - 1 ) : 0;
		Requested = Clamp( Requested, 0, 8 );
		if( Requested <= 0 )
			return;

		SpinIters = KHG_JOB_SPIN;

		int StackKb = Clamp( KHG_JOB_STACK_KB, 128, 4096 );

		try
		{
			Slots.reserve( Requested );
			NumWorkers = Requested;
			for( INT i = 0; i < Requested; i++ )
			{
				std::unique_ptr<FWorkerSlot> Slot( new FWorkerSlot() );
				Slot->Index = i;
				Slot->Owner = this;
#if defined(__linux__) || defined(__ANDROID__)
				pthread_attr_t Attr;
				pthread_attr_init( &Attr );
				if( StackKb > 0 )
					pthread_attr_setstacksize( &Attr, (size_t)StackKb * 1024 );
				int Rc = pthread_create( &Slot->Thread, &Attr, &FKhgJobPool::WorkerThreadEntry, Slot.get() );
				pthread_attr_destroy( &Attr );
				if( Rc != 0 )
					throw std::runtime_error( "pthread_create failed" );
				Slot->ThreadValid = true;
				char Name[16];
				snprintf( Name, sizeof(Name), "KHGJob%d", (int)i );
				pthread_setname_np( Slot->Thread, Name );
#else
				Slot->Thread = std::thread( &FKhgJobPool::WorkerThreadEntry, this, Slot.get() );
#endif
				Slots.push_back( std::move( Slot ) );
			}
		}
		catch( ... )
		{
			// A device that refuses threads keeps the original serial path.
			{
				std::lock_guard<std::mutex> Lock( Mutex );
				Shutdown.store( true, std::memory_order_release );
			}
			for( std::unique_ptr<FWorkerSlot>& Slot : Slots )
			{
				WakeSlot( Slot.get() );
#if defined(__linux__) || defined(__ANDROID__)
				if( Slot->ThreadValid )
					pthread_join( Slot->Thread, nullptr );
#else
				if( Slot->Thread.joinable() )
					Slot->Thread.join();
#endif
			}
			Slots.clear();
			NumWorkers = 0;
		}
	}

	~FKhgJobPool()
	{
		{
			std::lock_guard<std::mutex> Lock( Mutex );
			Shutdown = true;
		}
		for( std::unique_ptr<FWorkerSlot>& Slot : Slots )
		{
			WakeSlot( Slot.get() );
#if defined(__linux__) || defined(__ANDROID__)
			if( Slot->ThreadValid )
				pthread_join( Slot->Thread, nullptr );
#else
			if( Slot->Thread.joinable() )
				Slot->Thread.join();
#endif
		}
	}

	INT NumWorkers = 0;

	void ParallelFor( int Begin, int End, int Grain, FKhgJobRangeFn Fn, void* User )
	{
		if( !Fn || Begin >= End )
			return;
		if( End - Begin < KHG_JOB_MIN_ITEMS )
		{
			Fn( Begin, End, User );
			return;
		}
		if( NumWorkers <= 0 || End - Begin < Grain * 2 || TlsInJob )
		{
			Fn( Begin, End, User );
			return;
		}

		FWorkerSlot* WakeList[8];
		int WakeCount = 0;
		{
			std::unique_lock<std::mutex> Lock( Mutex );

			// A concurrent caller (not a nested job) must not publish a second
			// batch over the first; it runs inline, which is the serial path.
			if( InFlight || Shutdown.load( std::memory_order_acquire ) )
			{
				Lock.unlock();
				Fn( Begin, End, User );
				return;
			}

			InFlight   = true;
			GKhgJobPhase.store( 1, std::memory_order_release );
			JobBegin   = Begin;
			JobEnd     = End;
			JobGrain   = Grain > 0 ? Grain : 1;
			JobFn      = Fn;
			JobUser    = User;
			ChunkCount = ( End - Begin + JobGrain - 1 ) / JobGrain;
			NextChunk  = 0;
			PendingChunks = ChunkCount;
			Running    = true;
			JobError   = nullptr;
			Abort      = false;
			Live.store( 1, std::memory_order_release );

			// EF2 7d4d060: wake only what the batch can feed and only workers that
			// are actually parked. The census is under Mutex, so it cannot be stale;
			// an awake worker returns for a chunk by itself, and a worker that parks
			// after this point re-checks Running under the mutex.
			int ToWake = Min( NumWorkers, ChunkCount );
			if( ToWake > ParkedCount )
				ToWake = ParkedCount;
			for( std::unique_ptr<FWorkerSlot>& Slot : Slots )
			{
				if( WakeCount >= ToWake || WakeCount >= 8 )
					break;
				if( Slot->Parked )
					WakeList[WakeCount++] = Slot.get();
			}
		}

		for( int i = 0; i < WakeCount; i++ )
			WakeSlot( WakeList[i] );

		// The caller is a worker too; ranges are claimed with the same mutex.
		bool CallerError = false;
		RunChunks( CallerError );

		bool Done = false;
		// EF2 7d4d060: look for the batch to close before parking on done.
		if( Live.load( std::memory_order_acquire ) )
		{
			int Spins = SpinIters;
			while( Spins-- > 0 )
			{
				if( !Live.load( std::memory_order_acquire ) )
				{
					Done = true;
					break;
				}
				CpuPause();
			}
		}
		{
			std::unique_lock<std::mutex> Lock( Mutex );
			if( !Running )
				Done = true;
			else
			{
				ProducerWaiting++;
				DoneCv.wait( Lock, [&] { return !Running || Shutdown.load( std::memory_order_acquire ); } );
				ProducerWaiting--;
				Done = true;
			}

			InFlight = false;
			Live.store( 0, std::memory_order_release );
			GKhgJobPhase.store( 0, std::memory_order_release );
			(void)CallerError;
			if( JobError )
			{
				std::exception_ptr Error = JobError;
				JobError = nullptr;
				Lock.unlock();
				std::rethrow_exception( Error );
			}
		}
	}

private:
	struct alignas(64) FWorkerSlot
	{
		std::condition_variable	Cv;
#if defined(__linux__) || defined(__ANDROID__)
		pthread_t				Thread = 0;
		bool					ThreadValid = false;
#else
		std::thread				Thread;
#endif
		FKhgJobPool*			Owner = nullptr;
		int						Index = 0;
		bool					Parked = false;
	};

#if defined(__linux__) || defined(__ANDROID__)
	static void* WorkerThreadEntry( void* Arg )
	{
		FWorkerSlot* Slot = (FWorkerSlot*)Arg;
		Slot->Owner->WorkerLoop( Slot );
		return nullptr;
	}
#else
	static void WorkerThreadEntry( FKhgJobPool* Pool, FWorkerSlot* Slot )
	{
		Pool->WorkerLoop( Slot );
	}
#endif

	void WakeSlot( FWorkerSlot* Slot )
	{
		if( Slot )
			Slot->Cv.notify_one();
	}

	// The chunk that takes PendingChunks to zero closes the batch. Called with
	// Mutex held. Signals answer the park census, so no futex_wake is issued to
	// nobody.
	void FinishChunkLocked()
	{
		if( !Running )
			return;
		if( --PendingChunks > 0 )
			return;
		Running = false;
		Live.store( 0, std::memory_order_release );
		if( ProducerWaiting )
			DoneCv.notify_one();
	}

	// Claim and run chunks until the batch is empty, aborted, or shut down.
	// Every claim is under Mutex (EF2 7d4d060), so the range remains exactly-once.
	void RunChunks( bool& CaughtError )
	{
		for( ;; )
		{
			int ChunkBegin = 0, ChunkEnd = 0;
			{
				std::unique_lock<std::mutex> Lock( Mutex );
				if( Shutdown.load( std::memory_order_acquire ) || Abort || !Running )
					return;

				if( NextChunk >= ChunkCount )
				{
					// Our share is handed out. Return to WorkerLoop, which parks
					// until the next batch (FinishChunk closes the current one).
					return;
				}

				const int Chunk = NextChunk++;
				ChunkBegin = JobBegin + Chunk * JobGrain;
				ChunkEnd   = Min( ChunkBegin + JobGrain, JobEnd );
			}

			TlsInJob = true;
			try
			{
				JobFn( ChunkBegin, ChunkEnd, JobUser );
			}
			catch( ... )
			{
				TlsInJob = false;
				std::lock_guard<std::mutex> Lock( Mutex );
				if( !JobError )
					JobError = std::current_exception();
				Abort = true;
				PendingChunks = 0;
				Running = false;
				Live.store( 0, std::memory_order_release );
				if( ProducerWaiting )
					DoneCv.notify_one();
				CaughtError = true;
				return;
			}
			TlsInJob = false;

			{
				std::lock_guard<std::mutex> Lock( Mutex );
				FinishChunkLocked();
			}
		}
	}

	void WorkerLoop( FWorkerSlot* Slot )
	{
		TlsIsWorker = true;
		ApplyWorkerAffinity( Slot->Index, NumWorkers );

		for( ;; )
		{
			// EF2 7d4d060: look for the next batch before sleeping. This is the
			// only unguarded read; it decides whether to sleep, never what chunk
			// to run. A stale read can cost a park, nothing else.
			int Spins = 0;
			for( ; Spins < SpinIters; Spins++ )
			{
				if( Live.load( std::memory_order_acquire ) || Shutdown.load( std::memory_order_acquire ) )
					break;
				CpuPause();
			}

			std::unique_lock<std::mutex> Lock( Mutex );
			while( !Shutdown.load( std::memory_order_acquire ) && !( Running && NextChunk < ChunkCount ) )
			{
				Slot->Parked = true;
				ParkedCount++;
				// A worker with no chunk left parks here, not on a separate idle
				// condition: it is not needed to close this batch, and the next
				// publish increments NextChunk/resets the range and wakes it.
				Slot->Cv.wait( Lock, [&] { return Shutdown.load( std::memory_order_acquire ) || ( Running && NextChunk < ChunkCount ); } );
				ParkedCount--;
				Slot->Parked = false;
			}
			if( Shutdown.load( std::memory_order_acquire ) )
				return;
			Lock.unlock();

			bool CaughtError = false;
			RunChunks( CaughtError );
		}
	}

	std::mutex					Mutex;
	std::condition_variable		DoneCv;
	std::vector<std::unique_ptr<FWorkerSlot>> Slots;

	alignas(64) int				JobBegin = 0;
	int							JobEnd = 0;
	int							JobGrain = 1;
	int							ChunkCount = 0;
	int							NextChunk = 0;
	int							PendingChunks = 0;
	bool						Running = false;
	int							ProducerWaiting = 0;
	int							ParkedCount = 0;
	FKhgJobRangeFn				JobFn = nullptr;
	void*						JobUser = nullptr;
	bool						InFlight = false;
	std::atomic<bool>			Shutdown { false };
	bool						Abort = false;
	std::exception_ptr			JobError;

	alignas(64) std::atomic<uint32_t> Live { 0 };

	int							SpinIters = KHG_JOB_SPIN;
};

static FKhgJobPool& KhgJobPool()
{
	// Process-lifetime pool: workers park between jobs and are joined by the
	// function-local static destructor at exit, so shutdown is deterministic.
	static FKhgJobPool Pool;
	return Pool;
}

CORE_API bool KhgJobsEnabled()
{
#if KHG_JOBS
	static const bool Enabled = KhgJobPool().NumWorkers > 0;
	return Enabled;
#else
	return false;
#endif
}

CORE_API int KhgJobWorkers()
{
#if KHG_JOBS
	return KhgJobPool().NumWorkers;
#else
	return 0;
#endif
}

CORE_API bool KhgIsJobWorker()
{
	return TlsIsWorker;
}

CORE_API bool KhgInJobPhase()
{
	return GKhgJobPhase.load( std::memory_order_acquire ) != 0;
}

CORE_API void KhgParallelFor( int Begin, int End, int Grain, FKhgJobRangeFn Fn, void* User )
{
#if KHG_JOBS
	if( !KhgJobsEnabled() || TlsInJob )
	{
		if( Fn && Begin < End )
			Fn( Begin, End, User );
		return;
	}
	KhgJobPool().ParallelFor( Begin, End, Grain, Fn, User );
#else
	if( Fn && Begin < End )
		Fn( Begin, End, User );
#endif
}
