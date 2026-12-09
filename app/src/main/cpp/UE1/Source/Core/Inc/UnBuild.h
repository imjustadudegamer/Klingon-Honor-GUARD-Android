/*=============================================================================
	UnBuild.h: Unreal build settings.
	Copyright 1997 Epic MegaGames, Inc. This software is a trade secret.
=============================================================================*/

/*-----------------------------------------------------------------------------
	Major build options.
-----------------------------------------------------------------------------*/

// 1 = the full scene draw/traversal/recording runs on a dedicated render
// thread; the producer waits at the frame handoff. 0 = execute Draw on the
// producer, an A/B build only.
#ifndef KHG_RENDER_THREAD
#define KHG_RENDER_THREAD 1
#endif

// 1 = compile the FXAA postprocess and default it on (visual setting FXAA=False
// disables it). 0 = A/B build with no FXAA pass at all.
#ifndef KHG_FXAA
#define KHG_FXAA 1
#endif

// 1 = the producer resumes after scene/HUD recording and the render thread
// runs the postprocess/submit/present tail while simulation continues. 0 = the
// producer waits for the whole draw (the previous frame barrier).
#ifndef KHG_OVERLAP_TAIL
#define KHG_OVERLAP_TAIL 1
#endif

// Upper bound for FMemCache's byte budget. Retail's 50 MB ini value costs
// ~12.5k first-touch minor faults on a mobile device; 32 MB keeps the working
// set without the unused tail. Compile-time A/B only (no runtime fallback).
#ifndef KHG_CACHE_SIZE_MEGS
#define KHG_CACHE_SIZE_MEGS 32
#endif

// Android engine-side frame cap. This is NOT a vsync/FIFO re-enable: the
// Android swapchain stays IMMEDIATE (UseVSync=0) and this only prevents the
// main loop from outrunning the 60 Hz budget when a frame finishes early.
#ifndef KHG_FRAME_CAP_FPS
#define KHG_FRAME_CAP_FPS 60
#endif
#ifndef KHG_FRAME_CAP_SPIN_US
#define KHG_FRAME_CAP_SPIN_US 500
#endif

// Scheduling class for the two frame-critical threads. KHGRender records,
// submits and presents; SDLThread drives the frame. A lower nice keeps system
// daemons and the app's own incidental threads (binder, JIT, HWUI) from
// preempting them mid-frame. Negative nice needs no privilege on Android
// (zygote sets RLIMIT_NICE 40); if the kernel refuses, the call is a no-op and
// the thread keeps its inherited priority, so there is no fallback path and no
// behaviour change.
#ifndef KHG_RENDER_THREAD_NICE
#define KHG_RENDER_THREAD_NICE (-8)
#endif
#ifndef KHG_GAME_THREAD_NICE
#define KHG_GAME_THREAD_NICE (-4)
#endif

// Whether to perform slow validation checks.
#ifndef CHECK_ALL
#define	CHECK_ALL 0
#endif

// Whether to turn off all checks.
#ifndef CHECK_NONE
#define CHECK_NONE 0
#endif

// Whether to gather performance statistics. Dev stats are debug-only; release
// builds compile the GStat bookkeeping out instead of paying for it per frame.
#ifndef STATS
#if defined(_DEBUG)
#define STATS 1
#else
#define STATS 0
#endif
#endif

// Whether to check for memory leaks.
#ifndef CHECK_ALLOCS
#define CHECK_ALLOCS 0
#endif

// Whether to perform CPU-intensive timing of critical loops.
#ifndef DO_SLOW_CLOCK
#define DO_SLOW_CLOCK 0
#endif

// Whether to track call-stack errors.
#ifndef DO_GUARD
#define DO_GUARD 1
#endif

// Whether to track call-stack errors in performance critical routines.
#ifndef DO_SLOW_GUARD
#define DO_SLOW_GUARD 0
#endif

// Whether to use Intel assembler code.
#ifndef ASM
#define ASM 1
#endif

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
