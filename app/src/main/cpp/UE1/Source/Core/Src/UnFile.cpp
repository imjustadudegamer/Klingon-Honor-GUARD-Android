/*=============================================================================
	UnFile.cpp: Various file-management functions.
	Copyright 1997 Epic MegaGames, Inc. This software is a trade secret.

	Revision history:
		* Created by Tim Sweeney
=============================================================================*/

#include "CorePrivate.h"
#ifdef PLATFORM_ANDROID
#include <android/log.h> // UNREAL_ANDROID_UNFILE_LOGCAT_INCLUDE
#endif

#include <math.h>
#include <float.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef PLATFORM_WIN32
#include <direct.h>
#include <io.h>
#else
#include <ctype.h>
#include <dirent.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>


// UNREAL_ANDROID_CONFIG_PATHS_BEGIN
#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
#include <android/log.h>
#include <errno.h>
#include "SDL.h"

#ifndef UE1_ANDROID_LOG_TAG
#define UE1_ANDROID_LOG_TAG "UE1Config"
#endif

#define UE1_ANDROID_LOGI(...) __android_log_print(ANDROID_LOG_INFO,  UE1_ANDROID_LOG_TAG, __VA_ARGS__)
#define UE1_ANDROID_LOGW(...) __android_log_print(ANDROID_LOG_WARN,  UE1_ANDROID_LOG_TAG, __VA_ARGS__)
#define UE1_ANDROID_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, UE1_ANDROID_LOG_TAG, __VA_ARGS__)

static UBOOL GAndroidFSReady = false;
static char GAndroidExternalFilesDir[1024] = "";
static char GAndroidUnrealRootDir[1024] = "";
static char GAndroidUnrealSystemDir[1024] = "";
static char GAndroidUnrealSaveDir[1024] = "";

static void AndroidEnsureTrailingSlash( char* Path, INT MaxLen )
{
	if( !Path || !Path[0] )
		return;

	INT Len = appStrlen( Path );
	if( Len > 0 && Path[Len - 1] != '/' && Len + 1 < MaxLen )
	{
		Path[Len] = '/';
		Path[Len + 1] = 0;
	}
}

static UBOOL AndroidDirExists( const char* Path )
{
	struct stat St;
	return Path && stat( Path, &St ) == 0 && S_ISDIR( St.st_mode );
}

static UBOOL AndroidFileExistsReadable( const char* Path )
{
	struct stat St;
	return Path && stat( Path, &St ) == 0 && S_ISREG( St.st_mode ) && access( Path, R_OK ) == 0;
}

static UBOOL AndroidDirHasAnyUnr( const char* Path )
{
	DIR* D = opendir( Path );
	if( !D )
		return false;

	UBOOL Found = false;
	for( struct dirent* E = readdir( D ); E; E = readdir( D ) )
	{
		const char* Name = E->d_name;
		if( !Name )
			continue;
		const char* Dot = strrchr( Name, '.' );
		if( Dot && appStricmp( Dot, ".unr" ) == 0 )
		{
			Found = true;
			break;
		}
	}
	closedir( D );
	return Found;
}

// Case-insensitive "does <Dir>/<Name> exist and is readable". Android's FS is case-sensitive, but a
// user's imported game data may vary the casing of Core.u / Klingons.u / Entry.unr etc. Tries the exact
// name first (fast path), then scans the directory for a case-insensitive match.
static UBOOL AndroidFileExistsReadableCI( const char* Dir, const char* Name )
{
	if( !Dir || !Name || !Name[0] )
		return false;

	char Path[1024];
	snprintf( Path, sizeof(Path), "%s/%s", Dir, Name );
	if( AndroidFileExistsReadable( Path ) )
		return true;

	DIR* D = opendir( Dir );
	if( !D )
		return false;

	UBOOL Found = false;
	for( struct dirent* E = readdir( D ); E; E = readdir( D ) )
	{
		if( appStricmp( E->d_name, Name ) == 0 )
		{
			snprintf( Path, sizeof(Path), "%s/%s", Dir, E->d_name );
			Found = AndroidFileExistsReadable( Path );
			break;
		}
	}
	closedir( D );
	return Found;
}

static UBOOL AndroidLooksLikeUnrealRoot( const char* Root )
{
	if( !Root || !Root[0] )
		return false;

	// Case-insensitive detection so an import whose files differ only in case is still recognised
	// (the package loader, appFopen, is likewise case-insensitive on Android).
	char SystemDir[1024], MapsDir[1024];
	snprintf( SystemDir, sizeof(SystemDir), "%s/System", Root );
	if( !AndroidFileExistsReadableCI( SystemDir, "Core.u" ) )
		return false;
	if( !AndroidFileExistsReadableCI( SystemDir, "Engine.u" ) )
		return false;
	if( !AndroidFileExistsReadableCI( SystemDir, "Klingons.u" ) )
		return false;

	snprintf( MapsDir, sizeof(MapsDir), "%s/Maps", Root );
	if( !AndroidDirExists( MapsDir ) )
		return false;

	return AndroidFileExistsReadableCI( MapsDir, "Entry.unr" ) || AndroidDirHasAnyUnr( MapsDir );
}

static void AndroidSetUnrealRoot( const char* Root )
{
	if( !Root || !Root[0] )
		return;

	appStrncpy( GAndroidUnrealRootDir, Root, sizeof(GAndroidUnrealRootDir) - 1 );
	GAndroidUnrealRootDir[sizeof(GAndroidUnrealRootDir) - 1] = 0;
	AndroidEnsureTrailingSlash( GAndroidUnrealRootDir, sizeof(GAndroidUnrealRootDir) );

	snprintf( GAndroidUnrealSystemDir, sizeof(GAndroidUnrealSystemDir), "%sSystem/", GAndroidUnrealRootDir );
	snprintf( GAndroidUnrealSaveDir,   sizeof(GAndroidUnrealSaveDir),   "%sSave/",   GAndroidUnrealRootDir );

	GAndroidUnrealSystemDir[sizeof(GAndroidUnrealSystemDir) - 1] = 0;
	GAndroidUnrealSaveDir[sizeof(GAndroidUnrealSaveDir) - 1] = 0;
}

// UNREAL_ANDROID_OBB_ROOT_V151: derive the OBB Unreal root from the app external-files dir, i.e.
// transform ".../Android/data/<pkg>/files" into ".../Android/obb/<pkg>/Unreal". This mirrors Java's
// getObbDir()/Unreal without needing JNI here, and is only a fallback: normally Java hands us the
// exact path via the UE1_ANDROID_ROOT env var.
static void AndroidDeriveObbUnrealRoot( const char* ExternalFilesDir, char* Out, INT OutSize )
{
	if( Out && OutSize > 0 )
		Out[0] = 0;
	if( !ExternalFilesDir || !ExternalFilesDir[0] || !Out || OutSize <= 0 )
		return;

	const char* Marker = "/Android/data/";
	const char* Found = strstr( ExternalFilesDir, Marker );
	if( !Found )
		return;

	// Prefix = everything before "/Android/data/" (e.g. "/storage/emulated/0").
	INT PrefixLen = (INT)( Found - ExternalFilesDir );

	// Package = the single path component right after the marker.
	const char* PkgStart = Found + strlen( Marker );
	const char* PkgEnd = PkgStart;
	while( *PkgEnd && *PkgEnd != '/' )
		++PkgEnd;
	INT PkgLen = (INT)( PkgEnd - PkgStart );
	if( PkgLen <= 0 )
		return;

	char Prefix[1024];
	if( PrefixLen >= (INT)sizeof(Prefix) )
		PrefixLen = (INT)sizeof(Prefix) - 1;
	memcpy( Prefix, ExternalFilesDir, PrefixLen );
	Prefix[PrefixLen] = 0;

	char Pkg[256];
	if( PkgLen >= (INT)sizeof(Pkg) )
		PkgLen = (INT)sizeof(Pkg) - 1;
	memcpy( Pkg, PkgStart, PkgLen );
	Pkg[PkgLen] = 0;

	snprintf( Out, OutSize, "%s/Android/obb/%s/Unreal", Prefix, Pkg );
	Out[OutSize - 1] = 0;
}
static void AndroidMakeDirsRecursive( const char* Path )
{
	if( !Path || !Path[0] )
		return;

	char Tmp[1024];
	appStrncpy( Tmp, Path, sizeof(Tmp) - 1 );
	Tmp[sizeof(Tmp) - 1] = 0;

	INT Len = appStrlen( Tmp );
	if( Len > 1 && Tmp[Len - 1] == '/' )
		Tmp[Len - 1] = 0;

	for( char* P = Tmp + 1; *P; ++P )
	{
		if( *P == '/' )
		{
			*P = 0;
			if( Tmp[0] && !AndroidDirExists( Tmp ) )
				mkdir( Tmp, 0775 );
			*P = '/';
		}
	}

	if( !AndroidDirExists( Tmp ) )
	{
		if( mkdir( Tmp, 0775 ) != 0 && errno != EEXIST )
			UE1_ANDROID_LOGE( "mkdir failed: %s errno=%d %s", Tmp, errno, strerror(errno) );
	}
}

static void AndroidMakeParentDirForFile( const char* Filename )
{
	if( !Filename || !Filename[0] )
		return;

	char Dir[1024];
	appStrncpy( Dir, Filename, sizeof(Dir) - 1 );
	Dir[sizeof(Dir) - 1] = 0;

	char* Slash = strrchr( Dir, '/' );
	if( !Slash )
		return;

	*Slash = 0;
	AndroidMakeDirsRecursive( Dir );
}

static const char* AndroidBaseName( const char* Filename )
{
	const char* Base = Filename ? Filename : "";

	for( const char* P = Base; *P; ++P )
	{
		if( *P == '/' || *P == '\\' || *P == ':' )
			Base = P + 1;
	}
	return Base;
}

static UBOOL AndroidLooksLikeIni( const char* Filename )
{
	if( !Filename || !Filename[0] )
		return false;

	const char* Dot = strrchr( AndroidBaseName(Filename), '.' );
	return Dot && appStricmp( Dot, ".ini" ) == 0;
}

// UNREAL_ANDROID_SINGLE_INI_V151: the old AndroidCopyIfExists / AndroidCreateMinimalIni /
// AndroidEnsureIniFile helpers were removed. Native no longer synthesizes ANY .ini file. Unreal.ini
// is the single config file and the Java bootstrap (UnrealDataPaths) writes a complete one before
// native init; User.ini / AndroidController.ini / AndroidUI.ini are gone. Not creating stubs here
// also removes the ConfigNotFound trap where a bare native stub shadowed a proper config.
CORE_API void appAndroidInitFileSystem()
{
	if( GAndroidFSReady )
		return;

	// UNREAL_ANDROID_CONFIG_ROOT_FALLBACK_V16
	// Java can find /storage/emulated/0/Unreal correctly, but the native file
	// layer may be initialized before SDL_main argv/env propagation is visible.
	// Therefore the native filesystem layer performs the same data-root scan.
	const char* Base = SDL_AndroidGetExternalStoragePath();
	if( !Base || !Base[0] )
	{
		UE1_ANDROID_LOGW( "SDL_AndroidGetExternalStoragePath failed: %s", SDL_GetError() );
		Base = SDL_AndroidGetInternalStoragePath();
	}
	if( !Base || !Base[0] )
		Base = "/storage/emulated/0/Android/data/com.khg.android/files";

	appStrncpy( GAndroidExternalFilesDir, Base, sizeof(GAndroidExternalFilesDir) - 1 );
	GAndroidExternalFilesDir[sizeof(GAndroidExternalFilesDir) - 1] = 0;
	AndroidEnsureTrailingSlash( GAndroidExternalFilesDir, sizeof(GAndroidExternalFilesDir) );

	// UNREAL_ANDROID_OBB_ROOT_V151: the data root is ALWAYS the app OBB dir
	// (Android/obb/<pkg>/Unreal). The Java launcher hands us the exact path via UE1_ANDROID_ROOT
	// (it uses getObbDir()); if that is somehow unset we derive the same path from the app
	// external-files dir. We force-set the root UNCONDITIONALLY — not gated on data being present —
	// so the native engine and the Java config bootstrap always agree on ONE root. The old scan of
	// /sdcard/Unreal and every /storage and /mnt volume was removed: it made the root
	// nondeterministic ("randomly on the SD card") and could select a different root than the one
	// Java wrote the config into, booting straight into Core.Errors.ConfigNotFound /
	// Engine.Errors.LoadEntry.
	char ObbRoot[1024];
	ObbRoot[0] = 0;
	const char* EnvRoot = getenv( "UE1_ANDROID_ROOT" );
	if( EnvRoot && EnvRoot[0] )
	{
		appStrncpy( ObbRoot, EnvRoot, sizeof(ObbRoot) - 1 );
		ObbRoot[sizeof(ObbRoot) - 1] = 0;
		UE1_ANDROID_LOGI( "FS root from UE1_ANDROID_ROOT: %s", ObbRoot );
	}
	else
	{
		AndroidDeriveObbUnrealRoot( GAndroidExternalFilesDir, ObbRoot, sizeof(ObbRoot) );
		if( ObbRoot[0] )
			UE1_ANDROID_LOGI( "FS root derived from OBB: %s", ObbRoot );
	}

	if( ObbRoot[0] )
	{
		AndroidSetUnrealRoot( ObbRoot );
	}
	else
	{
		// Absolute last resort so we never boot with an empty root: the app-specific writable dir.
		char AppSpecific[1024];
		snprintf( AppSpecific, sizeof(AppSpecific), "%sUnreal", GAndroidExternalFilesDir );
		AndroidSetUnrealRoot( AppSpecific );
		UE1_ANDROID_LOGW( "FS root fell back to app-specific dir: %s", GAndroidUnrealRootDir );
	}

	if( !AndroidLooksLikeUnrealRoot( GAndroidUnrealRootDir ) )
		UE1_ANDROID_LOGW( "FS root has no readable game data yet: %s (import required)", GAndroidUnrealRootDir );

	AndroidMakeDirsRecursive( GAndroidUnrealRootDir );
	AndroidMakeDirsRecursive( GAndroidUnrealSystemDir );
	AndroidMakeDirsRecursive( GAndroidUnrealSaveDir );

	UE1_ANDROID_LOGI( "External files dir: %s", GAndroidExternalFilesDir );
	UE1_ANDROID_LOGI( "Unreal root dir:    %s", GAndroidUnrealRootDir );
	UE1_ANDROID_LOGI( "Unreal system dir:  %s", GAndroidUnrealSystemDir );
	UE1_ANDROID_LOGI( "Unreal save dir:    %s", GAndroidUnrealSaveDir );

	// UNREAL_ANDROID_OBB_ROOT_V151 / config hardening: do NOT synthesize a Unreal.ini here. The Java
	// bootstrap (UnrealDataPaths.ensureWritableConfigFiles) writes a COMPLETE config into this exact
	// root before native init. A native-created stub would be missing [Core.System] Paths, the [URL]
	// fields, and the [Engine.Engine] class keys — which boots straight into
	// Core.Errors.ConfigNotFound / Engine.Errors.LoadEntry. If it is missing here, log it loudly
	// instead of masking the real problem with an unusable stub.
	{
		char UnrealIniPath[1024];
		snprintf( UnrealIniPath, sizeof(UnrealIniPath), "%sUnreal.ini", GAndroidUnrealSystemDir );
		UnrealIniPath[sizeof(UnrealIniPath) - 1] = 0;
		if( appFSize( UnrealIniPath ) <= 0 )
			UE1_ANDROID_LOGE( "Unreal.ini missing/empty at engine root: %s (Java config bootstrap did not run for this root)", UnrealIniPath );
		else
			UE1_ANDROID_LOGI( "Config present: %s", UnrealIniPath );
	}

	setenv( "UE1_ANDROID_ROOT", GAndroidUnrealRootDir, 1 );
	setenv( "HOME", GAndroidUnrealRootDir, 1 );

	GAndroidFSReady = true;
}
CORE_API const char* appAndroidExternalFilesDir()
{
	appAndroidInitFileSystem();
	return GAndroidExternalFilesDir;
}

CORE_API const char* appAndroidUnrealRootDir()
{
	appAndroidInitFileSystem();
	return GAndroidUnrealRootDir;
}

CORE_API const char* appAndroidUnrealSystemDir()
{
	appAndroidInitFileSystem();
	return GAndroidUnrealSystemDir;
}

CORE_API const char* appAndroidUnrealSaveDir()
{
	appAndroidInitFileSystem();
	return GAndroidUnrealSaveDir;
}
#endif
// UNREAL_ANDROID_CONFIG_PATHS_END


#endif

/*-----------------------------------------------------------------------------
	Options.
-----------------------------------------------------------------------------*/

// To force memory leak checking.
#undef CHECK_ALLOCS
#define CHECK_ALLOCS 0

/*-----------------------------------------------------------------------------
	FArchive implementation.
-----------------------------------------------------------------------------*/

//
// Serialize a string.
//
void FArchive::String( char* S, INT MaxLength )
{
	guardSlow(FArchive::String);
	check(MaxLength>0);
	INT Count;
	for( Count=0; Count<MaxLength-1; Count++ )
	{
		Serialize( &S[Count], 1 );
		if( S[Count] == 0 )
			break;
	}
	S[Count] = 0;
	unguardSlow;
}

//
// Printf-style serialization.
//
void FArchive::Printf( const char* Fmt, ... )
{
	char TempStr[4096];
	GET_VARARGS(TempStr,Fmt);

	guard(FArchive::Printf);
	check(IsSaving());
	String( TempStr, ARRAY_COUNT(TempStr) );
	unguard;
}

/*-----------------------------------------------------------------------------
	FArray implementation.
-----------------------------------------------------------------------------*/

void FArray::Realloc( INT ElementSize )
{
	guard(FArray::Realloc);
	Data = appRealloc( Data, ArrayMax*ElementSize, "FArray" );
	unguardf(( "%i*%i", ArrayMax, ElementSize ));
}

void FArray::Remove( INT Index, INT Count, INT ElementSize )
{
	guardSlow(FArray::Remove);
	if( Count )
	{
		appMemmove
		(
			(BYTE*)Data + (Index      ) * ElementSize,
			(BYTE*)Data + (Index+Count) * ElementSize,
			(ArrayNum - Index - Count ) * ElementSize
		);
		ArrayNum -= Count;
		if
		(	(3*ArrayNum<2*ArrayMax || (ArrayMax-ArrayNum)*ElementSize>=16384)
		&&	(ArrayMax-ArrayNum>64 || ArrayNum==0) )
		{
			ArrayMax = ArrayNum;
			Realloc( ElementSize );
		}
	}
	check(ArrayNum>=0);
	check(ArrayMax>=ArrayNum);
	unguardSlow;
}

/*-----------------------------------------------------------------------------
	FString implementation.
-----------------------------------------------------------------------------*/

UBOOL FString::Parse( const char* Stream, const char* Match )
{
	guard(FString::Parse);
	char Temp[4096];
	if( ::Parse( Stream, Match, Temp, ARRAY_COUNT(Temp) ) )
	{
		*this = Temp;
		return 1;
	}
	else return 0;
	unguard;
}

void FString::Appendf( const char* Fmt, ... )
{
	char TempStr[4096];
	GET_VARARGS( TempStr, Fmt );
	*this += TempStr;
}

void FString::Setf( const char* Fmt, ... )
{
	char TempStr[4096];
	GET_VARARGS( TempStr, Fmt );
	*this = TempStr;
}

/*-----------------------------------------------------------------------------
	Memory functions.
-----------------------------------------------------------------------------*/

#if CHECK_ALLOCS
//
// An entry that tracks one allocated memory block.
//
static class FTrackedAllocation
{
public:
	void* Ptr;
	int Size;
	char Name[NAME_SIZE];
	FTrackedAllocation* Next;
} *GTrackedAllocations=NULL;

//
// Add a new allocation to the list of tracked allocations.
//
static void AddTrackedAllocation( void* Ptr, INT Size, const char* Name )
{
	guard(AddTrackedAllocation);
	FTrackedAllocation* A = (FTrackedAllocation*)malloc(sizeof(FTrackedAllocation));

	A->Ptr		= Ptr;
	A->Size		= Size;
	A->Next		= GTrackedAllocations;

	appStrncpy( A->Name, Name, NAME_SIZE );

	GTrackedAllocations = A;
	unguard;
}

//
// Delete an existing allocation from the list.
// Returns the original (pre-alignment) pointer.
//
static void* DeleteTrackedAllocation( void* Ptr )
{
	guard(DeleteTrackedAllocation);
	FTrackedAllocation** PrevLink = &GTrackedAllocations;
	FTrackedAllocation* A = GTrackedAllocations;
	while( A )
	{
		if( A->Ptr == Ptr )
		{
			void* Result = A->Ptr;
			*PrevLink = A->Next;
			free(A);
			return Result;
		}
		PrevLink = &A->Next;
		A        = A->Next;
	}
	appErrorf( "%s", "Allocation not found" );
	return NULL;
	unguard;
}
#endif

//
// Display a list of all tracked allocations that haven't been freed.
//
CORE_API void appDumpAllocs( FOutputDevice* Out )
{
	guard(DumpTrackedAllocations);
#if CHECK_ALLOCS
	INT Count=0;
	for( FTrackedAllocation* A = GTrackedAllocations; A; A=A->Next )
	{
		//Out->Logf( NAME_Exit, "Unfreed: %s (%i)", A->Name, A->Size );
		Count += A->Size;
	}
	debugf( "Total: %fM", Count / 1024.0 / 1024.0 );
#else
	debugf( NAME_Exit, "Allocation checking disabled" );
#endif
	unguard;
}
CORE_API void* appMalloc( INT Size, const char* Tag )
{
	guard(appMalloc);
	check(Size>0);

	void* Ptr = malloc( Size );
	check(Ptr);

#if CHECK_ALLOCS
	AddTrackedAllocation( Ptr, Size, Tag );
#endif

	return Ptr;
	unguard;
}
CORE_API void appFree( void* Ptr )
{
	guard(appFree);
	check(Ptr);

#if CHECK_ALLOCS
	DeleteTrackedAllocation( Ptr );
#endif

	free( Ptr );

	unguard;
}

CORE_API void* operator new( size_t Size )
{
	guard( "operator new" );
	return appMalloc( Size, "new" );
	unguard;
}

CORE_API void operator delete( void* Ptr ) noexcept
{
	if( Ptr )
		appFree( Ptr );
}
CORE_API void* appRealloc( void* Ptr, INT NewSize, const char* Tag )
{
	guard(appRealloc);
	check(NewSize>=0);

#if CHECK_ALLOCS
	if( Ptr==NULL )
	{
		if( NewSize==0 )
		{
			return NULL;
		}
		else
		{
			return appMalloc( NewSize, Tag );
		}
	}
	else
	{
		if( NewSize==0 )
		{
			DeleteTrackedAllocation( Ptr );
			return NULL;
		}
		else
		{
			for( FTrackedAllocation *A = GTrackedAllocations; A; A=A->Next )
				if( A->Ptr == Ptr )
					break;
			if( !A )
				appErrorf( "Allocation %s not found ", Tag );
			A->Ptr = realloc( Ptr, NewSize );
			A->Size = NewSize;
			return A->Ptr;
		}
	}
#else
#ifndef PLATFORM_MSVC
	// MSVC realloc() frees memory when NewSize is 0
	if( Ptr && NewSize == 0 )
	{
		free( Ptr );
		return NULL;
	}
#endif
	return realloc( Ptr, NewSize );
#endif

	unguardf(( "%p %i %s", (void*)Ptr, NewSize, Tag ));
}

/*-----------------------------------------------------------------------------
	Math functions.
-----------------------------------------------------------------------------*/

CORE_API DOUBLE appExp( DOUBLE Value )
{
	return exp(Value);
}
CORE_API DOUBLE appLoge( DOUBLE Value )
{
	return log(Value);
}
CORE_API DOUBLE appFmod( DOUBLE Y, DOUBLE X )
{
	return fmod(Y,X);
}
CORE_API DOUBLE appSin( DOUBLE Value )
{
	return sin(Value);
}
CORE_API DOUBLE appCos( DOUBLE Value )
{
	return cos(Value);
}
CORE_API DOUBLE appTan( DOUBLE Value )
{
	return tan(Value);
}
CORE_API DOUBLE appAtan( DOUBLE Value )
{
	return atan(Value);
}
CORE_API DOUBLE appAtan2( DOUBLE Y, FLOAT X )
{
	return atan2(Y,X);
}
CORE_API DOUBLE appSqrt( DOUBLE Value )
{
	return sqrt(Value);
}
CORE_API DOUBLE appPow( DOUBLE A, DOUBLE B )
{
	return pow(A,B);
}
CORE_API UBOOL appIsNan( DOUBLE A )
{
	return _isnan(A)==1;
}
CORE_API INT appRand()
{
	return rand();
}
CORE_API FLOAT appFrand()
{
	return rand() / (FLOAT)RAND_MAX;
}
CORE_API INT appFloor( FLOAT Value )
{
	return (INT)floorf(Value);
}
CORE_API INT appCeil( FLOAT Value )
{
	return (INT)ceilf(Value);
}
CORE_API INT appRound( FLOAT Value )
{
	return (INT)floorf(Value + 0.5f);
}

/*-----------------------------------------------------------------------------
	File functions.
-----------------------------------------------------------------------------*/

//
// Size of a file.  Returns -1 if doesn't exist.
//
CORE_API INT appFSize( const char* fname )
{
	guard(appFSize);

	FILE* f;
	long result;

	f = appFopen( fname, "rb" );
	if( f == NULL )
		return -1;

	if( fseek( f, 0, SEEK_END ) != 0 )
	{
		fclose( f );
		return -1;
	}
	result = ftell( f );
	fclose( f );
	return result;
	unguard;
}

//
// Gets the extension of a file, such as "PCX".  Returns NULL if none.
// string if there's no extension.
//
CORE_API const char* appFExt( const char* fname )
{
	guard(appFExt);

	if( strchr(fname,':') )
		fname = strchr(fname,':')+1;

	while( strchr(fname,'/') )
		fname = strchr(fname,'/')+1;

	while( strchr(fname,'.') )
		fname = strchr(fname,'.')+1;

	return fname;
	unguard;
}

//
// Find files in a directory.
// Example Dir = "c:\\place\\*.ext".
// Example Result = "test.ext"
//
CORE_API TArray<FString> appFindFiles( const char* Spec )
{
	guard(appFindFiles)
	TArray<FString> Result;

#ifdef PLATFORM_WIN32
	_finddata_t Found;
	long hFind = _findfirst( Spec, &Found );
	if( hFind != -1 )
	{
		do new(Result)FString(Found.name);
		while( _findnext( hFind, &Found )!=-1 );
	}
#else
	DIR *Dirp;
	struct dirent* Direntp;
	char Path[256];
	char File[256];
	char *Filestart;
	char *Cur;
	UBOOL Match;

	// Initialize Path to Filename.
	appStrcpy( Path, Spec );

	// Separate path and filename.
	Filestart = Path;
	for( Cur = Path; *Cur != '\0'; Cur++ )
		if( *Cur == '/' )
			Filestart = Cur + 1;

	// Store filename and remove it from Path.
	appStrcpy( File, Filestart );
	*Filestart = '\0';

	// Check for empty path.
	if (appStrlen( Path ) == 0)
		appSprintf( Path, "./" );

#if KHG_TARGET_LINUX
	// Map/package enumeration must use the retail data root, not the writable
	// user System CWD. Resolve the directory case-insensitively (Maps vs maps)
	// while leaving the wildcard filename untouched.
	{
		char DirSpec[1024];
		char Resolved[4096];
		snprintf( DirSpec, sizeof(DirSpec), "%s.", Path );
		if( appResolvePathCI( DirSpec, Resolved, sizeof(Resolved) ) )
		{
			appStrncpy( Path, Resolved, sizeof(Path) - 1 );
			Path[sizeof(Path) - 1] = 0;
		}
	}
#endif

	// Open directory, get first entry.
	Dirp = opendir( Path );
	if (Dirp == NULL)
			return Result;
	Direntp = readdir( Dirp );

	// Check each entry.
	while( Direntp != NULL )
	{
		Match = false;

		if( appStrcmp( File, "*" ) == 0 )
		{
			// Any filename.
			Match = true;
		}
		else if( appStrcmp( File, "*.*" ) == 0 )
		{
			// Any filename with a '.'.
			if( appStrchr( Direntp->d_name, '.' ) != NULL )
				Match = true;
		}
		else if( File[0] == '*' )
		{
			// "*.ext" filename.
			if( appStrstrFs( Direntp->d_name, (File + 1) ) != NULL )
				Match = true;
		}
		else if( File[appStrlen( File ) - 1] == '*' )
		{
			// "name.*" filename.
			if( appStrnicmp( Direntp->d_name, File, appStrlen( File ) - 1 ) == 0 )
				Match = true;
		}
		else if( appStrstr( File, "*" ) != NULL )
		{
			// single str.*.str match.
			char* star = appStrstr( File, "*" );
			INT filelen = appStrlen( File );
			INT starlen = appStrlen( star );
			INT starpos = filelen - (starlen - 1);
			char prefix[256];
			appStrncpy( prefix, File, starpos );
			star++;
			if( appStrnicmp( Direntp->d_name, prefix, starpos - 1 ) == 0 )
			{
				// part before * matches
				char* postfix = Direntp->d_name + (appStrlen(Direntp->d_name) - starlen) + 1;
				if ( appStricmp( postfix, star ) == 0 )
					Match = true;
			}
		}
		else
		{
			// Literal filename.
			if( appStricmp( Direntp->d_name, File ) == 0 )
				Match = true;
		}

		// Does this entry match the Filename?
		if( Match )
		{
			// Yes, add the file name to Result.
			new(Result)FString(Direntp->d_name);
		}
	
		// Get next entry.
		Direntp = readdir( Dirp );
	}

	// Close directory.
	closedir( Dirp );
#endif

	return Result;
	unguard;
}

//
// Standard file functions.
//
#if KHG_TARGET_LINUX
// Resolve a game-data path against the data root and match components
// case-insensitively. KHG stores paths as Windows strings (..\maps\M02.unr),
// while Linux is case-sensitive and uses '/', so the package/FMV loaders must
// normalize before touching the filesystem.
CORE_API UBOOL appResolvePathCI( const char* In, char* Out, INT OutSize )
{
	if( !In || !In[0] || !Out || OutSize <= 0 )
		return 0;

	char Norm[4096];
	INT N = 0;
	for( const char* P = In; *P && N < (INT)sizeof(Norm)-1; ++P )
		Norm[N++] = ( *P == '\\' ) ? '/' : *P;
	Norm[N] = 0;

	char Full[4096];
	if( Norm[0] == '/' )
		appStrncpy( Full, Norm, sizeof(Full)-1 );
	else
	{
		const char* Base = appBaseDir();
		if( !Base || !Base[0] )
			return 0;
		snprintf( Full, sizeof(Full), "%s%s", Base, Norm );
	}

	char Cur[4096];
	appStrncpy( Cur, "/", sizeof(Cur)-1 );
	char Work[4096];
	appStrncpy( Work, Full, sizeof(Work)-1 );
	char* P = Work;
	while( *P == '/' ) ++P;
	while( *P )
	{
		char* Q = strchr( P, '/' );
		if( Q ) *Q = 0;
		if( P[0] && strcmp( P, "." ) != 0 )
		{
			if( strcmp( P, ".." ) == 0 )
			{
				char* Slash = strrchr( Cur, '/' );
				if( Slash && Slash != Cur )
					*Slash = 0;
				else if( Slash == Cur )
					Cur[1] = 0;
			}
			else
			{
				char Cand[4096];
				const size_t Cl = strlen( Cur );
				const size_t Pl = strlen( P );
				if( ( strcmp( Cur, "/" ) == 0 ? Pl + 2 : Cl + Pl + 2 ) > sizeof(Cand) )
					return 0;
				if( strcmp( Cur, "/" ) == 0 )
				{
					Cand[0] = '/';
					memcpy( Cand + 1, P, Pl + 1 );
				}
				else
				{
					memcpy( Cand, Cur, Cl );
					Cand[Cl] = '/';
					memcpy( Cand + Cl + 1, P, Pl + 1 );
				}

				struct stat St;
				if( stat( Cand, &St ) != 0 )
				{
					DIR* D = opendir( Cur );
					if( !D )
						return 0;
					UBOOL Found = 0;
					struct dirent* E;
					while( ( E = readdir( D ) ) != NULL )
					{
						if( appStricmp( E->d_name, P ) == 0 )
						{
							const size_t Nl = strlen( E->d_name );
							if( ( strcmp( Cur, "/" ) == 0 ? Nl + 2 : Cl + Nl + 2 ) > sizeof(Cand) )
								return 0;
							if( strcmp( Cur, "/" ) == 0 )
							{
								Cand[0] = '/';
								memcpy( Cand + 1, E->d_name, Nl + 1 );
							}
							else
							{
								memcpy( Cand, Cur, Cl );
								Cand[Cl] = '/';
								memcpy( Cand + Cl + 1, E->d_name, Nl + 1 );
							}
							Found = 1;
							break;
						}
					}
					closedir( D );
					if( !Found )
						return 0;
				}
				appStrncpy( Cur, Cand, sizeof(Cur)-1 );
			}
		}
		if( !Q )
			break;
		P = Q + 1;
	}

	if( strlen( Cur ) >= (size_t)OutSize )
		return 0;
	appStrncpy( Out, Cur, OutSize-1 );
	struct stat St;
	return stat( Out, &St ) == 0;
}
#else
CORE_API UBOOL appResolvePathCI( const char* In, char* Out, INT OutSize )
{
	(void)In; (void)Out; (void)OutSize;
	return 0;
}
#endif

CORE_API FILE* appFopen( const char* Path, const char* Mode )
{
#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
	if( Path && Mode && Mode[0] != 'r' )
		AndroidMakeParentDirForFile( Path );
#endif

	FILE* F = fopen( Path, Mode );

#ifdef PLATFORM_CASE_SENSITIVE_FS
	if( !F && Mode && Mode[0] == 'r' )
	{
		// Case-insensitive search for Linux/Android package files.
		char DirNameBuf[1024], TmpName[2048];
		appStrncpy( DirNameBuf, Path, sizeof(DirNameBuf) - 1 );

		const char* DirName = NULL;
		const char* FileName = NULL;
		char* Slash = (char*)strrchr( DirNameBuf, '/' );
		if( Slash )
		{
			*Slash = '\0';
			DirName = DirNameBuf;
			FileName = Slash + 1;

			char* DirStart = DirNameBuf;
			if( *DirStart == '.' )
			{
				while( *DirStart == '/' || *DirStart == '.' )
					DirStart++;
				if( *DirStart )
					*DirStart = toupper( *DirStart );
			}
		}
		else
		{
			DirName = "./";
			FileName = DirNameBuf;
		}

		DIR* Dir = opendir( DirName );
		if( Dir )
		{
			struct dirent* Ent = readdir( Dir );
			while( Ent )
			{
				if( appStricmp( Ent->d_name, FileName ) == 0 )
				{
					snprintf( TmpName, sizeof(TmpName), "%s/%s", DirName, Ent->d_name );
					F = fopen( TmpName, Mode );
					break;
				}
				Ent = readdir( Dir );
			}
			closedir( Dir );
		}
	}
#endif

#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
	if( AndroidLooksLikeIni( Path ) )
	{
		if( F )
			UE1_ANDROID_LOGI( "fopen OK: mode=%s path=%s", Mode ? Mode : "?", Path ? Path : "(null)" );
		else
			UE1_ANDROID_LOGE( "fopen FAILED: mode=%s path=%s errno=%d %s", Mode ? Mode : "?", Path ? Path : "(null)", errno, strerror(errno) );
	}
#endif

	return F;
}

CORE_API INT appFclose( FILE* Stream )
{
	return fclose(Stream);
}
CORE_API INT appFseek( FILE* Stream, INT Offset, INT Origin )
{
	return fseek(Stream,Offset,Origin);
}
CORE_API INT appFtell( FILE* Stream )
{
	return ftell(Stream);
}
CORE_API INT appFwrite( const void* Buffer, INT Size, INT Count, FILE* Stream )
{
	return fwrite(Buffer,Size,Count,Stream);
}
CORE_API INT appUnlink( const char* Filename )
{
	return unlink(Filename);
}
CORE_API INT appFread( void* Buffer, INT Size, INT Count, FILE* Stream )
{
	return fread(Buffer,Size,Count,Stream);
}
CORE_API INT appFerror( FILE* F )
{
	return ferror(F);
}
CORE_API INT appMkdir( const char* Dirname )
{
#ifdef PLATFORM_WIN32
	return mkdir( Dirname );
#else
	return mkdir( Dirname, 0777 );
#endif
}
CORE_API char* appGetcwd( char* Buffer, INT MaxLen )
{
	return getcwd( Buffer, MaxLen );
}
CORE_API INT appChdir( const char* Dirname )
{
	return chdir( Dirname );
}
CORE_API INT appFprintf( FILE* F, const char* Fmt, ... )
{
	char Temp[32768];
	GET_VARARGS(Temp,Fmt);
#ifdef PLATFORM_ANDROID // UNREAL_ANDROID_APPFPRINTF_LOGCAT
	__android_log_write( ANDROID_LOG_INFO, "UE1Log", Temp );
#endif
	return appFwrite( Temp, 1, strlen(Temp), F );
}
CORE_API UBOOL appLoadFileToString( FString& Result, const char* Filename )
{
	guard(appLoadFileToString);

#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
	if( AndroidLooksLikeIni( Filename ) )
		UE1_ANDROID_LOGI( "Config load path: %s", Filename ? Filename : "(null)" );
#endif

	FILE* f = appFopen( Filename, "rb" );
	if( !f )
		return false;

	appFseek( f, 0, USEEK_END );
	const INT Size = appFtell( f );
	appFseek( f, 0, USEEK_SET );

	TArray<char>& CharArray = Result.GetCharArray();
	CharArray.SetNum( Size + 1 );

	INT Rx = appFread( (void*)&CharArray(0), 1, Size, f );
	appFclose( f );
	CharArray(CharArray.Num() - 1) = '\0';

	if( Rx == 0 && Size != 0 )
		return false;

#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
	if( AndroidLooksLikeIni( Filename ) )
		UE1_ANDROID_LOGI( "Config loaded OK: %s bytes=%d", Filename ? Filename : "(null)", Size );
#endif

	return true;

	unguard;
}

CORE_API UBOOL appSaveStringToFile( const FString& Str, const char* Filename )
{
	guard(appSaveStringToFile);

#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
	if( AndroidLooksLikeIni( Filename ) )
		UE1_ANDROID_LOGI( "Config save path: %s", Filename ? Filename : "(null)" );

	AndroidMakeParentDirForFile( Filename );
#endif

	FILE* f = appFopen( Filename, "wb" );
	if( !f )
	{
#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
		UE1_ANDROID_LOGE( "Config save FAILED opening: %s errno=%d %s", Filename ? Filename : "(null)", errno, strerror(errno) );
#endif
		return false;
	}

	INT Wx = 0;
	const TArray<char>& CharArray = Str.GetCharArray();
	if( CharArray.Num() > 1 )
		Wx = appFwrite( &CharArray(0), 1, CharArray.Num() - 1, f );

	appFclose( f );

	UBOOL Ok = ( CharArray.Num() <= 1 || Wx == CharArray.Num() - 1 );

#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
	if( AndroidLooksLikeIni( Filename ) )
	{
		if( Ok )
			UE1_ANDROID_LOGI( "Config saved OK: %s bytes=%d", Filename ? Filename : "(null)", Wx );
		else
			UE1_ANDROID_LOGE( "Config save FAILED writing: %s wrote=%d expected=%d", Filename ? Filename : "(null)", Wx, CharArray.Num() - 1 );
	}
#endif

	return Ok;

	unguard;
}


/*-----------------------------------------------------------------------------
	String functions.
-----------------------------------------------------------------------------*/

//
// Copy a string with length checking.
//
char* appStrncpy( char* Dest, const char* Src, INT MaxLen )
{
	guard(appStrncpy);

#ifdef PLATFORM_ANDROID // UNREAL_ANDROID_NULLSAFE_STRNCPY_PATCH
	if( !Dest || MaxLen <= 0 )
		return Dest;
	if( !Src )
	{
		Dest[0] = 0;
		return Dest;
	}
#endif
	strncpy( Dest, Src, MaxLen );
	Dest[MaxLen-1]=0;
	return Dest;

	unguard;
}

//
// Concatenate a string with length checking
//
char* appStrncat( char* dest, const char* src, int maxlen )
{
	guard(appStrncat);

	char* newdest;
	int   len;

	len      = strlen(dest);
	maxlen  -= len;
	newdest  = dest+len;

	if( maxlen > 0 )
	{
		strncpy(newdest,src,maxlen);
		newdest[maxlen-1]=0;
	}
	return dest;
	unguard;
}

//
// Returns a certain number of spaces.
// Only one return value is valid at a time.
//
const char* appSpc( int num )
{
	guard(spc);

	static char spacing[256];
	static int  oldnum=-1;

	if (num!=oldnum)
	{
		memset( spacing,' ',num );
		spacing [num]=0;
		oldnum=num;
	}
	return spacing;
	unguard;
}

//
// Formatted printing.
//
CORE_API INT appSprintf( char* Dest, const char* Fmt, ... )
{
	INT result = 0;
	 GET_VARARGSR(Dest,Fmt, result);
	 return result;
}

//
// Format a variable arguments expression.
//
CORE_API INT appGetVarArgs( char* Dest, const char*Fmt, va_list va)
{
	INT Result = vsprintf( Dest, Fmt, va );
	return Result;
}

//
// Swap memory in one buffer with another
//
CORE_API void appMemswap( void* Ptr1, void* Ptr2, DWORD Size )
{
	FMemMark Mark(GMem);
	BYTE* Temp = New<BYTE>(GMem,Size);
	appMemcpy( Temp, Ptr1, Size );
	memcpy( Ptr1, Ptr2, Size );
	memcpy( Ptr2, Temp, Size );
	Mark.Pop();
}

//
// Standard string functions.
//
CORE_API INT appStrlen( const char* String )
{
	return strlen(String);
}
CORE_API char* appStrstr( const char* String, const char* Find )
{
	return const_cast<char*>( strstr(String,Find));
}
CORE_API char* appStrstrFs( const char* String, const char* Find )
{
#ifndef PLATFORM_CASE_SENSITIVE_FS
	return appStrstr( String, Find );
#else
	return const_cast<char*>( strcasestr(String,Find) );
#endif
}
CORE_API char* appStrchr( const char* String, int c )
{
	return const_cast<char*>(strchr(String,c));
}
CORE_API char* appStrcat( char* Dest, const char* Src )
{
	return strcat(Dest,Src);
}
CORE_API INT appStrcmp( const char* String1, const char* String2 )
{
	return strcmp(String1,String2);
}
CORE_API INT appStrncmp( const char* String1, const char* String2, INT Num )
{
	return strncmp(String1,String2,Num);
}
CORE_API INT appStricmp( const char* String1, const char* String2 )
{
	return stricmp(String1,String2);
}
CORE_API INT appMemcmp( const void* Buf1, const void* Buf2, INT Count )
{
	return memcmp(Buf1,Buf2,Count);
}
CORE_API char* appStrcpy( char* Dest, const char* Src )
{
	return strcpy(Dest,Src);
}
CORE_API char* appStrupr( char* String )
{
#ifdef PLATFORM_WIN32
	return strupr(String);
#else
	if( String )
	{
		for( char* P = String; *P; ++P )
			*P = toupper( *P );
	}
	return String;
#endif
}


//
// Non-inline memory copy/fill functions for larger tasks.
// -> appDeviceMemSet never does any cache warming (eg. for copying
// to video memory )
//


CORE_API void* appLargeMemset( void* Dest, int C, INT Count )
{
	// LARGE Count: larger than 64.
	return memset( Dest, C, Count );
}


CORE_API void* appLargeMemcpy( void* Dest, const void* Src, INT Count )
{
	return memcpy( Dest, Src, Count );
}

CORE_API void* appMemmove( void* Dest, const void* Src, INT Count )
{
	return memmove( Dest, Src, Count );
}

CORE_API void  appMemset( void* Dest, int C, INT Count )
{
	memset( Dest, C, Count );
}

CORE_API void* appMemcpy( void* Dest, const void* Src, INT Count )
{
	return memcpy( Dest, Src, Count );
}




/*-----------------------------------------------------------------------------
	CRC functions.
-----------------------------------------------------------------------------*/

//
// CRC table.
//
CORE_API DWORD GCRCTable[256] =
{
    0x00000000,  0x77073096, 0x0EE0E612C,  0x990951BA,
    0x076DC419,  0x706AF48F, 0x0E963A535,  0x9E6495A3,
    0x0EDB8832,  0x79DCB8A4, 0x0E0D5E91E,  0x97D2D988,
    0x09B64C2B,  0x7EB17CBD, 0x0E7B82D07,  0x90BF1D91,
    0x1DB71064,  0x6AB020F2, 0x0F3B97148,  0x84BE41DE,
    0x1ADAD47D,  0x6DDDE4EB, 0x0F4D4B551,  0x83D385C7,
    0x136C9856,  0x646BA8C0, 0x0FD62F97A,  0x8A65C9EC,
    0x14015C4F,  0x63066CD9, 0x0FA0F3D63,  0x8D080DF5,
    0x3B6E20C8,  0x4C69105E, 0x0D56041E4,  0x0A2677172,
    0x3C03E4D1,  0x4B04D447, 0x0D20D85FD,  0x0A50AB56B,
    0x35B5A8FA,  0x42B2986C, 0x0DBBBC9D6,  0x0ACBCF940,
    0x32D86CE3,  0x45DF5C75, 0x0DCD60DCF,  0x0ABD13D59,
    0x26D930AC,  0x51DE003A, 0x0C8D75180,  0x0BFD06116,
    0x21B4F4B5,  0x56B3C423, 0x0CFBA9599,  0x0B8BDA50F,
    0x2802B89E,  0x5F058808, 0x0C60CD9B2,  0x0B10BE924,
    0x2F6F7C87,  0x58684C11, 0x0C1611DAB,  0x0B6662D3D,
    0x76DC4190,  0x01DB7106, 0x98D220BC,   0x0EFD5102A,
    0x71B18589,  0x06B6B51F, 0x9FBFE4A5,   0x0E8B8D433,
    0x7807C9A2,  0x0F00F934, 0x9609A88E,   0x0E10E9818,
    0x7F6A0DBB,  0x086D3D2D, 0x91646C97,   0x0E6635C01,
    0x6B6B51F4,  0x1C6C6162, 0x856530D8,   0x0F262004E,
    0x6C0695ED,  0x1B01A57B, 0x8208F4C1,   0x0F50FC457,
    0x65B0D9C6,  0x12B7E950, 0x8BBEB8EA,   0x0FCB9887C,
    0x62DD1DDF,  0x15DA2D49, 0x8CD37CF3,   0x0FBD44C65,
    0x4DB26158,  0x3AB551CE, 0x0A3BC0074,  0x0D4BB30E2,
    0x4ADFA541,  0x3DD895D7, 0x0A4D1C46D,  0x0D3D6F4FB,
    0x4369E96A,  0x346ED9FC, 0x0AD678846,  0x0DA60B8D0,
    0x44042D73,  0x33031DE5, 0x0AA0A4C5F,  0x0DD0D7CC9,
    0x5005713C,  0x270241AA, 0x0BE0B1010,  0x0C90C2086,
    0x5768B525,  0x206F85B3, 0x0B966D409,  0x0CE61E49F,
    0x5EDEF90E,  0x29D9C998, 0x0B0D09822,  0x0C7D7A8B4,
    0x59B33D17,  0x2EB40D81, 0x0B7BD5C3B,  0x0C0BA6CAD,
    0x0EDB88320, 0x9ABFB3B6, 0x03B6E20C,   0x74B1D29A,
    0x0EAD54739, 0x9DD277AF, 0x04DB2615,   0x73DC1683,
    0x0E3630B12, 0x94643B84, 0x0D6D6A3E,   0x7A6A5AA8,
    0x0E40ECF0B, 0x9309FF9D, 0x0A00AE27,   0x7D079EB1,
    0x0F00F9344, 0x8708A3D2, 0x1E01F268,   0x6906C2FE,
    0x0F762575D, 0x806567CB, 0x196C3671,   0x6E6B06E7,
    0x0FED41B76, 0x89D32BE0, 0x10DA7A5A,   0x67DD4ACC,
    0x0F9B9DF6F, 0x8EBEEFF9, 0x17B7BE43,   0x60B08ED5,
    0x0D6D6A3E8, 0x0A1D1937E, 0x38D8C2C4,  0x4FDFF252,
    0x0D1BB67F1, 0x0A6BC5767, 0x3FB506DD,  0x48B2364B,
    0x0D80D2BDA, 0x0AF0A1B4C, 0x36034AF6,  0x41047A60,
    0x0DF60EFC3, 0x0A867DF55, 0x316E8EEF,  0x4669BE79,
    0x0CB61B38C, 0x0BC66831A, 0x256FD2A0,  0x5268E236,
    0x0CC0C7795, 0x0BB0B4703, 0x220216B9,  0x5505262F,
    0x0C5BA3BBE, 0x0B2BD0B28, 0x2BB45A92,  0x5CB36A04,
    0x0C2D7FFA7, 0x0B5D0CF31, 0x2CD99E8B,  0x5BDEAE1D,
    0x9B64C2B0,  0x0EC63F226, 0x756AA39C,  0x026D930A,
    0x9C0906A9,  0x0EB0E363F, 0x72076785,  0x05005713,
    0x95BF4A82,  0x0E2B87A14, 0x7BB12BAE,  0x0CB61B38,
    0x92D28E9B,  0x0E5D5BE0D, 0x7CDCEFB7,  0x0BDBDF21,
    0x86D3D2D4,  0x0F1D4E242, 0x68DDB3F8,  0x1FDA836E,
    0x81BE16CD,  0x0F6B9265B, 0x6FB077E1,  0x18B74777,
    0x88085AE6,  0x0FF0F6A70, 0x66063BCA,  0x11010B5C,
    0x8F659EFF,  0x0F862AE69, 0x616BFFD3,  0x166CCF45,
    0x0A00AE278, 0x0D70DD2EE, 0x4E048354,  0x3903B3C2,
    0x0A7672661, 0x0D06016F7, 0x4969474D,  0x3E6E77DB,
    0x0AED16A4A, 0x0D9D65ADC, 0x40DF0B66,  0x37D83BF0,
    0x0A9BCAE53, 0x0DEBB9EC5, 0x47B2CF7F,  0x30B5FFE9,
    0x0BDBDF21C, 0x0CABAC28A, 0x53B39330,  0x24B4A3A6,
    0x0BAD03605, 0x0CDD70693, 0x54DE5729,  0x23D967BF,
    0x0B3667A2E, 0x0C4614AB8, 0x5D681B02,  0x2A6F2B94,
    0x0B40BBE37, 0x0C30C8EA1, 0x5A05DF1B,  0x2D02EF8D
};

//
// CRC32 computer based on polynomial:
// x^32+x^26+x^23+x^22+x^16+x^12+x^11+x^10+x^8+x^7+x^5+x^4+x^2+x+1.
//
unsigned long appMemCrc( const unsigned char* Data, int Length )
{
	guard(appMemCrc);
	unsigned long CRC = 0xFFFFFFFF;
	for( int i=0; i<Length; i++ )
	{
		int Index = (CRC ^ *(Data++)) & 0x000000FF;
		CRC       = ((CRC >> 8) & 0x00FFFFFF) ^ GCRCTable[Index];
	}
	return ~CRC;
	unguard;
}

/*-----------------------------------------------------------------------------
	Memory functions.
-----------------------------------------------------------------------------*/

//
// See if memory is zero.
//
CORE_API UBOOL appMemIsZero( const void* V, int Count )
{
	guardSlow(appMemIsZero);
	BYTE* B = (BYTE*)V;
	while( Count-- > 0 )
		if( *B++ != 0 )
			return 0;
	return 1;
	unguardSlow;
}

/*-----------------------------------------------------------------------------
	Conversion functions.
-----------------------------------------------------------------------------*/

//
// Conversions.
//
CORE_API INT appAtoi( const char* Str )
{
	return atoi( Str );
}
CORE_API FLOAT appAtof( const char* Str )
{
	return atof( Str );
}
CORE_API INT appStrtoi( const char* Start, char** End, INT Base )
{
	return strtoul( Start, End, Base );
}
CORE_API void appQsort( void* Base, INT Num, INT Width, int(CDECL *Compare)(const void* A, const void* B ) )
{
	qsort( Base, Num, Width, Compare );
}
CORE_API INT appStrnicmp( const char* A, const char* B, INT Count )
{
	return _strnicmp( A, B, Count );
}

/*-----------------------------------------------------------------------------
	Substrings.
-----------------------------------------------------------------------------*/

//
// Find string in string, case insensitive, requires non-alphanumeric lead-in.
//
const char* appStrfind( const char* str, const char* find )
{
	guard(appStrfind);
	
	int alnum,length;
	char f,c;

	alnum  = 0;
	f      = appToUpper(*find);
	length = strlen(find)-1;
	find   ++;
	c      = *str++;
	while( c )
	{
		c = appToUpper(c);
		if( !alnum && c==f && !appStrnicmp(str,find,length) )
			return str-1;
		alnum = (c>='A' && c<='Z') || (c>='0' && c<='9');
		c = *str++;
	}
	return NULL;
	unguard;
}

/*-----------------------------------------------------------------------------
	Exceptions.
-----------------------------------------------------------------------------*/

//
// Throw a string exception with a message.
//
CORE_API void VARARGS appThrowf( const char* Fmt, ... )
{
	static char TempStr[4096];
	GET_VARARGS(TempStr,Fmt);
	throw( TempStr );
}

/*-----------------------------------------------------------------------------
	Parameter parsing.
-----------------------------------------------------------------------------*/

//
// Get a string from a text string.
//
CORE_API UBOOL Parse
(
	const char*	Stream, 
	const char*	Match,
	char*		Value,
	INT			MaxLen
)
{
	guard(ParseString);

	int i=strlen(Stream);
	const char* Found = appStrfind(Stream,Match);
	const char* Start;

	if( Found )
	{
		Start = Found+strlen(Match);
		if( *Start == '\x22' )
		{
			// Quoted string with spaces.
			strncpy (Value,Start+1,MaxLen);
			Value[MaxLen-1]=0;
			char *Temp = strchr( Value, '\x22' );
			if( Temp != NULL )
				*Temp=0;
		}
		else
		{
			// Non-quoted string without spaces.
			strncpy(Value,Start,MaxLen);
			Value[MaxLen-1]=0;
			char* Temp;
			Temp=strchr( Value, ' '  ); if( Temp ) *Temp=0;
			Temp=strchr( Value, '\r' ); if( Temp ) *Temp=0;
			Temp=strchr( Value, '\n' ); if( Temp ) *Temp=0;
			Temp=strchr( Value, '\t' ); if( Temp ) *Temp=0;
			Temp=strchr( Value, ','  ); if( Temp ) *Temp=0;
		}
		return 1;
	}
	else return 0;
	unguard;
}

//
// See if a command-line parameter exists in the stream.
//
UBOOL CORE_API ParseParam( const char* Stream, const char* Param )
{
	guard(GetParam);
	const char* Start = Stream;
	if( *Stream )
		while( (Start=appStrfind(Start+1,Param)) != NULL )
			if( Start>Stream && (Start[-1]=='-' || Start[-1]=='/') )
				return 1;
	return 0;
	unguard;
}

//
// Get an object from a text stream.
//
CORE_API UBOOL ParseObject( const char* Stream, const char* Match, UClass* Class, UObject*& DestRes, UObject* InParent )
{
	guard(ParseUObject);
	char TempStr[256];
	if( !Parse( Stream, Match, TempStr, NAME_SIZE ) )
	{
		return 0;
	}
	else if( stricmp(TempStr,"NONE")==0 )
	{
		DestRes = NULL;
		return 1;
	}
	else
	{
		// Look this object up.
		UObject* Res;
		Res = GObj.FindObject( Class, InParent, TempStr );
		if( !Res )
			return 0;
		DestRes = Res;
		return 1;
	}
	unguard;
}

//
// Get a name.
//
CORE_API UBOOL Parse
(
	const char*	Stream, 
	const char*	Match, 
	FName&		Name
)
{
	guard(ParseFName);
	char TempStr[NAME_SIZE];

	if( !Parse(Stream,Match,TempStr,NAME_SIZE) )
		return 0; // Match not found.

	Name = FName( TempStr );

	return 1;
	unguard;
}

//
// Get a DWORD.
//
CORE_API UBOOL Parse( const char* Stream, const char* Match, DWORD& Value )
{
	guard(ParseDWORD);

	const char *Temp=appStrfind(Stream,Match);
	if( Temp==NULL )
		return 0;
	Value=(DWORD)atol(Temp+strlen(Match));

	return 1;
	unguard;
}

//
// Get a QWORD.
//
CORE_API UBOOL Parse( const char* Stream, const char* Match, QWORD& Value )
{
	guard(ParseQWORD);

	const char *Temp=appStrfind(Stream,Match);
	if( Temp==NULL )
		return 0;

#ifdef PLATFORM_MSVC
	Value=(QWORD)_atoi64(Temp+strlen(Match));
#else
	Value=(QWORD)atoll(Temp+strlen(Match));
#endif

	return 1;
	unguard;
}

//
// Get a SQWORD.
//
CORE_API UBOOL Parse( const char* Stream, const char* Match, SQWORD& Value )
{
	guard(ParseSQWORD);

	const char *Temp=appStrfind(Stream,Match);
	if( Temp==NULL )
		return 0;

#ifdef PLATFORM_MSVC
	Value=_atoi64(Temp+strlen(Match));
#else
	Value=atoll(Temp+strlen(Match));
#endif

	return 1;
	unguard;
}

//
// Get a byte (0-255).
//
UBOOL CORE_API Parse( const char* Stream, const char* Match, BYTE& Value )
{
	guard(ParseBYTE);
	const char* Temp = appStrfind(Stream,Match);
	if( Temp==NULL )
		return 0;
	Temp += appStrlen( Match );
	Value = (BYTE)appAtoi( Temp );
	return Value!=0 || appIsDigit(Temp[0]);
	unguard;
}

//
// Get a signed byte (-128 to 127).
//
UBOOL CORE_API Parse( const char* Stream, const char* Match, CHAR& Value )
{
	guard(ParseCHAR);
	const char* Temp = appStrfind(Stream,Match);
	if( Temp==NULL )
		return 0;
	Temp += appStrlen( Match );
	Value = appAtoi( Temp );
	return Value!=0 || appIsDigit(Temp[0]);
	unguard;
}

//
// Get a word (0-65536).
//
UBOOL CORE_API Parse( const char* Stream, const char* Match, _WORD& Value )
{
	guard(ParseWORD);
	const char* Temp = appStrfind( Stream, Match );
	if( Temp==NULL )
		return 0;
	Temp += appStrlen( Match );
	Value = (_WORD)appAtoi( Temp );
	return Value!=0 || appIsDigit(Temp[0]);
	unguard;
}

//
// Get a signed word (-32768 to 32767).
//
UBOOL CORE_API Parse( const char* Stream, const char* Match, SWORD& Value )
{
	guard(ParseSWORD);
	const char* Temp = appStrfind( Stream, Match );
	if( Temp==NULL )
		return 0;
	Temp += appStrlen( Match );
	Value = (SWORD)appAtoi( Temp );
	return Value!=0 || appIsDigit(Temp[0]);
	unguard;
}

//
// Get a floating-point number.
//
UBOOL CORE_API Parse( const char* Stream, const char* Match, FLOAT& Value )
{
	guard(ParseFLOAT);
	const char* Temp = appStrfind( Stream, Match );
	if( Temp==NULL )
		return 0;
	Value = appAtof( Temp+appStrlen(Match) );
	return 1;
	unguard;
}

//
// Get a signed double word (4 bytes).
//
UBOOL CORE_API Parse( const char* Stream, const char* Match, INT& Value )
{
	guard(ParseINT);
	const char* Temp = appStrfind( Stream, Match );
	if( Temp==NULL )
		return 0;
	Value = appAtoi( Temp + appStrlen(Match) );
	return 1;
	unguard;
}

//
// Get a boolean value.
//
UBOOL CORE_API ParseUBOOL( const char* Stream, const char* Match, UBOOL& OnOff )
{
	guard(ParseUBOOL);
	char TempStr[16];
	if( Parse( Stream, Match, TempStr, 16 ) )
	{
		OnOff = !appStricmp(TempStr,"ON") || !appStricmp(TempStr,"TRUE") || !appStricmp(TempStr,"1");
		return 1;
	}
	else return 0;
	unguard;
}

//
// Get a globally unique identifier.
//
CORE_API UBOOL Parse( const char* Stream, const char* Match, class FGuid& Guid )
{
	guard(ParseGUID);

	char Temp[256];
	if( !Parse( Stream, Match, Temp, ARRAY_COUNT(Temp) ) )
		return 0;

	Guid.A = Guid.B = Guid.C = Guid.D = 0;
	if( strlen(Temp)==32 )
	{
		char* End;
		Guid.D = strtoul( Temp+24, &End, 16 ); Temp[24]=0;
		Guid.C = strtoul( Temp+16, &End, 16 ); Temp[16]=0;
		Guid.B = strtoul( Temp+8,  &End, 16 ); Temp[8 ]=0;
		Guid.A = strtoul( Temp+0,  &End, 16 ); Temp[0 ]=0;
	}
	return 1;

	unguard;
}

//
// Sees if Stream starts with the named command.  If it does,
// skips through the command and blanks past it.  Returns 1 of match,
// 0 if not.
//
CORE_API UBOOL ParseCommand
(
	const char**	Stream, 
	const char*		Match
)
{
	guard(ParseCommand);

	while( (**Stream==' ')||(**Stream==9) )
		(*Stream)++;

	if( appStrnicmp(*Stream,Match,strlen(Match))==0 )
	{
		*Stream += strlen(Match);
		if( !appIsAlnum(**Stream) )
		{
			while ((**Stream==' ')||(**Stream==9)) (*Stream)++;
			return 1; // Success.
		}
		else
		{
			*Stream -= strlen(Match);
			return 0; // Only found partial match.
		}
	}
	else return 0; // No match.
	unguard;
}

//
// Get next command.  Skips past comments and cr's.
//
CORE_API void ParseNext( const char** Stream )
{
	guard(ParseNext);

	// Skip over spaces, tabs, cr's, and linefeeds.
	SkipJunk:
	while( **Stream==' ' || **Stream==9 || **Stream==13 || **Stream==10 )
		++*Stream;

	if( **Stream==';' )
	{
		// Skip past comments.
		while( **Stream!=0 && **Stream!=10 && **Stream!=13 )
			++*Stream;
		goto SkipJunk;
	}

	// Upon exit, *Stream either points to valid Stream or a zero character.
	unguard;
}

//
// Grab the next space-delimited string from the input stream.
// If quoted, gets entire quoted string.
//
CORE_API UBOOL ParseToken( const char*& Str, char* Result, INT MaxLen, UBOOL UseEscape )
{
	guard(ParseToken);
	INT Len=0;

	// Skip spaces and tabs.
	while( *Str==' ' || *Str==9 )
		Str++;

	if( *Str == 34 )
	{
		// Get quoted string.
		Str++;
		while( *Str && *Str!=34 && (Len+1)<MaxLen )
		{
			char c = *Str++;
			if( c=='\\' && UseEscape )
			{
				// Get escaped character.
				c = *Str++;
				if( !c )
					break;
			}
			if( (Len+1)<MaxLen )
				Result[Len++] = c;
		}
		if( *Str==34 )
			Str++;
	}
	else
	{
		// Get unquoted string.
		while( *Str && *Str!=' ' && *Str!=9 )
			if( (Len+1)<MaxLen )
				Result[Len++] = *Str++;
	}
	Result[Len]=0;
	return Len!=0;
	unguard;
}

//
// Get a line of Stream (everything up to, but not including, CR/LF.
// Returns 0 if ok, nonzero if at end of stream and returned 0-length string.
//
CORE_API UBOOL ParseLine
(
	const char**	Stream,
	char*			Result,
	INT				MaxLen,
	UBOOL			Exact
)
{
	guard(ParseLine);
	int GotStream=0;
	int IsQuoted=0;
	int Ignore=0;

	*Result=0;
	while( **Stream!=0 && **Stream!=10 && **Stream!=13 && --MaxLen>0 )
	{
		// Start of comments.
		if( !IsQuoted && !Exact && (*Stream)[0]=='/' && (*Stream)[1]=='/' )
			Ignore = 1;
		
		// Command chaining.
		if( !IsQuoted && !Exact && **Stream=='|' )
			break;

		// Check quoting.
		IsQuoted = IsQuoted ^ (**Stream==34);
		GotStream=1;

		if( !Ignore )
			// Got stuff.
			*(Result++) = *((*Stream)++);
		else
			(*Stream)++;
	}
	if( Exact )
	{
		// Eat up exactly one CR/LF.
		if( **Stream == 13 )
			(*Stream)++;
		if( **Stream == 10 )
			(*Stream)++;
	}
	else
	{
		// Eat up all CR/LF's.
		while( **Stream==10 || **Stream==13 || **Stream=='|' )
			(*Stream)++;
	}
	*Result=0;
	return **Stream!=0 || GotStream;
	unguard;
}

/*----------------------------------------------------------------------------
	Localization.
----------------------------------------------------------------------------*/

static char GLanguage[32]="int";
CORE_API const char* Localize( const char* Section, const char* Key, const char* Package, const char* LangExt )
{
	guard(Localize);
	char Filename[256];
	LangExt = LangExt ? LangExt : GLanguage;
TryAgain:
	snprintf( Filename, sizeof(Filename), "%s%s.%s", appBaseDir(), Package, LangExt );   // [KHG] bounded: appBaseDir() is a long Android external-storage path; was unbounded appSprintf into [256]
	static char Results[8][256];
	static INT iResult=0;
	iResult = (iResult+1) % ARRAY_COUNT(Results);
	if( !GetConfigString( Section, Key, Results[iResult], ARRAY_COUNT(Results[0]), Filename ) )
	{
		if( appStricmp(LangExt,"int")!=0 )
		{
			LangExt = "int";
			goto TryAgain;
		}
		debugf( NAME_Localization, "No localization: %s.%s.%s (%s)", Package, Section, Key, LangExt );
		appSprintf( Results[iResult], "<?%s?%s.%s.%s?>", LangExt, Package, Section, Key );
	}
	return Results[iResult];
	unguard;
}
CORE_API const char* LocalizeError( const char* Key, const char* Package, const char* LangExt )
{
	return Localize( "Errors", Key, Package, LangExt );
}
CORE_API const char* LocalizeProgress( const char* Key, const char* Package, const char* LangExt )
{
	return Localize( "Progress", Key, Package, LangExt );
}
CORE_API const char* LocalizeQuery( const char* Key, const char* Package, const char* LangExt )
{
	return Localize( "Query", Key, Package, LangExt );
}
CORE_API const char* LocalizeGeneral( const char* Key, const char* Package, const char* LangExt )
{
	return Localize( "General", Key, Package, LangExt );
}
CORE_API const char* GetLanguage()
{
	guard(GetLanguage);
	return GLanguage;
	unguard;
}
CORE_API void SetLanguage( const char* LangExt )
{
	guard(SetLanguage);
	appStrcpy( GLanguage, LangExt );
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
