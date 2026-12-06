/*=============================================================================
	KhgLinuxCrash.cpp: small fatal-signal breadcrumb writer.
=============================================================================*/
#include "KhgLinuxCrash.h"
#include "KhgPaths.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#if defined(__has_include)
#if __has_include(<execinfo.h>)
#include <execinfo.h>
#define KHG_HAVE_BACKTRACE 1
#endif
#endif

static void KhgCrashPath(char* Out, size_t OutSize)
{
	snprintf(Out, OutSize, "%sKHG_CRASH.log", KhgLogDir());
}

static void KhgCrashHandler(int Sig)
{
	char Path[1024];
	KhgCrashPath(Path, sizeof(Path));
	int Fd = open(Path, O_WRONLY | O_CREAT | O_APPEND, 0644);
	if (Fd >= 0)
	{
		char Buf[512];
		int N = snprintf(Buf, sizeof(Buf),
			"\n=== KHG crash ===\nsignal=%d (%s)\npid=%d\n",
			Sig, strsignal(Sig), (int)getpid());
		if (N > 0) (void)!write(Fd, Buf, (size_t)N);
#if defined(KHG_HAVE_BACKTRACE)
		void* Frames[64];
		int Count = backtrace(Frames, 64);
		backtrace_symbols_fd(Frames, Count, Fd);
#endif
		(void)!write(Fd, "=== end ===\n", 12);
		close(Fd);
	}
	signal(Sig, SIG_DFL);
	raise(Sig);
	_exit(128 + Sig);
}

void KhgLinuxInstallCrashHandler(void)
{
	struct sigaction Sa;
	memset(&Sa, 0, sizeof(Sa));
	Sa.sa_handler = KhgCrashHandler;
	sigemptyset(&Sa.sa_mask);
	Sa.sa_flags = SA_RESETHAND;
	sigaction(SIGSEGV, &Sa, NULL);
	sigaction(SIGABRT, &Sa, NULL);
	sigaction(SIGBUS, &Sa, NULL);
	sigaction(SIGILL, &Sa, NULL);
	sigaction(SIGFPE, &Sa, NULL);
}
