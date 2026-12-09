/*=============================================================================
	UnJobs.h: Bounded worker pool for independent render work.

	Ownership rules (enforced by the call sites, documented here):
	  * a range callback may read frame/world data that the main thread is not
	    mutating, and may write only the disjoint output slots named by User;
	  * it must not allocate from GMem/GDynMem, call the script VM, touch the
	    audio mixer, record renderer commands, or write a renderer-owned image;
	  * work that needs any of those stays on the caller's serial path.
=============================================================================*/

#ifndef KHG_UNJOBS_H
#define KHG_UNJOBS_H

#include "Core.h"

// Compile-time only: the shipped release builds the worker pool. The 0 value
// exists solely for an A/B or bisection build and is never selected at runtime.
#ifndef KHG_JOBS
#define KHG_JOBS 1
#endif

// Bounded look-before-sleep. A worker that just finished a chunk looks at the
// live flag this many pause iterations before it parks, and the producer looks
// at the done count this many before it sleeps. 0 = park immediately. The
// spin never decides what runs, only whether to pay a futex sleep.
#ifndef KHG_JOB_SPIN
#define KHG_JOB_SPIN 2000
#endif

// Ranges below this many items run on the caller without publishing a batch.
// The measured KHG render jobs are 2.35/frame with ~57 us latency; waking two
// workers for a sub-threshold range costs a futex pair and scheduler round trip
// for less work than the wake. 0 forces every range through the EF2 pool A/B.
#ifndef KHG_JOB_MIN_ITEMS
#define KHG_JOB_MIN_ITEMS 4096
#endif

// Compile-time worker count; -1 = min(3, cores-1). A non-negative value is an
// A/B build knob only.
#ifndef KHG_JOB_WORKERS
#define KHG_JOB_WORKERS -1
#endif

// Compile-time worker stack size in KB. The job callbacks are shallow; a
// smaller stack cuts the pool's virtual footprint and first-touch pages.
#ifndef KHG_JOB_STACK_KB
#define KHG_JOB_STACK_KB 512
#endif

// Compile-time affinity experiment (0 = scheduler decides). Off in release:
// unpinned workers let the scheduler follow thermal/priority policy.
#ifndef KHG_JOB_AFFINITY
#define KHG_JOB_AFFINITY 0
#endif

// Range callback: fill [Begin,End) only; ranges are disjoint and exactly-once.
typedef void (*FKhgJobRangeFn)( int Begin, int End, void* User );

// True when the compile gate is on and the pool started. Callers keep a serial
// path for the small-range/nested case and for a device that refuses threads.
CORE_API bool KhgJobsEnabled();

// Number of worker threads (0 when jobs are disabled or unavailable).
CORE_API int KhgJobWorkers();

// True on a pool worker thread. Used by ownership checks in shared subsystems.
CORE_API bool KhgIsJobWorker();

// True while a real (not inline) parallel range is executing. Object-table and
// name-table mutation assert against this in debug: a job may read the world,
// never intern a name or allocate/register an object.
CORE_API bool KhgInJobPhase();

// Run Fn over [Begin,End) in Grain-sized chunks on the caller plus at most
// KhgJobWorkers() workers. Falls back to one inline call when disabled, when
// the range is too small to amortise dispatch, or when called re-entrantly.
CORE_API void KhgParallelFor( int Begin, int End, int Grain, FKhgJobRangeFn Fn, void* User );

#endif // KHG_UNJOBS_H
