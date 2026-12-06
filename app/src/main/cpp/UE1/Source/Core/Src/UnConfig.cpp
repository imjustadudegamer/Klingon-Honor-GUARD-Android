/*=============================================================================
	UnConfig.cpp: Config cache implementation.
=============================================================================*/

#include "CorePrivate.h"

#if KHG_TARGET_LINUX
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <stdarg.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
static int GUE1AndroidConfigAutosaveGuard = 0;
#define UE1CONFIG_INFO(...) ((void)0)
#define KHG_CONFIG_LOG(prio, ...) do { fprintf(stderr, "UE1Config: "); fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } while (0)
#else
#define KHG_CONFIG_LOG(prio, ...) __android_log_print(prio, "UE1Config", __VA_ARGS__)
#endif

#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
#include <android/log.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

static int GUE1AndroidConfigAutosaveGuard = 0;

// Release: keep only actionable config errors/warnings.  Set KHG_CONFIG_DIAG
// to restore verbose save/load tracing in a local build.
#if defined(NDEBUG) && !defined(KHG_CONFIG_DIAG)
#define UE1CONFIG_INFO(...) ((void)0)
#else
#define UE1CONFIG_INFO(...) KHG_CONFIG_LOG( ANDROID_LOG_INFO, __VA_ARGS__ )
#endif

static const char* UE1AndroidConfigBaseName( const char* Filename )
{
	const char* Base = Filename ? Filename : "";
	for( const char* P = Base; *P; ++P )
	{
		if( *P == '/' || *P == '\\' || *P == ':' )
			Base = P + 1;
	}
	return Base;
}

static UBOOL UE1AndroidConfigHasIniExtension( const char* Filename )
{
	const char* Base = UE1AndroidConfigBaseName( Filename );
	const char* Dot = strrchr( Base, '.' );
	return Dot && appStricmp( Dot, ".ini" ) == 0;
}

static UBOOL UE1AndroidConfigIsAbsolutePath( const char* Filename )
{
	return Filename && ( Filename[0] == '/' || ( Filename[0] && Filename[1] == ':' ) );
}

static const char* UE1AndroidRemapConfigFilename( const char* Filename, char* Out, size_t OutSize, UBOOL ForWrite )
{
	if( !Filename || !Filename[0] || OutSize < 16 )
		return Filename;

	if( !UE1AndroidConfigHasIniExtension( Filename ) )
		return Filename;

	if( UE1AndroidConfigIsAbsolutePath( Filename ) )
		return Filename;

	snprintf( Out, OutSize, "%s%s", appAndroidUnrealSystemDir(), UE1AndroidConfigBaseName( Filename ) );
	Out[OutSize - 1] = 0;

	UE1CONFIG_INFO( "Config %s path: %s -> %s", ForWrite ? "save" : "load", Filename, Out );

	return Out;
}
#endif

/*-----------------------------------------------------------------------------
	Global variables.
-----------------------------------------------------------------------------*/

CORE_API FConfigCache GConfigCache;

/*-----------------------------------------------------------------------------
	FConfigFile.
-----------------------------------------------------------------------------*/

UBOOL FConfigFile::Read( const char* InFilename )
{
	guard(FConfigFile::Read);

	if( !InFilename )
		InFilename = Filename;

#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
	char AndroidConfigPath[4096];
	InFilename = UE1AndroidRemapConfigFilename( InFilename, AndroidConfigPath, sizeof(AndroidConfigPath), false );
#endif

	FString Text;
	UBOOL Loaded = appLoadFileToString( Text, InFilename ? InFilename : Filename );
	if( !Loaded && InFilename )
	{
		char Bak[4096];
		snprintf( Bak, sizeof(Bak), "%s.bak", InFilename );
		if( appLoadFileToString( Text, Bak ) )
		{
			Loaded = 1;
			KHG_CONFIG_LOG( ANDROID_LOG_WARN, "config recovered from backup: %s", Bak );
		}
	}
	if( Loaded )
	{
		char* Ptr = &Text.GetCharArray()(0);
		FSection* CurrentSection = NULL;
		UBOOL Done = 0;
		while( !Done )
		{
			while( *Ptr=='\r' || *Ptr=='\n' )
				Ptr++;
			char* Start = Ptr;
			while( *Ptr && *Ptr!='\r' && *Ptr!='\n' )
				Ptr++;
			if( *Ptr==0 )
				Done = 1;
			*Ptr++ = 0;
			if( *Start=='[' && Start[appStrlen(Start)-1]==']' )
			{
				Start++;
				Start[appStrlen(Start)-1] = 0;
				CurrentSection = FindSection( Start );
				if( !CurrentSection )
					CurrentSection = AddSection( Start );
			}
			else if( CurrentSection && *Start )
			{
				char* Value = appStrchr(Start,'=');
				if( Value )
				{
					*Value++ = 0;
					if( *Value=='\"' && Value[appStrlen(Value)-1]=='\"' )
					{
						Value++;
						Value[appStrlen(Value)-1]=0;
					}
					CurrentSection->AddKeyValue( Start, Value );
				}
			}
		}
		return true;
	}

	return false;

	unguard;
}


/*-----------------------------------------------------------------------------
	Atomic config replacement.

	Android can kill the process at any point; truncating the live Unreal.ini in
	place can leave it empty/partial (the "config lost after a crash" failure).
	Write a same-directory temp file, fsync it, snapshot the previous file to
	.bak, then rename over the live file.  Read() falls back to .bak if the live
	file is missing/unreadable.
-----------------------------------------------------------------------------*/
static UBOOL UE1AndroidFsyncDirFor( const char* Path )
{
	char Dir[4096];
	appStrncpy( Dir, Path ? Path : "", ARRAY_COUNT(Dir)-1 );
	char* Slash = strrchr( Dir, '/' );
	if( !Slash )
		return 0;
	*Slash = 0;
	INT Fd = open( Dir[0] ? Dir : ".", O_RDONLY );
	if( Fd < 0 )
		return 0;
	UBOOL Ok = ( fsync( Fd ) == 0 );
	close( Fd );
	return Ok;
}

static UBOOL UE1AndroidCopyFileRaw( const char* Src, const char* Dst )
{
	FILE* In = fopen( Src, "rb" );
	if( !In )
		return 0;
	FILE* Out = fopen( Dst, "wb" );
	if( !Out )
	{
		fclose( In );
		return 0;
	}
	char Buffer[8192];
	size_t Got;
	UBOOL Ok = 1;
	while( ( Got = fread( Buffer, 1, sizeof(Buffer), In ) ) > 0 )
	{
		if( fwrite( Buffer, 1, Got, Out ) != Got )
		{
			Ok = 0;
			break;
		}
	}
	if( fflush( Out ) != 0 )
		Ok = 0;
	if( fsync( fileno( Out ) ) != 0 )
		Ok = 0;
	fclose( Out );
	fclose( In );
	if( !Ok )
		unlink( Dst );
	return Ok;
}

static UBOOL UE1AndroidAtomicWrite( const char* Path, const char* Data, INT Len )
{
	if( !Path || !*Path || Len < 0 )
		return 0;

	char Tmp[4096];
	char Bak[4096];
	snprintf( Tmp, sizeof(Tmp), "%s.tmp", Path );
	snprintf( Bak, sizeof(Bak), "%s.bak", Path );

	FILE* F = fopen( Tmp, "wb" );
	if( !F )
	{
		KHG_CONFIG_LOG( ANDROID_LOG_ERROR, "atomic write: fopen %s failed errno=%d", Tmp, errno );
		return 0;
	}
	UBOOL Ok = ( Len == 0 || fwrite( Data, 1, Len, F ) == (size_t)Len );
	if( Ok && fflush( F ) != 0 )
		Ok = 0;
	if( Ok && fsync( fileno( F ) ) != 0 )
		Ok = 0;
	if( fclose( F ) != 0 )
		Ok = 0;
	if( !Ok )
	{
		unlink( Tmp );
		KHG_CONFIG_LOG( ANDROID_LOG_ERROR, "atomic write: failed writing %s errno=%d", Tmp, errno );
		return 0;
	}

	// Snapshot the previous good file before replacing it.  A failed backup must
	// not block the real write, but is logged.
	if( access( Path, F_OK ) == 0 )
	{
		if( !UE1AndroidCopyFileRaw( Path, Bak ) )
			KHG_CONFIG_LOG( ANDROID_LOG_WARN, "atomic write: backup failed for %s", Path );
	}

	if( rename( Tmp, Path ) != 0 )
	{
		KHG_CONFIG_LOG( ANDROID_LOG_ERROR, "atomic write: rename %s -> %s failed errno=%d", Tmp, Path, errno );
		unlink( Tmp );
		return 0;
	}
	UE1AndroidFsyncDirFor( Path );
	return 1;
}

UBOOL FConfigFile::Write( const char* InFilename )
{
	guard(FConfigFile::Write);

	if( !Dirty || NoSave )
		return true;

	if( !InFilename )
		InFilename = Filename;

#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
	char AndroidConfigPath[4096];
	InFilename = UE1AndroidRemapConfigFilename( InFilename, AndroidConfigPath, sizeof(AndroidConfigPath), true );
#endif

	FString Text;
	for( TIterator<FSection*> It(Sections); It; ++It )
	{
		const char* SectionName = It.GetCurrent()->Name;
		Text.Appendf( "[%s]\r\n", SectionName );
		for( TIterator<FKeyValue> It2(It.GetCurrent()->KeyValues); It2; ++It2 )
		{
			const char* Key = It2.GetCurrent().Key;
			const char* Val = It2.GetCurrent().Val;
#if KHG_TARGET_LINUX
			/* The on-disk file is shared with Android and must never carry a
			   host-absolute or XDG path. Runtime resolution uses KhgSaveDir/
			   KhgCacheDir; the portable values below are authoritative. */
			if( appStricmp( SectionName, "Core.System" ) == 0 )
			{
				if( appStricmp( Key, "SavePath" ) == 0 )  Val = "../Save";
				if( appStricmp( Key, "CachePath" ) == 0 ) Val = "../Cache";
			}
#endif
			Text.Appendf( "%s=%s\r\n", Key, Val );
		}
		Text.Appendf( "\r\n" );
	}

	const TArray<char>& Chars = Text.GetCharArray();
	const char* Bytes = Chars.Num() > 0 ? &Chars(0) : "";
	INT Len = Chars.Num() > 0 ? Chars.Num()-1 : 0;
	UBOOL Ok = UE1AndroidAtomicWrite( InFilename, Bytes, Len );
	if( Ok )
		Dirty = false;

#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
	if( !Ok )
		KHG_CONFIG_LOG( ANDROID_LOG_ERROR, "FConfigFile::Write FAILED: %s", InFilename ? InFilename : "(null)" );
	else
		UE1CONFIG_INFO( "FConfigFile::Write OK: %s", InFilename ? InFilename : "(null)" );
#endif

	return Ok;

	unguard;
}


UBOOL FConfigFile::GetString( const char* Section, const char* Key, char* Out, INT OutLen )
{
	guard(FConfigFile::GetString);

	if( !OutLen )
		return false;

	*Out = '\0';

	FKeyValue* KeyVal = FindKeyValue( Section, Key );
	if( KeyVal )
	{
		appStrncpy( Out, KeyVal->Val, OutLen - 1 );
		return true;
	}

	return false;

	unguard;
}

UBOOL FConfigFile::GetSection( const char* Section, char* Out, INT OutLen )
{
	guard(FConfigFile::GetSection);

	if( !OutLen )
		return false;

	*Out = '\0';

	FSection* Sec = FindSection( Section );
	if( !Sec )
		return false;

	char* End = Out;
	for( TIterator<FKeyValue> It(Sec->KeyValues); It; ++It )
	{
		const char* Key = It.GetCurrent().Key;
		if( ( End - Out ) + appStrlen( Key ) + 1 >= OutLen )
			break;
		End += appSprintf( End, "%s=%s", Key, It.GetCurrent().Val ) + 1;
	}

	*End++ = '\0';

	return true;

	unguard;
}

UBOOL FConfigFile::SetString( const char* Section, const char *Key, const char* Val )
{
	guard(FConfigFile::SetString);

	FKeyValue* KeyVal = FindKeyValue( Section, Key );
	if( KeyVal )
	{
		if( appStrcmp( KeyVal->Val, Val ) != 0 )
			Dirty = true;
		appStrncpy( KeyVal->Val, Val, MAX_INI_VAL );
		return true;
	}

	if( AddKeyValue( Section, Key, Val ) )
	{
		Dirty = true;
		return true;
	}

	return false;

	unguard;
}

/*-----------------------------------------------------------------------------
	FConfigCache.
-----------------------------------------------------------------------------*/

void FConfigCache::Init( const char* InDefaultIni )
{
	guard(FConfigCache::Init);

	appStrncpy( DefaultIni, InDefaultIni, MAX_INI_NAME );

	unguard;
}

void FConfigCache::Exit()
{
#if defined(PLATFORM_ANDROID) || defined(__ANDROID__)
// Android shutdown path: force-write all cached configs.
    if( !GUE1AndroidConfigAutosaveGuard )
    {
        GUE1AndroidConfigAutosaveGuard = 1;
        UE1CONFIG_INFO( "FConfigCache::Exit forcing SaveAllConfigs" );
        SaveAllConfigs();
        GUE1AndroidConfigAutosaveGuard = 0;
    }
#endif

	guard(FConfigCache::Exit);

	for( TIterator<FConfigFile*> It(Configs); It; ++It )
	{
		It.GetCurrent()->Write();
		delete It.GetCurrent();
	}

	Configs.Empty();

	unguard;
}

UBOOL FConfigCache::GetString( const char* Section, const char* Key, char* Out, INT OutLen, const char* Filename )
{
	guard(FConfigCache::GetString);

	*Out = '\0';

	FConfigFile* Cfg = FindConfig( Filename, false );
	if( Cfg )
		return Cfg->GetString( Section, Key, Out, OutLen );

	return false;

	unguard;
}

UBOOL FConfigCache::GetSection( const char* Section, char* Out, INT OutLen, const char* Filename )
{
	guard(FConfigCache::GetSection);

	*Out = '\0';

	FConfigFile* Cfg = FindConfig( Filename, false );
	if( Cfg )
		return Cfg->GetSection( Section, Out, OutLen );

	return false;

	unguard;
}

UBOOL FConfigCache::SetString( const char* Section, const char *Key, const char* Val, const char* Filename )
{
	guard(FConfigCache::SetString);

	FConfigFile* Cfg = FindConfig( Filename, true );
	UBOOL Result = false;

	if( Cfg )
		Result = Cfg->SetString( Section, Key, Val );

#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__)
	// Android can kill or background the process without the classic desktop shutdown path.
	// Save the touched ini immediately so Options/Preferences changes survive even abrupt exits.
	if( Result && Cfg && Cfg->Dirty && !GUE1AndroidConfigAutosaveGuard )
	{
		GUE1AndroidConfigAutosaveGuard = 1;
		UE1CONFIG_INFO( "Autosave touched config: %s", Cfg->Filename );
		Cfg->Write( Cfg->Filename );
		GUE1AndroidConfigAutosaveGuard = 0;
	}
#endif

	return Result;

	unguard;
}


FConfigFile* FConfigCache::FindConfig( const char* InFilename, UBOOL CreateIfNotFound )
{
	guard(FConfigCache::FindConfig);

	// If filename not specified, use default.
	char Filename[MAX_INI_NAME + 1];
	appStrncpy( Filename, InFilename ? InFilename : DefaultIni, MAX_INI_NAME );

	// Add .ini extension.
	INT Len = appStrlen(Filename);
	if( Len < 5 || ( Filename[Len - 4] != '.' && Filename[Len - 5] != '.' ) )
		appStrcat( Filename, ".ini" );

	// Get file.
	FConfigFile* Cfg = NULL;
	for( INT i = 0; i < Configs.Num(); ++i )
	{
		if( !appStricmp( Configs(i)->Filename, Filename ) )
		{
			Cfg = Configs(i);
			break;
		}
	}

	// Create if we don't have it cached yet.
	if( !Cfg && ( CreateIfNotFound || appFSize( Filename ) >= 0 ) )
	{
		INT i = Configs.AddItem( new FConfigFile( Filename ) );
		Cfg = Configs(i);
		Cfg->Read( Filename );
	}

	return Cfg;

	unguard;
}

UBOOL FConfigCache::SaveAllConfigs()
{
#if defined(PLATFORM_ANDROID) || defined(__ANDROID__)
// Trace every global config save attempt on Android.
    UE1CONFIG_INFO( "FConfigCache::SaveAllConfigs called" );
#endif

	guard(FConfigCache::SaveAllConfigs);
	UBOOL Ret = true;
	for( TIterator<FConfigFile*> It(Configs); It; ++It )
	{
		if ( !It.GetCurrent()->Write() )
			Ret = false;
	}
	return Ret;
	unguard;
}

/*-----------------------------------------------------------------------------
   The End.
 -----------------------------------------------------------------------------*/
