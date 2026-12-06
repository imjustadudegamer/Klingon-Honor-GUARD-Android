/*=============================================================================
	KhgPaths.cpp: Linux desktop data/user root resolution.

	Read-only retail data is never written. The writable root holds the single
	Unreal.ini, saves, cache, logs and renderer markers.
=============================================================================*/
#include "KhgPaths.h"

#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#ifndef KHG_SOURCE_TEMPLATE
#define KHG_SOURCE_TEMPLATE ""
#endif
#ifndef KHG_LINUX_PORTABLE_DEFAULT
#define KHG_LINUX_PORTABLE_DEFAULT 0
#endif

static char GDataRoot[PATH_MAX];
static char GDataSystem[PATH_MAX];
static char GUserRoot[PATH_MAX];
static char GUserSystem[PATH_MAX];
static char GConfigPath[PATH_MAX];
static char GSaveDir[PATH_MAX];
static char GCacheDir[PATH_MAX];
static char GLogDir[PATH_MAX];

static void KhgSet(char* Dst, size_t DstSize, const char* Src)
{
	if (!Dst || DstSize == 0)
		return;
	if (!Src)
		Src = "";
	snprintf(Dst, DstSize, "%s", Src);
	Dst[DstSize - 1] = 0;
}

static void KhgJoin(char* Out, size_t OutSize, const char* A, const char* B)
{
	if (!Out || OutSize == 0)
		return;
	if (!A) A = "";
	if (!B) B = "";
	if (A[0] && B[0] && A[strlen(A) - 1] == '/')
		snprintf(Out, OutSize, "%s%s", A, B);
	else if (A[0] && B[0])
		snprintf(Out, OutSize, "%s/%s", A, B);
	else
		snprintf(Out, OutSize, "%s%s", A, B);
	Out[OutSize - 1] = 0;
}

static int KhgIsDir(const char* Path)
{
	struct stat St;
	return Path && *Path && stat(Path, &St) == 0 && S_ISDIR(St.st_mode);
}

static int KhgIsFile(const char* Path)
{
	struct stat St;
	return Path && *Path && stat(Path, &St) == 0 && S_ISREG(St.st_mode) && access(Path, R_OK) == 0;
}

/* Exact first, then a case-insensitive scan of the directory. The retail tree
   came from a case-insensitive filesystem; Linux must still find Core.u etc. */
static int KhgFileReadableCI(const char* Dir, const char* Name)
{
	char Path[PATH_MAX];
	if (!Dir || !Name)
		return 0;
	KhgJoin(Path, sizeof(Path), Dir, Name);
	if (KhgIsFile(Path))
		return 1;

	DIR* D = opendir(Dir);
	if (!D)
		return 0;
	int Found = 0;
	for (struct dirent* E = readdir(D); E; E = readdir(D))
	{
		if (strcasecmp(E->d_name, Name) == 0)
		{
			KhgJoin(Path, sizeof(Path), Dir, E->d_name);
			Found = KhgIsFile(Path);
			break;
		}
	}
	closedir(D);
	return Found;
}

static int KhgDirHasMap(const char* MapsDir)
{
	DIR* D = opendir(MapsDir);
	if (!D)
		return 0;
	int Found = 0;
	for (struct dirent* E = readdir(D); E; E = readdir(D))
	{
		size_t N = strlen(E->d_name);
		if (N > 4 && strcasecmp(E->d_name + N - 4, ".unr") == 0)
		{
			Found = 1;
			break;
		}
	}
	closedir(D);
	return Found;
}

static int KhgMakeDirs(const char* Path)
{
	char Tmp[PATH_MAX];
	KhgSet(Tmp, sizeof(Tmp), Path);
	size_t Len = strlen(Tmp);
	if (Len == 0 || Len >= sizeof(Tmp))
		return 0;
	if (Len > 1 && Tmp[Len - 1] == '/')
		Tmp[Len - 1] = 0;

	for (char* P = Tmp + 1; *P; ++P)
	{
		if (*P == '/')
		{
			*P = 0;
			if (mkdir(Tmp, 0775) != 0 && errno != EEXIST)
			{
				*P = '/';
				return 0;
			}
			*P = '/';
		}
	}
	if (mkdir(Tmp, 0775) != 0 && errno != EEXIST)
		return 0;
	return 1;
}

static void KhgEnsureTrailingSlash(char* Path, size_t Size)
{
	size_t N = Path ? strlen(Path) : 0;
	if (N > 0 && N + 1 < Size && Path[N - 1] != '/')
	{
		Path[N] = '/';
		Path[N + 1] = 0;
	}
}

static int KhgExeDir(char* Out, size_t OutSize)
{
	if (!Out || OutSize == 0)
		return 0;
	Out[0] = 0;
	ssize_t N = readlink("/proc/self/exe", Out, OutSize - 1);
	if (N <= 0)
		return 0;
	Out[N] = 0;
	char* Slash = strrchr(Out, '/');
	if (!Slash)
		return 0;
	*Slash = 0;
	return 1;
}

static const char* KhgEnvOrEmpty(const char* Name)
{
	const char* V = getenv(Name);
	return V ? V : "";
}

static int KhgFileFirstLine(const char* Path, char* Out, size_t OutSize)
{
	if (!Path || !Out || OutSize == 0)
		return 0;
	FILE* F = fopen(Path, "rb");
	if (!F)
		return 0;
	if (!fgets(Out, (int)OutSize, F))
	{
		fclose(F);
		return 0;
	}
	fclose(F);
	size_t N = strlen(Out);
	while (N > 0 && (Out[N - 1] == '\n' || Out[N - 1] == '\r' || Out[N - 1] == ' ' || Out[N - 1] == '\t'))
		Out[--N] = 0;
	return Out[0] != 0;
}

static int KhgCopyFile(const char* Src, const char* Dst)
{
	FILE* In = fopen(Src, "rb");
	if (!In)
		return 0;
	FILE* Out = fopen(Dst, "wb");
	if (!Out)
	{
		fclose(In);
		return 0;
	}
	char Buf[8192];
	size_t Got;
	int Ok = 1;
	while ((Got = fread(Buf, 1, sizeof(Buf), In)) > 0)
	{
		if (fwrite(Buf, 1, Got, Out) != Got)
		{
			Ok = 0;
			break;
		}
	}
	if (fflush(Out) != 0)
		Ok = 0;
	fclose(Out);
	fclose(In);
	if (!Ok)
		unlink(Dst);
	return Ok;
}

static void KhgConfigHome(char* Out, size_t OutSize)
{
	const char* X = getenv("XDG_CONFIG_HOME");
	if (X && X[0])
		KhgJoin(Out, OutSize, X, "khg");
	else
	{
		char Tmp[PATH_MAX];
		KhgJoin(Tmp, sizeof(Tmp), KhgEnvOrEmpty("HOME"), ".config/khg");
		KhgSet(Out, OutSize, Tmp);
	}
}

static void KhgDataHome(char* Out, size_t OutSize)
{
	const char* X = getenv("XDG_DATA_HOME");
	if (X && X[0])
		KhgJoin(Out, OutSize, X, "khg");
	else
	{
		char Tmp[PATH_MAX];
		KhgJoin(Tmp, sizeof(Tmp), KhgEnvOrEmpty("HOME"), ".local/share/khg");
		KhgSet(Out, OutSize, Tmp);
	}
}

const char* KhgConfigTemplatePath(void)
{
	static char Template[PATH_MAX];
	Template[0] = 0;

	const char* E = getenv("KHG_CONFIG_TEMPLATE");
	if (E && KhgIsFile(E))
	{
		KhgSet(Template, sizeof(Template), E);
		return Template;
	}

	const char* AppDir = getenv("APPDIR");
	if (AppDir && AppDir[0])
	{
		KhgJoin(Template, sizeof(Template), AppDir, "usr/share/khg/Unreal.ini.default");
		if (KhgIsFile(Template))
			return Template;
	}

	char Exe[PATH_MAX];
	if (KhgExeDir(Exe, sizeof(Exe)))
	{
		KhgJoin(Template, sizeof(Template), Exe, "../share/khg/Unreal.ini.default");
		if (KhgIsFile(Template))
			return Template;
	}

	if (KHG_SOURCE_TEMPLATE[0] && KhgIsFile(KHG_SOURCE_TEMPLATE))
	{
		KhgSet(Template, sizeof(Template), KHG_SOURCE_TEMPLATE);
		return Template;
	}
	return NULL;
}

int KhgValidateDataRoot(const char* root, char* why, int whySize)
{
	if (why && whySize > 0)
		why[0] = 0;
	if (!root || !root[0])
	{
		if (why) snprintf(why, whySize, "no data root selected");
		return 0;
	}
	char SystemDir[PATH_MAX];
	KhgJoin(SystemDir, sizeof(SystemDir), root, "System");

	if (!KhgFileReadableCI(SystemDir, "Core.u"))
	{
		if (why) snprintf(why, whySize, "missing System/Core.u");
		return 0;
	}
	if (!KhgFileReadableCI(SystemDir, "Engine.u"))
	{
		if (why) snprintf(why, whySize, "missing System/Engine.u");
		return 0;
	}
	if (!KhgFileReadableCI(SystemDir, "Klingons.u"))
	{
		if (why) snprintf(why, whySize, "missing System/Klingons.u");
		return 0;
	}
	char MapsDir[PATH_MAX];
	KhgJoin(MapsDir, sizeof(MapsDir), root, "Maps");
	if (!KhgIsDir(MapsDir))
	{
		if (why) snprintf(why, whySize, "missing Maps/");
		return 0;
	}
	if (!KhgDirHasMap(MapsDir))
	{
		if (why) snprintf(why, whySize, "Maps/ contains no .unr");
		return 0;
	}
	return 1;
}

int KhgRememberDataRoot(const char* root)
{
	if (!root || !root[0])
		return 0;
	char ConfDir[PATH_MAX], Conf[PATH_MAX];
	KhgConfigHome(ConfDir, sizeof(ConfDir));
	if (!KhgMakeDirs(ConfDir))
		return 0;
	KhgJoin(Conf, sizeof(Conf), ConfDir, "data-root.conf");
	FILE* F = fopen(Conf, "wb");
	if (!F)
		return 0;
	fprintf(F, "%s\n", root);
	fflush(F);
	fclose(F);
	return 1;
}

int KhgEnsureUserLayout(char* err, int errSize)
{
	if (err && errSize > 0)
		err[0] = 0;
	if (!GUserRoot[0])
	{
		if (err) snprintf(err, errSize, "user root is not initialised");
		return 0;
	}
	if (!KhgMakeDirs(GUserSystem) || !KhgMakeDirs(GSaveDir) ||
	    !KhgMakeDirs(GCacheDir))
	{
		if (err) snprintf(err, errSize, "could not create writable layout under %s", GUserRoot);
		return 0;
	}

	int NeedConfig = !KhgIsFile(GConfigPath);
	if (!NeedConfig)
	{
		struct stat St;
		if (stat(GConfigPath, &St) == 0 && St.st_size == 0)
			NeedConfig = 1;
	}
	if (NeedConfig)
	{
		char Bak[PATH_MAX];
		snprintf(Bak, sizeof(Bak), "%s.bak", GConfigPath);
		if (KhgIsFile(Bak) && KhgCopyFile(Bak, GConfigPath))
			return 1;

		const char* Template = KhgConfigTemplatePath();
		if (!Template)
		{
			if (err) snprintf(err, errSize,
				"Unreal.ini is missing and no template was found "
				"(set KHG_CONFIG_TEMPLATE or install usr/share/khg/Unreal.ini.default)");
			return 0;
		}
		if (!KhgCopyFile(Template, GConfigPath))
		{
			if (err) snprintf(err, errSize, "could not create %s from %s", GConfigPath, Template);
			return 0;
		}
	}
	return 1;
}

int KhgPathsInit(const char* dataRootArg, const char* userRootArg, int portable,
                 char* err, int errSize)
{
	if (err && errSize > 0)
		err[0] = 0;

	char Selected[PATH_MAX];
	Selected[0] = 0;
	char LastWhy[256];
	LastWhy[0] = 0;

	/* 1. explicit argument, 2. environment, 3. remembered path. */
	const char* Explicit = dataRootArg;
	if (!Explicit || !Explicit[0])
	{
		const char* E = getenv("KHG_DATA_ROOT");
		if (E && E[0])
			Explicit = E;
	}

	if (Explicit && Explicit[0])
	{
		char Why[256];
		if (!KhgValidateDataRoot(Explicit, Why, sizeof(Why)))
		{
			if (err) snprintf(err, errSize, "invalid data root %s: %s", Explicit, Why);
			return 0;
		}
		KhgSet(Selected, sizeof(Selected), Explicit);
	}
	else
	{
		char ConfDir[PATH_MAX], Conf[PATH_MAX], Remembered[PATH_MAX];
		KhgConfigHome(ConfDir, sizeof(ConfDir));
		KhgJoin(Conf, sizeof(Conf), ConfDir, "data-root.conf");
		if (KhgFileFirstLine(Conf, Remembered, sizeof(Remembered)))
		{
			char Why[256];
			if (KhgValidateDataRoot(Remembered, Why, sizeof(Why)))
				KhgSet(Selected, sizeof(Selected), Remembered);
			else
				KhgSet(LastWhy, sizeof(LastWhy), Why);
		}
	}

	/* 4. XDG data dir, 5. portable next to the image/executable, 6. CWD. */
	if (!Selected[0])
	{
		char Candidate[PATH_MAX], Why[256];
		KhgDataHome(Candidate, sizeof(Candidate));
		{
			char Tmp[PATH_MAX];
			KhgJoin(Tmp, sizeof(Tmp), Candidate, "game");
			KhgSet(Candidate, sizeof(Candidate), Tmp);
		}
		if (KhgValidateDataRoot(Candidate, Why, sizeof(Why)))
			KhgSet(Selected, sizeof(Selected), Candidate);
		else
			KhgSet(LastWhy, sizeof(LastWhy), Why);
	}
	if (!Selected[0])
	{
		char Base[PATH_MAX], Candidate[PATH_MAX], Why[256];
		const char* Image = getenv("APPIMAGE");
		if (Image && Image[0])
		{
			KhgSet(Base, sizeof(Base), Image);
			char* Slash = strrchr(Base, '/');
			if (Slash) *Slash = 0;
		}
		else if (!KhgExeDir(Base, sizeof(Base)))
			Base[0] = 0;
		if (Base[0])
		{
			KhgJoin(Candidate, sizeof(Candidate), Base, "KHG");
			if (KhgValidateDataRoot(Candidate, Why, sizeof(Why)))
				KhgSet(Selected, sizeof(Selected), Candidate);
			else
				KhgSet(LastWhy, sizeof(LastWhy), Why);
		}
	}
	if (!Selected[0])
	{
		char Cwd[PATH_MAX], Why[256];
		if (getcwd(Cwd, sizeof(Cwd)))
		{
			char Tmp[PATH_MAX];
			KhgJoin(Tmp, sizeof(Tmp), Cwd, "KHG");
			KhgSet(Cwd, sizeof(Cwd), Tmp);
			if (KhgValidateDataRoot(Cwd, Why, sizeof(Why)))
				KhgSet(Selected, sizeof(Selected), Cwd);
			else
				KhgSet(LastWhy, sizeof(LastWhy), Why);
		}
	}

	if (!Selected[0])
	{
		if (err) snprintf(err, errSize,
			"no Klingon Honor Guard data root found%s%s. Set KHG_DATA_ROOT, pass "
			"--data-root, or put the retail data in $XDG_DATA_HOME/khg/game.",
			LastWhy[0] ? ": " : "", LastWhy);
		return 0;
	}

	KhgSet(GDataRoot, sizeof(GDataRoot), Selected);
	{
		char Tmp[PATH_MAX];
		KhgJoin(Tmp, sizeof(Tmp), GDataRoot, "System");
		KhgSet(GDataSystem, sizeof(GDataSystem), Tmp);
	}
	KhgEnsureTrailingSlash(GDataSystem, sizeof(GDataSystem));

	/* User root */
	char UserCandidate[PATH_MAX];
	UserCandidate[0] = 0;
	const char* UserExplicit = userRootArg;
	if ((!UserExplicit || !UserExplicit[0]) && getenv("KHG_USER_ROOT"))
		UserExplicit = getenv("KHG_USER_ROOT");
	if (UserExplicit && UserExplicit[0])
		KhgSet(UserCandidate, sizeof(UserCandidate), UserExplicit);
	else
	{
		int Portable = portable || getenv("KHG_PORTABLE") != NULL ||
			(KHG_LINUX_PORTABLE_DEFAULT != 0);
		if (Portable)
		{
			char Base[PATH_MAX];
			const char* Image = getenv("APPIMAGE");
			if (Image && Image[0])
			{
				KhgSet(Base, sizeof(Base), Image);
				char* Slash = strrchr(Base, '/');
				if (Slash) *Slash = 0;
			}
			else if (!KhgExeDir(Base, sizeof(Base)))
				Base[0] = 0;
			if (Base[0])
				KhgJoin(UserCandidate, sizeof(UserCandidate), Base, "khg-data");
		}
		if (!UserCandidate[0])
			KhgDataHome(UserCandidate, sizeof(UserCandidate));
	}

	KhgSet(GUserRoot, sizeof(GUserRoot), UserCandidate);
	{
		char Tmp[PATH_MAX];
		KhgJoin(Tmp, sizeof(Tmp), GUserRoot, "System");
		KhgSet(GUserSystem, sizeof(GUserSystem), Tmp);
	}
	KhgEnsureTrailingSlash(GUserSystem, sizeof(GUserSystem));

	KhgJoin(GConfigPath, sizeof(GConfigPath), GUserRoot, "System/Unreal.ini");
	KhgJoin(GSaveDir, sizeof(GSaveDir), GUserRoot, "Save");
	KhgEnsureTrailingSlash(GSaveDir, sizeof(GSaveDir));
	KhgJoin(GCacheDir, sizeof(GCacheDir), GUserRoot, "Cache");
	KhgEnsureTrailingSlash(GCacheDir, sizeof(GCacheDir));
	KhgJoin(GLogDir, sizeof(GLogDir), GUserRoot, "System");
	KhgEnsureTrailingSlash(GLogDir, sizeof(GLogDir));

	setenv("KHG_DATA_ROOT", GDataRoot, 1);
	setenv("KHG_USER_ROOT", GUserRoot, 1);
	setenv("KHG_SAVE_DIR", GSaveDir, 1);

	if (!KhgEnsureUserLayout(err, errSize))
		return 0;

	/* Remember only roots selected explicitly or by a previously remembered
	   path; do not rewrite the pointer file on every launch. */
	if (Explicit && Explicit[0])
		KhgRememberDataRoot(GDataRoot);

	return 1;
}

const char* KhgDataRoot(void)       { return GDataRoot; }
const char* KhgDataSystemDir(void)  { return GDataSystem; }
const char* KhgUserRoot(void)       { return GUserRoot; }
const char* KhgUserSystemDir(void)  { return GUserSystem; }
const char* KhgConfigPath(void)     { return GConfigPath; }
const char* KhgSaveDir(void)        { return GSaveDir; }
const char* KhgCacheDir(void)       { return GCacheDir; }
const char* KhgLogDir(void)         { return GLogDir; }
