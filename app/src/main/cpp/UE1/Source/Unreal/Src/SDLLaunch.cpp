#include "SDL.h"
#ifdef PLATFORM_WIN32
#include <windows.h>
#endif
#ifdef PLATFORM_PSVITA
#include <vitasdk.h>
#include <vitaGL.h>
#include <unistd.h>
#endif

#include "Engine.h"
#include "UnJobs.h"
#include <atomic>
#if KHG_TARGET_LINUX
#include "KhgLinuxMain.h"
#include "KhgPaths.h"
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#ifdef PLATFORM_ANDROID
#include <android/log.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

extern CORE_API FGlobalPlatform GTempPlatform;
extern DLL_IMPORT UBOOL GTickDue;
extern "C" {HINSTANCE hInstance;}
extern "C" {char GCC_HIDDEN THIS_PACKAGE[64]="Launch";}

// FExecHook.
class FExecHook : public FExec
{
	UBOOL Exec( const char* Cmd, FOutputDevice* Out )
	{
		return 0;
	}
};

FExecHook GLocalHook;
DLL_EXPORT FExec* GThisExecHook = &GLocalHook;

#ifdef PLATFORM_PSVITA

//
// PSVita-specific globals.
//

#define MAX_PATH 1024
#define SYSTEM_PATH "data/unreal/System/"

// 200MB libc heap, 512K main thread stack, 16MB for loading game DLLs
// the rest goes to vitaGL
extern "C" { SceUInt32 sceUserMainThreadStackSize = 512 * 1024; }
extern "C" { unsigned int _pthread_stack_default_user = 512 * 1024; }
extern "C" { unsigned int _newlib_heap_size_user = 200 * 1024 * 1024; }
#define VGL_MEM_THRESHOLD ( 16 * 1024 * 1024 )

static char GRootPath[MAX_PATH] = "app0:/";

//
// PSVita-specific functions.
//

static bool FindRootPath( char* Out, int OutLen )
{
	static const char *Drives[] = { "uma0", "imc0", "ux0" };

	// check if an unreal folder exists on one of the drives
	// default to the last one (ux0)
	for ( unsigned int i = 0; i < sizeof(Drives) / sizeof(*Drives); ++i )
	{
		snprintf( Out, OutLen, "%s:/" SYSTEM_PATH, Drives[i] );
		SceUID Dir = sceIoDopen( Out );
		if ( Dir >= 0 )
		{
			sceIoDclose( Dir );
			return true;
		}
	}

	// not found
	return false;
}

static INT PowerCallback( INT NotifyID, INT NotifyCnt, INT PowerInfo, void* Common )
{
	if ( PowerInfo & ( SCE_POWER_CB_APP_RESUME | SCE_POWER_CB_APP_RESUMING ) )
	{
		debugf( "PowerCallback: resuming..." );
		appHandleSuspendResume( false );
	}
	else if ( PowerInfo & ( SCE_POWER_CB_BUTTON_PS_PRESS | SCE_POWER_CB_APP_SUSPEND | SCE_POWER_CB_SYSTEM_SUSPEND ) )
	{
		debugf( "PowerCallback: suspending..." );
		appHandleSuspendResume( true );
	}

	return 0;
}

static INT CallbackThread( DWORD Argc, void* Argv )
{
	const INT CbID = sceKernelCreateCallback( "Power Callback", 0, PowerCallback, nullptr );
	scePowerRegisterCallback( CbID );
	while( true )
		sceKernelDelayThreadCB( 10000000 );
	return 0;
}

[[noreturn]] static void EarlyError( const char* Msg )
{
	fprintf( stderr, "FATAL ERROR: %s\n", Msg );
	SDL_ShowSimpleMessageBox( SDL_MESSAGEBOX_ERROR, "Fatal Error", Msg, nullptr );
	sceKernelExitProcess( 0 );
	abort();
}

static void PlatformPreInit()
{
	sceTouchSetSamplingState( SCE_TOUCH_PORT_BACK, SCE_TOUCH_SAMPLING_STATE_STOP );
	scePowerSetArmClockFrequency( 444 );
	scePowerSetBusClockFrequency( 222 );
	scePowerSetGpuClockFrequency( 222 );
	scePowerSetGpuXbarClockFrequency( 166 );
	sceSysmoduleLoadModule( SCE_SYSMODULE_NET );

	if ( !FindRootPath( GRootPath, sizeof(GRootPath) ) )
		EarlyError( "Could not find Unreal directory" );

	if ( chdir( GRootPath ) < 0 )
		EarlyError( "Could not chdir to Unreal directory" );

	SceUID Th = sceKernelCreateThread( "CallbackThread", CallbackThread, 0x10000100, 0x10000, 0, 0, nullptr );
	if( Th >= 0 )
		sceKernelStartThread( Th, 0, nullptr );

	vglInitWithCustomThreshold( 0, 960, 544, VGL_MEM_THRESHOLD, 0, 0, 0, SCE_GXM_MULTISAMPLE_2X );
	vglSetSemanticBindingMode( VGL_MODE_POSTPONED );
}

#elif defined(PLATFORM_ANDROID)

#define MAX_PATH 1024
static char GAndroidRootPath[MAX_PATH] = "";
static volatile UBOOL GAndroidAppSuspended = false;
static UEngine* GAndroidGameEngine = NULL;   // game thread only
static volatile INT GAndroidCancelRequest = 0;      // UI thread writes, game thread consumes
static volatile INT GAndroidNetworkState = -1;      // UI thread writes, game thread consumes
static volatile INT GAndroidHasPendingConnect = 0;  // game thread writes, UI thread reads
static Uint32 GAndroidIgnoreQuitUntilTicks = 0;
static INT GAndroidRunSerial = 0;

extern "C" void UE1AndroidSetAudioSuspended( int Suspended ) __attribute__((weak));

extern "C" int UE1AndroidShouldIgnoreEarlyQuit()
{
	if( !GAndroidIgnoreQuitUntilTicks )
		return 0;

	const Uint32 Now = SDL_GetTicks();
	return SDL_TICKS_PASSED( Now, GAndroidIgnoreQuitUntilTicks ) ? 0 : 1;
}

static void AndroidResetRuntimeStateForStart()
{
	GAndroidRunSerial++;
	GIsRequestingExit = 0;
	GIsCriticalError  = 0;
	GIsRunning        = 0;
	GIsGuarded        = 0;
	GAndroidAppSuspended = false;
	GAndroidIgnoreQuitUntilTicks = SDL_GetTicks() + 2500;

	__android_log_print( ANDROID_LOG_INFO, "UE1Android", "SDL_main start #%d: runtime flags reset", GAndroidRunSerial );
}

static void AndroidFlushStaleStartupEvents()
{
	SDL_PumpEvents();
	SDL_FlushEvent( SDL_QUIT );
	SDL_FlushEvent( SDL_APP_TERMINATING );
	__android_log_print( ANDROID_LOG_INFO, "UE1Android", "SDL_main start #%d: stale startup events flushed", GAndroidRunSerial );
}

static bool AndroidDirExists( const char* Path )
{
	struct stat St;
	return stat( Path, &St ) == 0 && S_ISDIR( St.st_mode );
}

[[noreturn]] static void EarlyError( const char* Msg )
{
	__android_log_print( ANDROID_LOG_ERROR, "UE1Android", "%s", Msg );
	SDL_ShowSimpleMessageBox( SDL_MESSAGEBOX_ERROR, "Unreal Android", Msg, nullptr );
	abort();
}

static void AndroidSetAppSuspended( UBOOL bSuspended )
{
	if( GAndroidAppSuspended == bSuspended )
		return;

	GAndroidAppSuspended = bSuspended;

	if( bSuspended )
		appFlushConfigFiles();

	appHandleSuspendResume( bSuspended );

	if( UE1AndroidSetAudioSuspended )
		UE1AndroidSetAudioSuspended( bSuspended ? 1 : 0 );

	// Harmless for SDL audio backends and useful as an additional safety net.
	SDL_PauseAudio( bSuspended ? 1 : 0 );

	__android_log_print( ANDROID_LOG_INFO, "UE1Android", "Android lifecycle audio/game %s", bSuspended ? "suspended" : "resumed" );
}

static int AndroidEventWatch( void* UserData, SDL_Event* Event )
{
	switch( Event->type )
	{
		case SDL_APP_WILLENTERBACKGROUND:
		case SDL_APP_DIDENTERBACKGROUND:
			__android_log_print( ANDROID_LOG_INFO, "UE1Android", "SDL app background event: %u", Event->type );
			AndroidSetAppSuspended( true );
			break;

		case SDL_APP_WILLENTERFOREGROUND:
		case SDL_APP_DIDENTERFOREGROUND:
			__android_log_print( ANDROID_LOG_INFO, "UE1Android", "SDL app foreground event: %u", Event->type );
			AndroidSetAppSuspended( false );
			break;

		case SDL_APP_TERMINATING:
		case SDL_APP_LOWMEMORY:
			__android_log_print( ANDROID_LOG_WARN, "UE1Android", "SDL app terminating/lowmemory event: %u", Event->type );
			appFlushConfigFiles();
			AndroidSetAppSuspended( true );
			break;

		case SDL_QUIT:
			if( UE1AndroidShouldIgnoreEarlyQuit() )
			{
				__android_log_print( ANDROID_LOG_WARN, "UE1Android", "Ignoring early SDL_QUIT during startup guard" );
				break;
			}
			__android_log_print( ANDROID_LOG_WARN, "UE1Android", "SDL_QUIT accepted" );
			appFlushConfigFiles();
			AndroidSetAppSuspended( true );
			break;

		default:
			break;
	}

	return 1;
}

static void PlatformPreInit()
{
	// Keep all Unreal runtime data inside the app-specific external files dir:
	// Android/data/com.khg.android/files/Unreal/
	appAndroidInitFileSystem();

	snprintf( GAndroidRootPath, sizeof(GAndroidRootPath), "%s", appAndroidUnrealRootDir() );
	GAndroidRootPath[sizeof(GAndroidRootPath) - 1] = 0;

	const char* SystemPath = appAndroidUnrealSystemDir();

	if( !AndroidDirExists( SystemPath ) )
		EarlyError( "Unreal System directory could not be created." );

	setenv( "HOME", GAndroidRootPath, 1 );
	setenv( "UE1_ANDROID_ROOT", GAndroidRootPath, 1 );

	__android_log_print( ANDROID_LOG_INFO, "UE1Android", "Android root: %s", GAndroidRootPath );
	__android_log_print( ANDROID_LOG_INFO, "UE1Android", "Android system: %s", SystemPath );

	if( chdir( SystemPath ) < 0 )
	{
		char Err[MAX_PATH + 128];
		snprintf( Err, sizeof(Err), "Could not chdir to %s: errno=%d", SystemPath, errno );
		EarlyError( Err );
	}

	SDL_AddEventWatch( AndroidEventWatch, NULL );
}

#elif KHG_TARGET_LINUX

void PlatformPreInit()
{
	if( !KhgLinuxPreInit() )
	{
		fprintf( stderr, "khg: initialisation failed; see the message above.\n" );
		exit( 2 );
	}
}

#else

void PlatformPreInit()
{

}

#endif









//
// Handle an error.
//
void HandleError()
{
	GIsGuarded=0;
	GIsCriticalError=1;
	debugf( NAME_Exit, "Shutting down after catching exception" );
	GObj.ShutdownAfterError();
	debugf( NAME_Exit, "Exiting due to exception" );
	GErrorHist[ARRAY_COUNT(GErrorHist)-1]=0;
	SDL_ShowSimpleMessageBox( SDL_MESSAGEBOX_ERROR, LocalizeError("Critical"), GErrorHist, SDL_GetKeyboardFocus() );
}

//
// Initialize.
//
UEngine* InitEngine()
{
	guard(InitEngine);

	// Platform init.
	appInit();
	GDynMem.Init( 65536 );

	// Init subsystems.
	GSceneMem.Init( 32768 );

	// First-run menu.
	UBOOL FirstRun=0;
	GetConfigBool( "FirstRun", "FirstRun", FirstRun );

	// Create the global engine object.
	UClass* EngineClass;
	if( !GIsEditor )
	{
		// Create game engine.
		EngineClass = GObj.LoadClass( UGameEngine::StaticClass, NULL, "ini:Engine.Engine.GameEngine", NULL, LOAD_NoFail | LOAD_KeepImports, NULL );
	}
	else if( ParseParam( appCmdLine(),"MAKE" ) )
	{
		// Create editor engine.
		EngineClass = GObj.LoadClass( UEngine::StaticClass, NULL, "ini:Engine.Engine.EditorEngine", NULL, LOAD_NoFail | LOAD_DisallowFiles | LOAD_KeepImports, NULL );
	}
	else
	{
		// Editor.
		EngineClass = GObj.LoadClass( UEngine::StaticClass, NULL, "ini:Engine.Engine.EditorEngine", NULL, LOAD_NoFail | LOAD_KeepImports, NULL );
	}

	// Init engine.
	UEngine* Engine = ConstructClassObject<UEngine>( EngineClass );
	Engine->Init();

	return Engine;

	unguard;
}

#if defined(PLATFORM_ANDROID) || defined(KHG_TARGET_LINUX)
// [KHG] UNREAL_ANDROID_INTRO_FMV_V1: play the user's own INTRO.AVI once before the main menu via the native playavi handler (the original used Windows VFW, broken on modern Windows); skippable, no-op if absent.
extern "C" void UE1FMVBlackout( void );   // defined in NSDLDrv/Src/FMVPlayer.cpp
static void UE1AndroidPlayIntroFMVOnce( UEngine* Engine )
{
	static UBOOL bPlayed = 0;
	if( bPlayed )
		return;
	bPlayed = 1;
	if( !Engine || !Engine->Client || !Engine->Client->Viewports.Num() )
		return;
	UViewport* Viewport = Engine->Client->Viewports(0);
	if( !Viewport )
		return;
#if KHG_OVERLAP_TAIL
	// The splash loop leaves the render thread owning a deferred present tail.
	// Direct Lock/Unlock here must wait for that tail to finish before touching
	// the swapchain; otherwise two SubmitCommands paths race on the same images.
	KhgRenderTailWait();
#endif
	// Black out first (via both UE1FMVBlackout and the render device, since the former's SDL_GL swap is a no-op under Vulkan) so the lingering 3D frame isn't shown while avformat opens the large intro file; playavi no-ops if the file is absent, so no existence check is needed.
	UE1FMVBlackout();
	if( Viewport->RenDev )
	{
		for( INT i = 0; i < 2; ++i )   // both swapchain images
		{
#if KHG_OVERLAP_TAIL
			KhgRenderTailWait();
#endif
			if( Viewport->Lock( FPlane(0.5,0.5,0.5,0), FPlane(0,0,0,0), FPlane(0,0,0,0), 1 /*LOCKR_ClearScreen*/, NULL, NULL ) )
				Viewport->Unlock( 1 );
		}
	}
	debugf( NAME_Log, "[KHG] intro FMV: playing INTRO.AVI before main menu" );
	Viewport->Exec( "playavi intro.avi N None N None N None N None N" );
}

// [KHG] UNREAL_ANDROID_MICROPROSE_SPLASH_V1: after the intro movie and before the menu, show the retail MicroProse launcher splash (from Khg.exe RT_BITMAP id=102 in KHGSplashData.h) for ~2.5s via the FMV still path, recreating the Windows hWndSplash the SDL launcher lacks.
#include "KHGSplashData.h"
extern "C" int  UE1FMVShowStill( const unsigned char* Bgra, int W, int H, double Seconds );
extern "C" int  UE1FMVAdvance( void );
extern "C" void UE1FMVClose( void );
static void UE1AndroidShowMicroProseSplashOnce( UEngine* Engine )
{
	static UBOOL bShown = 0;
	if( bShown )
		return;
	bShown = 1;
	if( !Engine || !Engine->Client || !Engine->Client->Viewports.Num() )
		return;
	UViewport* Viewport = Engine->Client->Viewports(0);
	if( !Viewport || !Viewport->RenDev )
		return;

	// Expand the embedded 8-bit indexed splash to top-down BGRA (palette is already BGRA) once.
	static unsigned char* SplashBGRA = NULL;
	if( !SplashBGRA )
	{
		SplashBGRA = (unsigned char*)appMalloc( KHG_SPLASH_W * KHG_SPLASH_H * 4, "KHGSplash" );
		for( INT i = 0; i < KHG_SPLASH_W * KHG_SPLASH_H; ++i )
		{
			const unsigned char* P = &KHG_SPLASH_PAL[ (INT)KHG_SPLASH_IDX[i] * 4 ];
			SplashBGRA[i*4+0] = P[0];   // B
			SplashBGRA[i*4+1] = P[1];   // G
			SplashBGRA[i*4+2] = P[2];   // R
			SplashBGRA[i*4+3] = 255;
		}
	}
	debugf( NAME_Log, "[KHG] MicroProse splash: showing after intro (%dx%d)", KHG_SPLASH_W, KHG_SPLASH_H );
	if( UE1FMVShowStill( SplashBGRA, KHG_SPLASH_W, KHG_SPLASH_H, 2.5 ) )
	{
		while( UE1FMVAdvance() )
		{
			KhgRenderFrame( Engine, Viewport );
			SDL_Delay( 2 );
		}
		UE1FMVClose();
	}
}
#endif

#if defined(PLATFORM_ANDROID)
// JNI/UI thread must never touch UGameEngine/GPendingLevel/viewports; those
// belong to the game thread.  JNI only publishes a request flag here, and
// MainLoop consumes it between Engine->Tick() calls.
extern "C" int UE1AndroidCancelPending()
{
	if( GAndroidHasPendingConnect )
	{
		GAndroidCancelRequest = 1;
		return 1;
	}
	return 0;
}

extern "C" void UE1AndroidOnNetworkChanged( int State )
{
	GAndroidNetworkState = State;
#if !defined(NDEBUG)
	__android_log_print( ANDROID_LOG_INFO, "UE1Net", "network changed state=%d (queued)", State );
#endif
}

static void AndroidProcessMainThreadRequests( UEngine* Engine )
{
	// A lost network means an in-flight connect cannot complete; route it
	// through the same game-thread cancel path.
	if( GAndroidNetworkState == 0 )
	{
		GAndroidNetworkState = -1;
		GAndroidCancelRequest = 1;
	}
	if( GAndroidCancelRequest )
	{
		GAndroidCancelRequest = 0;
		UGameEngine* Game = Cast<UGameEngine>( Engine );
		if( Game && Game->HasPendingLevel() )
		{
			Game->CancelPending();
#if !defined(NDEBUG)
			__android_log_print( ANDROID_LOG_INFO, "UE1Net", "pending connect cancelled on game thread" );
#endif
		}
	}
	UGameEngine* Game = Cast<UGameEngine>( Engine );
	GAndroidHasPendingConnect = ( Game && Game->HasPendingLevel() ) ? 1 : 0;
}
#endif

static void KhgCapPause()
{
#if defined(__aarch64__) || defined(__arm__)
	__asm__ __volatile__( "yield" ::: "memory" );
#else
	std::atomic_signal_fence( std::memory_order_seq_cst );
#endif
}

// [KHG] Frame-budget wait decision. The budget governs the WHOLE period, so the
// remainder is (budget - work already spent since the deadline anchor). A
// whole-millisecond sleep would leave the spin tail at margin plus up to 999us
// of truncation; KhgSleepUntilUsec takes the exact remainder to an absolute
// deadline instead.
static INT KhgCapWaitDecision( INT BudgetUsec, INT SpentUsec, INT MarginUsec )
{
	if( BudgetUsec <= 0 )
		return 0;
	if( SpentUsec < 0 )
		SpentUsec = 0;
	INT Remain = BudgetUsec - SpentUsec;
	if( Remain <= 0 )
		return 0;
	if( MarginUsec < 0 )
		MarginUsec = 0;
	if( Remain <= MarginUsec )
		return 0;         // the tail already fits in the spin margin
	return Remain - MarginUsec;
}

//
// Unreal's main message loop.  All windows in Unreal receive messages
// somewhere below this function on the stack.
//
void MainLoop( UEngine* Engine )
{
	guard(MainLoop);

	GIsRunning = 1;
#if defined(PLATFORM_ANDROID)
	GAndroidGameEngine = Engine;
#endif
#if defined(PLATFORM_ANDROID) || defined(KHG_TARGET_LINUX)
	UE1AndroidPlayIntroFMVOnce( Engine );   // [KHG] intro FMV before the menu (UNREAL_ANDROID_INTRO_FMV_V1)
	UE1AndroidShowMicroProseSplashOnce( Engine );   // [KHG] MicroProse splash after the intro (UNREAL_ANDROID_MICROPROSE_SPLASH_V1)
#endif
	// Frame-critical class for the thread that drives the frame (same evidence as
	// KHGRender). Failure is a no-op, never a fallback path.
	if( !KhgSetCurrentThreadNice( KHG_GAME_THREAD_NICE ) )
	{
		// Failure is a no-op; the thread keeps its inherited priority.
	}
	DOUBLE OldTime = appSeconds();

	// [KHG] Deadbeat frame budget. One anchor owns the whole pacer: the end of
	// the last wait. spend = now - anchor is the work window the budget does not
	// govern, so the bias is fed the deadline-to-deadline period instead. In the
	// governed steady state the bias step is (period - budget) = 0, which makes
	// the loop deadbeat and converges in one frame instead of walking.
	unsigned long long PaceAnchorUsec = KhgMonoUsec();
	INT PacePeriodUsec = 0;
	INT PaceBiasUsec = 0;

	while( GIsRunning && !GIsRequestingExit )
	{
#if defined(PLATFORM_ANDROID)
		if( GAndroidAppSuspended )
		{
			SDL_PumpEvents();
			AndroidProcessMainThreadRequests( Engine );
			appSleep( 0.05 );
			OldTime = appSeconds();
			// A suspend is not a frame: re-anchor so the budget does not wake up
			// owing a catch-up burst to the bias.
			PaceAnchorUsec = KhgMonoUsec();
			PacePeriodUsec = 0;
			PaceBiasUsec = 0;
			continue;
		}
#endif
		// Update the world.
		DOUBLE NewTime = appSeconds();
		Engine->Tick( NewTime - OldTime );
		OldTime = NewTime;
#if defined(PLATFORM_ANDROID)
		AndroidProcessMainThreadRequests( Engine );
#endif

		// [KHG] Engine-side frame budget (NOT vsync): the Android swapchain stays
		// IMMEDIATE. One clock sample per pass feeds the deadline, the spin exit
		// and the period measurement; the wait is a single absolute-deadline
		// sleep plus a bounded spin tail. No new CV and no worker wake.
		const unsigned long long PaceNowUsec = KhgMonoUsec();
		const INT MaxTickRate = Engine->GetMaxTickRate();
		const INT BudgetUsec = MaxTickRate > 0 ? (1000000 / MaxTickRate) : 0;
		if( BudgetUsec > 0 )
		{
			// Feed the bias the period the budget governs, clamped to one budget
			// each way so a stall, a re-enable or a settings change cannot hand
			// the loop an arbitrary budget.
			if( PacePeriodUsec > 0 )
			{
				PaceBiasUsec += PacePeriodUsec - BudgetUsec;
				if( PaceBiasUsec >  BudgetUsec ) PaceBiasUsec =  BudgetUsec;
				if( PaceBiasUsec < -BudgetUsec ) PaceBiasUsec = -BudgetUsec;
			}
			INT TargetUsec = BudgetUsec - PaceBiasUsec;
			if( TargetUsec < 1000 ) TargetUsec = 1000;      // floor: the budget never collapses

			// [KHG] Re-anchor on the time the DISPLAY held this thread. When the
			// compositor has every presentable image, vkAcquireNextImageKHR parks
			// the render thread (~15.4 ms/frame measured on device) and
			// the producer's handoff wait inherits it. Counting that block as
			// engine work is what made every frame look over budget, so the cap
			// could never fire and the frame rate was WSI-paced instead of
			// budget-paced. The block is not work: move the anchor to the moment
			// the engine regained the CPU, and the remainder is real engine work.
			unsigned long long AcquireBlockUsec = 0, PresentBlockUsec = 0;
			KhgPresentBlockUsec( AcquireBlockUsec, PresentBlockUsec );
			(void)PresentBlockUsec;
			const unsigned long long DisplaySlowerThanTarget =
				(unsigned long long)( ( TargetUsec * 3 ) / 2 );
			if( AcquireBlockUsec > 0 && AcquireBlockUsec < DisplaySlowerThanTarget && PaceNowUsec > PaceAnchorUsec )
			{
				// Never re-anchor past the sample: the block may start before the
				// previous anchor when the tail overlapped the last wait.
				const unsigned long long ShiftUsec = Min<unsigned long long>( AcquireBlockUsec, PaceNowUsec - PaceAnchorUsec );
				PaceAnchorUsec += ShiftUsec;
			}

			const INT SpentUsec = PaceNowUsec > PaceAnchorUsec ? (INT)Min<unsigned long long>( PaceNowUsec - PaceAnchorUsec, 0x7fffffff ) : 0;
			INT RemainUsec = TargetUsec - SpentUsec;

			// A display period genuinely longer than the budget (a 30 Hz panel or
			// a stalled compositor) cannot be fixed by an engine wait; stand the
			// budget down cleanly and say so instead of fighting it.
			if( AcquireBlockUsec >= DisplaySlowerThanTarget )
			{
				RemainUsec = 0;
			}

			const INT MarginUsec = RemainUsec > 0 ? Min<INT>( (INT)KHG_FRAME_CAP_SPIN_US, RemainUsec ) : 0;
			const INT SleepUsec = KhgCapWaitDecision( TargetUsec, SpentUsec, MarginUsec );
			if( SleepUsec > 0 )
			{
				KhgSleepUntilUsec( PaceAnchorUsec + (unsigned long long)( TargetUsec - MarginUsec ) );
			}
			if( RemainUsec > 0 )
			{
				// Bounded spin tail: it exists to absorb the sleep's wake latency,
				// never to burn the work window. It exits on the same anchor the
				// sleep used.
				const unsigned long long DeadlineUsec = PaceAnchorUsec + (unsigned long long)TargetUsec;
				// Bounded: a hard pause ceiling, so a clock that reads 0 or a
				// deadline in the far future can never spin the loop away.
				for( INT Guard = 0; Guard < 200000 && KhgMonoUsec() < DeadlineUsec; ++Guard )
					KhgCapPause();
			}
		}

		// Advance the anchor to the end of the wait. That end IS the deadline the
		// budget governs, so the period is measured deadline to deadline, exactly
		// the quantity the bias corrects.
		const unsigned long long PaceEndUsec = KhgMonoUsec();
		PacePeriodUsec = PaceEndUsec > PaceAnchorUsec ? (INT)Min<unsigned long long>( PaceEndUsec - PaceAnchorUsec, 1000000 ) : 0;
		PaceAnchorUsec = PaceEndUsec;
	}
	GIsRunning = 0;
#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
	GAndroidGameEngine = NULL;
	GAndroidHasPendingConnect = 0;
#endif
	unguard;
}

//
// Exit the engine.
//
void ExitEngine( UEngine* Engine )
{
	guard(ExitEngine);

	GObj.Exit();
	GMem.Exit();
	GDynMem.Exit();
	GSceneMem.Exit();
	GCache.Exit(1);
	appDumpAllocs( &GTempPlatform );

	unguard;
}

#ifdef PLATFORM_WIN32
INT WINAPI WinMain( HINSTANCE hInInstance, HINSTANCE hPrevInstance, char* InCmdLine, INT nCmdShow )
#elif defined(PLATFORM_ANDROID)
extern "C" __attribute__((visibility("default"))) int SDL_main( int argc, char** argv )
#else
int main( int argc, const char** argv )
#endif
{
#ifdef PLATFORM_WIN32
	hInstance = hInInstance;
#elif defined(PLATFORM_ANDROID)
	hInstance = NULL;
	AndroidResetRuntimeStateForStart();
	// SDLActivity looks up a C symbol named SDL_main with dlsym().
	// Keep Unreal's command-line helper using const char** internally.
	appSetCmdLine( argc, (const char**)argv );
	PlatformPreInit();
	AndroidFlushStaleStartupEvents();
#else
	hInstance = NULL;
#if KHG_TARGET_LINUX
	{
		int EngineArgc = 0;
		const char** EngineArgv = NULL;
		KhgLinuxParseArgs( argc, argv, &EngineArgc, &EngineArgv );
		appSetCmdLine( EngineArgc, EngineArgv );
	}
#else
	// Remember arguments since we don't have GetCommandLine().
	appSetCmdLine( argc, argv );
#endif
	PlatformPreInit();
#endif

	GIsStarted = 1;

	// Set package name.
	appStrcpy( THIS_PACKAGE, appPackage() );

	// Init mode.
	GIsServer = 1;
	GIsClient = !ParseParam(appCmdLine(),"SERVER") && !ParseParam(appCmdLine(),"MAKE");
	GIsEditor = ParseParam(appCmdLine(),"EDITOR") || ParseParam(appCmdLine(),"MAKE");

	// Init windowing.
#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) // UNREAL_ANDROID_SKIP_APPBASEDIR_CHDIR
	// PlatformPreInit already chdir()s to the writable root System dir.
	// Do not call appBaseDir() here: SDL_GetBasePath() may be null on Android.
#elif KHG_TARGET_LINUX
	// KhgLinuxPreInit already chdir()s to <user-root>/System.
#else
	appChdir( appBaseDir() );
#endif

	// Init log.
	// TODO: GLog
	GExecHook = GThisExecHook;

	// Begin.
#ifndef _DEBUG
	try
	{
#endif
			// Start main loop.
			GIsGuarded=1;
			GSystem = &GTempPlatform;
#ifdef PLATFORM_ANDROID
			__android_log_print( ANDROID_LOG_INFO, "UE1Android", "InitEngine begin" );
#endif
			UEngine* Engine = InitEngine();
#ifdef PLATFORM_ANDROID
			__android_log_print( ANDROID_LOG_INFO, "UE1Android", "InitEngine end: Engine=%p GIsRequestingExit=%d GIsCriticalError=%d", Engine, GIsRequestingExit, GIsCriticalError );
#endif
#if KHG_TARGET_LINUX
			if( Engine && KhgLinuxStartupLoadSave() >= 0 )
			{
				UGameEngine* Game = Cast<UGameEngine>( Engine );
				if( Game )
					Game->LoadGame( KhgLinuxStartupLoadSave() );
			}
#endif
			if( !GIsRequestingExit )
			{
#ifdef PLATFORM_ANDROID
				__android_log_print( ANDROID_LOG_INFO, "UE1Android", "MainLoop begin" );
#endif
				MainLoop( Engine );
#ifdef PLATFORM_ANDROID
				__android_log_print( ANDROID_LOG_INFO, "UE1Android", "MainLoop end: GIsRequestingExit=%d", GIsRequestingExit );
#endif
			}
#ifdef PLATFORM_ANDROID
			else
			{
				__android_log_print( ANDROID_LOG_ERROR, "UE1Android", "MainLoop skipped because GIsRequestingExit=%d GIsCriticalError=%d", GIsRequestingExit, GIsCriticalError );
			}
#endif
			appFlushConfigFiles();
			ExitEngine( Engine );
#ifdef PLATFORM_ANDROID
			__android_log_print( ANDROID_LOG_INFO, "UE1Android", "ExitEngine returned" );
#endif
			GIsGuarded=0;
#ifndef _DEBUG
	}
	catch( ... )
	{
		// Crashed.
#if defined(PLATFORM_ANDROID)
		GAndroidGameEngine = NULL;
		GAndroidHasPendingConnect = 0;
#endif
		try {HandleError();} catch( ... ) {}
	}
#endif

	// Shut down.
	GExecHook=NULL;
#ifdef PLATFORM_ANDROID
	__android_log_print( ANDROID_LOG_INFO, "UE1Android", "SDL_main shutting down via appExit" );
#endif
	appExit();
	GIsStarted = 0;
#ifdef PLATFORM_ANDROID // UNREAL_ANDROID_HARD_EXIT_AFTER_MENU_QUIT
	// When Unreal is closed through the in-game Beenden/Exit command, SDL_main
	// returns while the Android process can stay warm. SDLActivity and UE1 then
	// keep stale Java/native state and the next launcher tap may immediately
	// fall back to the Android launcher. Task-manager close works because it
	// kills the process. Do the same after a clean engine shutdown, but only
	// after config flushing, ExitEngine() and appExit() have completed.
	__android_log_print( ANDROID_LOG_INFO, "UE1Android", "SDL_main finished after in-game quit; terminating Android process for clean next launch" );
	SDL_Quit();
	fflush( NULL );
	_exit( 0 );
#endif
	return 0;
}
