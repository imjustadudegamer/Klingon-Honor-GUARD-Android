/*=============================================================================
	KhgLinuxMain.cpp: Linux-only argument parsing and first-run setup.
=============================================================================*/
#include "KhgLinuxMain.h"
#include "KhgPaths.h"
#include "KhgConfigPortable.h"
#include "KhgLinuxCrash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <strings.h>

#ifndef KHG_VERSION
#define KHG_VERSION "0.0.0"
#endif

static const char* GDataRootArg = NULL;
static const char* GUserRootArg = NULL;
static int GPortable = 0;
static int GLoadSave = -1;
static int GWidth = 0;
static int GHeight = 0;
static int GFullscreen = 0;
static int GWindowed = 0;
static int GDiagnose = 0;

static const char* GEngineArgv[512];
static int GEngineArgc = 0;

static void KhgUsage(void)
{
	printf(
		"Klingon Honor Guard %s (Linux x86_64, Vulkan)\n"
		"\n"
		"Usage: khg [options] [engine arguments]\n"
		"\n"
		"Linux options:\n"
		"  --data-root PATH    retail game data (read-only)\n"
		"  --user-root PATH    writable config/save root\n"
		"  --portable          use <image-dir>/khg-data as the user root\n"
		"  --load-save N       load SaveN.usa after engine init\n"
		"  --windowed          start windowed\n"
		"  --fullscreen        start fullscreen\n"
		"  --resolution WxH    window size (e.g. 1280x720)\n"
		"  --diagnose          print paths and exit\n"
		"  --version           print version and exit\n"
		"  --help              this text\n"
		"\n"
		"Environment: KHG_DATA_ROOT, KHG_USER_ROOT, KHG_PORTABLE,\n"
		"             KHG_SKIP_PICKER, KHG_CONFIG_TEMPLATE\n"
		"\n"
		"Retail game data is not included. The data root is never written.\n",
		KHG_VERSION);
}

static int KhgParseResolution(const char* S)
{
	int W = 0, H = 0;
	if (!S || sscanf(S, "%dx%d", &W, &H) != 2)
		return 0;
	if (W < 320 || H < 200 || W > 16384 || H > 16384)
		return 0;
	GWidth = W;
	GHeight = H;
	return 1;
}

void KhgLinuxParseArgs(int argc, const char** argv, int* outArgc, const char*** outArgv)
{
	GEngineArgc = 0;
	int StopOptions = 0;
	for (int i = 1; i < argc; ++i)
	{
		const char* A = argv[i];
		if (!A)
			continue;
		if (!StopOptions && strcmp(A, "--") == 0)
		{
			StopOptions = 1;
			continue;
		}
		if (!StopOptions && strcmp(A, "--data-root") == 0 && i + 1 < argc)
		{
			GDataRootArg = argv[++i];
			continue;
		}
		if (!StopOptions && strcmp(A, "--user-root") == 0 && i + 1 < argc)
		{
			GUserRootArg = argv[++i];
			continue;
		}
		if (!StopOptions && strcmp(A, "--portable") == 0)
		{
			GPortable = 1;
			continue;
		}
		if (!StopOptions && strcmp(A, "--load-save") == 0 && i + 1 < argc)
		{
			GLoadSave = atoi(argv[++i]);
			if (GLoadSave < 0)
				GLoadSave = -1;
			continue;
		}
		if (!StopOptions && strcmp(A, "--windowed") == 0)
		{
			GWindowed = 1;
			GFullscreen = 0;
			continue;
		}
		if (!StopOptions && strcmp(A, "--fullscreen") == 0)
		{
			GFullscreen = 1;
			GWindowed = 0;
			continue;
		}
		if (!StopOptions && strcmp(A, "--resolution") == 0 && i + 1 < argc)
		{
			if (!KhgParseResolution(argv[++i]))
				fprintf(stderr, "khg: invalid --resolution value; expected WxH\n");
			continue;
		}
		if (!StopOptions && strcmp(A, "--renderer") == 0 && i + 1 < argc)
		{
			const char* R = argv[++i];
			if (strcasecmp(R, "vulkan") != 0)
				fprintf(stderr, "khg: only the Vulkan renderer is available (got %s)\n", R);
			continue;
		}
		if (!StopOptions && strcmp(A, "--diagnose") == 0)
		{
			GDiagnose = 1;
			continue;
		}
		if (!StopOptions && strcmp(A, "--version") == 0)
		{
			printf("KlingonHonorGuard %s linux-x86_64 vulkan\n", KHG_VERSION);
			fflush(NULL);
			_exit(0);
		}
		if (!StopOptions && (strcmp(A, "--help") == 0 || strcmp(A, "-h") == 0))
		{
			KhgUsage();
			fflush(NULL);
			_exit(0);
		}
		if (GEngineArgc < (int)(sizeof(GEngineArgv) / sizeof(GEngineArgv[0])) - 1)
			GEngineArgv[GEngineArgc++] = A;
	}
	GEngineArgv[GEngineArgc] = NULL;
	*outArgc = GEngineArgc;
	*outArgv = GEngineArgv;
}

static int KhgRunPicker(char* Out, size_t OutSize)
{
	Out[0] = 0;
	const char* Display = getenv("DISPLAY");
	const char* Wayland = getenv("WAYLAND_DISPLAY");
	if ((!Display || !Display[0]) && (!Wayland || !Wayland[0]))
		return 0;
	if (getenv("KHG_SKIP_PICKER"))
		return 0;

	FILE* P = popen(
		"if command -v zenity >/dev/null 2>&1; then "
		"  zenity --file-selection --directory "
		"    --title='Select your Klingon Honor Guard installation' 2>/dev/null; "
		"elif command -v kdialog >/dev/null 2>&1; then "
		"  kdialog --getexistingdirectory \"$HOME\" "
		"    --title 'Select your Klingon Honor Guard installation' 2>/dev/null; "
		"fi", "r");
	if (!P)
		return 0;
	char Buf[4096];
	if (!fgets(Buf, sizeof(Buf), P))
	{
		pclose(P);
		return 0;
	}
	pclose(P);
	size_t N = strlen(Buf);
	while (N > 0 && (Buf[N - 1] == '\n' || Buf[N - 1] == '\r'))
		Buf[--N] = 0;
	if (!Buf[0])
		return 0;
	snprintf(Out, OutSize, "%s", Buf);
	return 1;
}

int KhgLinuxPreInit(void)
{
	char Err[512];
	if (!KhgPathsInit(GDataRootArg, GUserRootArg, GPortable, Err, sizeof(Err)))
	{
		/* First run: ask for the retail root, then retry once. */
		char Picked[4096];
		if (!GDataRootArg && KhgRunPicker(Picked, sizeof(Picked)))
		{
			GDataRootArg = Picked;
			if (!KhgPathsInit(GDataRootArg, GUserRootArg, GPortable, Err, sizeof(Err)))
			{
				fprintf(stderr, "khg: %s\n", Err);
				return 0;
			}
		}
		else
		{
			fprintf(stderr,
				"khg: %s\n"
				"khg: set KHG_DATA_ROOT, pass --data-root, or put the data in "
				"$XDG_DATA_HOME/khg/game.\n", Err);
			return 0;
		}
	}

	{
		char CfgErr[512];
		if (!KhgConfigRepairFile(KhgConfigPath(), CfgErr, sizeof(CfgErr)))
			fprintf(stderr, "khg: config repair: %s\n", CfgErr);
	}

	if (GDiagnose)
	{
		printf("data root: %s\n", KhgDataRoot());
		printf("system:    %s\n", KhgDataSystemDir());
		printf("user root: %s\n", KhgUserRoot());
		printf("config:    %s\n", KhgConfigPath());
		printf("save:      %s\n", KhgSaveDir());
		printf("cache:     %s\n", KhgCacheDir());
		fflush(NULL);
		_exit(0);
	}

	if (chdir(KhgUserSystemDir()) != 0)
	{
		fprintf(stderr, "khg: could not chdir to %s\n", KhgUserSystemDir());
		return 0;
	}
	KhgLinuxInstallCrashHandler();
	return 1;
}

int KhgLinuxStartupLoadSave(void) { return GLoadSave; }
int KhgLinuxRequestedWidth(void) { return GWidth; }
int KhgLinuxRequestedHeight(void) { return GHeight; }
int KhgLinuxForceFullscreen(void) { return GFullscreen; }
int KhgLinuxForceWindowed(void) { return GWindowed; }
