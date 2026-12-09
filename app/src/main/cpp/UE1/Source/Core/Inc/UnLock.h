/*=============================================================================
	UnLock.h: tiny spin lock for hot sharded hash bins.

	These bins are held for a short comparison/traversal only. A spin lock
	avoids a futex wake on the game/render/worker path; the holder never calls
	the script VM, allocates, or logs while the bin is held.
=============================================================================*/

#ifndef KHG_UNLOCK_H
#define KHG_UNLOCK_H

#include <atomic>

class FKhgSpinLock
{
public:
	void Lock()
	{
		while( Flag.test_and_set( std::memory_order_acquire ) )
		{
#if defined(__aarch64__) || defined(__arm__)
			__asm__ __volatile__( "yield" ::: "memory" );
#elif defined(__x86_64__) || defined(__i386__)
			__asm__ __volatile__( "pause" ::: "memory" );
#else
			std::atomic_signal_fence( std::memory_order_seq_cst );
#endif
		}
	}
	void Unlock()
	{
		Flag.clear( std::memory_order_release );
	}
private:
	std::atomic_flag Flag = ATOMIC_FLAG_INIT;
};

class FKhgSpinGuard
{
public:
	explicit FKhgSpinGuard( FKhgSpinLock& InLock ) : Lock( InLock ) { Lock.Lock(); }
	~FKhgSpinGuard() { Lock.Unlock(); }
private:
	FKhgSpinLock& Lock;
	FKhgSpinGuard( const FKhgSpinGuard& );
	FKhgSpinGuard& operator=( const FKhgSpinGuard& );
};

#endif // KHG_UNLOCK_H
