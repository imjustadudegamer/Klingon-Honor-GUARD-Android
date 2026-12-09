/*=============================================================================
	UnGame.cpp: Unreal game engine.
	Copyright 1997 Epic MegaGames, Inc. This software is a trade secret.

	Revision history:
		* Created by Tim Sweeney
=============================================================================*/

#include "EnginePrivate.h"
#include "UnRender.h"
#include "UnNet.h"
#include "UnJobs.h"
#include <condition_variable>
#include <mutex>
#include <thread>
#include <atomic>

#if defined(__linux__) || defined(__ANDROID__)
#include <pthread.h>
#endif

/*-----------------------------------------------------------------------------
	Object class implementation.
-----------------------------------------------------------------------------*/

IMPLEMENT_CLASS(UGameEngine);

// Installed by IpDrv at first socket use (see IpDrv/Src/UdpLink.cpp).
void (*GNetTickHook)() = NULL;
void (*GNetActorDestroyedHook)( AActor* ) = NULL;

/*-----------------------------------------------------------------------------
	Temporary.
-----------------------------------------------------------------------------*/

void UGameEngine::PaintProgress()
{
	guard(PaintProgress);

	FVector LoadFog(0,.1,.25);
	FVector LoadScale(.2,.2,.2);
	UViewport* Viewport=Client->Viewports(0);
	Exchange(Viewport->Actor->FlashFog,LoadFog);
	Exchange(Viewport->Actor->FlashScale,LoadScale);
	KhgRenderFrame( this, Viewport );
	KhgRenderTailWait();
	Exchange(Viewport->Actor->FlashFog,LoadFog);
	Exchange(Viewport->Actor->FlashScale,LoadScale);

	unguard;
}

INT UGameEngine::ChallengeResponse( INT Challenge )
{
	guard(UGameEngine::ChallengeResponse);
	return (Challenge*237) ^ (0x93fe92Ce) ^ (Challenge>>16) ^ (Challenge<<16);
	unguard;
}

/*-----------------------------------------------------------------------------
	Game init and exit.
-----------------------------------------------------------------------------*/

//
// Construct the game engine.
//
UGameEngine::UGameEngine()
: LastURL("")
{}

//
// Class creator.
//
void UGameEngine::InternalClassInitializer( UClass* Class )
{
	guard(UGameEngine::InternalClassInitializer);
	if( appStricmp(Class->GetName(),"GameEngine")==0 )
	{
		(new(Class,"ServerActors",  RF_Public)UStringProperty( CPP_PROPERTY(ServerActors  ), "Settings", CPF_Config, 96 ))->ArrayDim=16;
		(new(Class,"ServerPackages",RF_Public)UStringProperty( CPP_PROPERTY(ServerPackages), "Settings", CPF_Config, 96 ))->ArrayDim=16;
	}
	unguard;
}

//
// Initialize the game engine.
//
void UGameEngine::Init()
{
	guard(UGameEngine::Init);
	check(sizeof(*this)==GetClass()->GetPropertiesSize());

	// Call base.
	UEngine::Init();

	// Init variables.
	GLevel = NULL;

	// Delete temporary files in cache.
	appCleanFileCache();

	// If not a dedicated server.
	if( GIsClient )
	{	
		// Init client.
		UClass* ClientClass = GObj.LoadClass( UClient::StaticClass, NULL, "ini:Engine.Engine.ViewportManager", NULL, LOAD_NoFail | LOAD_KeepImports, NULL );
		Client = ConstructClassObject<UClient>( ClientClass );
		Client->Init( this );

		// Init rendering.
		// UNREAL_ANDROID_RENDER_MODULE_GUARD_V150: the [Engine.Engine] Render key is the software render
		// MODULE (a URenderBase subclass — must be Render.Render), NOT the render DEVICE. A legacy/stale
		// on-device Unreal.ini that set Render=VulkanDrv.VulkanRenderDevice makes this LoadClass throw
		// "LoadClassMismatch: VulkanRenderDevice is not a child of RenderBase"; with LOAD_NoFail that is
		// fatal and bricks startup (reported on fresh/updated Mali installs whose config escaped the Java
		// launch-repair). Load non-fatally, validate, and fall back to the stock software render module so
		// a wrong config can NEVER crash the engine regardless of which config root the launcher patched.
		UClass* RenderClass = GObj.LoadClass( URenderBase::StaticClass, NULL, "ini:Engine.Engine.Render", NULL, LOAD_KeepImports | LOAD_NoWarn, NULL );
		if( !RenderClass || !RenderClass->IsChildOf(URenderBase::StaticClass) )
		{
			debugf( NAME_Init, "Engine.Engine.Render is missing or not a RenderBase subclass; forcing Render.Render" );
			RenderClass = GObj.LoadClass( URenderBase::StaticClass, NULL, "Render.Render", NULL, LOAD_NoFail | LOAD_KeepImports, NULL );
		}
		Render = ConstructClassObject<URenderBase>( RenderClass );
		Render->Init( this );
	}

	// Load the entry level.
	char Error256[256];
	if( Client )
	{
		if( !LoadMap( FURL("Entry"), NULL, Error256 ) )
			appErrorf( LocalizeError("LoadEntry"), Error256 );
		Exchange( GLevel, GEntry );
	}

	// Create default URL.
	FURL DefaultURL;
	DefaultURL.GetConfigOptions( "DefaultPlayer" );

	// Enter initial world.
	char AutoURL[4096]="";
	const char* Tmp = appCmdLine();
	if
	(	!ParseToken( Tmp, AutoURL, ARRAY_COUNT(AutoURL), 0 )
	||	AutoURL[0]=='-' )
		appStrcpy( AutoURL, *FURL::DefaultLocalMap );
	FURL URL( &DefaultURL, AutoURL, TRAVEL_Partial );
	if( !URL.Valid )
		appErrorf( LocalizeError("InvalidUrl"), AutoURL );
	UBOOL Success = Browse( FURL(&LastURL,AutoURL,TRAVEL_Partial), Error256 );

	// If waiting for a network connection, go into the starting level.
	if( !Success && !Error256[0] && appStricmp( AutoURL, *FURL::DefaultLocalMap )!=0 )
		Success = Browse( FURL(&LastURL,*FURL::DefaultLocalMap,TRAVEL_Partial), Error256 );

	// Handle failure.
	if( !Success )
		appErrorf( LocalizeError("FailedBrowse"), AutoURL, Error256 );

	// Open initial Viewport.
	if( Client )
	{
		UViewport* Viewport = Client->NewViewport( GLevel, NAME_None );
		char Error256[256];
		if( !GLevel->SpawnPlayActor( Viewport, ROLE_SimulatedProxy, URL, "", Error256 ) )
			appErrorf( Error256 );
		Viewport->Input->Init( Viewport, GSystem );
		Viewport->OpenWindow( NULL, 0, Client->ViewportX, Client->ViewportY, INDEX_NONE, INDEX_NONE );
		if( Audio )
			Audio->SetViewport( Viewport );
		if( GPendingLevel )
		{
			// Reprint connecting message.
			char Msg1[256], Msg2[256];
			appSprintf( Msg1, "Connecting (F10 Cancels):" );
			appSprintf( Msg2, "unreal://%s/%s", *URL.Host, *URL.Map );
			SetProgress( Msg1, Msg2, 60.0 );
		}
	}
	debugf( NAME_Init, "Game engine initialized" );
	unguard;
}

//
// Game exit.
//
void UGameEngine::Destroy()
{
	guard(UGameEngine::Destroy);

	// The producer is synchronous with the render thread; join it before the
	// engine/level/renderer objects it uses are torn down.
	KhgRenderThreadShutdown();

	// Game exit.
	if( GPendingLevel )
		CancelPending();
	GLevel = NULL;
	debugf( NAME_Exit, "Game engine shut down" );

	UEngine::Destroy();
	unguard;
}

//
// Progress text.
//
void UGameEngine::SetProgress( const char* Str1, const char* Str2, FLOAT Seconds )
{
	guard(UGameEngine::SetProgress);
	if( Client && Client->Viewports.Num() )
	{
		APlayerPawn* Actor = Client->Viewports(0)->Actor;
		if( Seconds==-1.0 )
		{
			// Upgrade message.
			Actor->eventShowUpgradeMenu();
		}
		appStrncpy( Actor->ProgressMessage, Str1, ARRAY_COUNT(Actor->ProgressMessage) );
		appStrncpy( Actor->ProgressMessageTwo, Str2, ARRAY_COUNT(Actor->ProgressMessageTwo) );
		Actor->ProgressTimeOut = Actor->Level->TimeSeconds + Seconds;
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Command line executor.
-----------------------------------------------------------------------------*/

//
// This always going to be the last exec handler in the chain. It
// handles passing the command to all other global handlers.
//
UBOOL UGameEngine::Exec( const char* Cmd, FOutputDevice* Out )
{
	guard(UGameEngine::Exec);
	const char *Str = Cmd;
	if( ParseCommand( &Str, "OPEN" ) )
	{
		char Error256[256];
		if( !Browse( FURL(&LastURL,Str,TRAVEL_Partial), Error256 ) && Error256[0] )
			Out->Logf( "Open failed: %s", Error256 );
		return 1;
	}
	else if( ParseCommand( &Str, "START" ) )
	{
		char Error256[256];
		if( !Browse( FURL(&LastURL,Str,TRAVEL_Absolute), Error256 ) && Error256[0] )
			Out->Logf( "Start failed: %s", Error256 );
		return 1;
	}
	else if( ParseCommand(&Str,"SAVEGAME") )
	{
		if( !GIsEditor && appIsDigit(Str[0]) && Str[1]==0 )
			SaveGame( appAtoi(Str) );
		return 1;
	}
	else if( ParseCommand( &Cmd, "CANCEL" ) )
	{
		if( GPendingLevel )
			SetProgress( "Cancelled Connect Attempt", "", 2.0 );
		else
			SetProgress( "", "", 0.0 );
		CancelPending();
		return 1;
	}
	else if( GLevel && GLevel->Exec( Cmd, Out ) )
	{
		return 1;
	}
	else if( UEngine::Exec( Cmd, Out ) )
	{
		return 1;
	}
	else return 0;
	unguard;
}

/*-----------------------------------------------------------------------------
	Serialization.
-----------------------------------------------------------------------------*/

//
// Serializer.
//
void UGameEngine::Serialize( FArchive& Ar )
{
	guard(UGameEngine::Serialize);
	UEngine::Serialize(Ar);

	Ar << GLevel << GEntry << GPendingLevel;

	unguardobj;
}

/*-----------------------------------------------------------------------------
	Game entering.
-----------------------------------------------------------------------------*/

//
// Cancel pending level.
//
void UGameEngine::CancelPending()
{
	guard(UGameEngine::CancelPending);
	if( GPendingLevel )
	{
		delete GPendingLevel;
		GPendingLevel = NULL;
		if( Client && Client->Viewports.Num() )
			SetProgress( "", "", 0.0 );
	}
	unguard;
}

//
// Match Viewports to actors.
//
static void MatchViewportsToActors( UClient* Client, ULevel* Level, const FURL& URL )
{
	guard(MatchViewportsToActors);
	for( INT i=0; i<Client->Viewports.Num(); i++ )
	{
		char Error256[256]="";
		UViewport* Viewport = Client->Viewports(i);
		debugf( NAME_Log, "Spawning new actor for Viewport %s", Viewport->GetName() );
		if( !Level->SpawnPlayActor( Viewport, ROLE_SimulatedProxy, URL, Viewport->TravelItems, Error256 ) )
			appErrorf( Error256 );
		Viewport->TravelItems = "";
	}
	unguard;
}

//
// [KHG] M08 shuttle door. Mover22 uses the Mover default
// ME_ReturnWhenEncroach. Mover.EncroachingOn() calls MakeGroupReturn() when any
// pawn is inside the rotating brush, so the door returns/closes; Trigger25 is
// bTriggerOnceOnly and spent, so there is no way to reopen it. The ending/pod
// lifts already use ME_IgnoreWhenEncroach. Make the shuttle door ignore
// encroachment too, so it finishes opening and stays open.
//
static void KhgShuttleDoorEncroachFix( ULevel* Level )
{
	static ULevel* LastLevel = NULL;
	if( !Level || Level == LastLevel )
		return;
	LastLevel = Level;
	for( INT i=0; i<Level->Num(); i++ )
	{
		AMover* M = Cast<AMover>( Level->Actors(i) );
		if( M && M->Tag == FName("shuttledoor") )
		{
			M->MoverEncroachType = ME_IgnoreWhenEncroach;
		}
	}
}

//
// [KHG] SentryGunBase is a Pawn with bBlockActors=false and a tiny
// SentryGunTop (radius 9/height 12), which makes the large visible mount
// non-solid and the damageable top hard to hit. Make the mount a solid,
// damage-forwarding target and enlarge the top a little. This is a targeted
// hitbox fix; it does not change turret health.
//
static void KhgSentryHitboxFix( ULevel* Level )
{
	static ULevel* LastLevel = NULL;
	if( !Level || Level == LastLevel )
		return;
	LastLevel = Level;
	for( INT i=0; i<Level->Num(); i++ )
	{
		APawn* P = Cast<APawn>( Level->Actors(i) );
		if( !P || P->bDeleteMe )
			continue;
		const char* CN = P->GetClass()->GetName();
		// Do NOT enlarge/solidify the base: its collision surrounds the top and
		// blocks the turret's own projectiles (the "bullets can't fire" bug).
		// Enlarge only the damageable top; the base stays the original mount.
		if( appStricmp(CN,"SentryGunBase")==0 )
		{
			UObjectProperty* TopProp = FindField<UObjectProperty>( P->GetClass(), "Top" );
			if( TopProp )
			{
				APawn* Top = Cast<APawn>( *(AActor**)((BYTE*)P + TopProp->Offset) );
				if( Top )
				{
					Top->SetCollision( 1, 1, 1 );
					Top->bProjTarget = 1;
					Top->CollisionRadius = 18.f;
					Top->CollisionHeight = 24.f;
				}
			}
		}
		else if( appStricmp(CN,"SentryGunTop")==0 )
		{
			P->SetCollision( 1, 1, 1 );
			P->bProjTarget = 1;
			P->CollisionRadius = 18.f;
			P->CollisionHeight = 24.f;
		}
	}
}

//
// Browse to a specified URL, relative to the current one.
//
UBOOL UGameEngine::Browse( FURL URL, char* Error256 )
{
	guard(UGameEngine::Browse);
	check(Error256);
	Error256[0]=0;
	const char* Option;

	// Crack the URL.
	FString UrlStr;
	const char* StringURL=NULL;
	guard(Message);
	URL.String(UrlStr);
	StringURL = *UrlStr;
	debugf( "Browse: %s", StringURL );
	unguard;
	if( !URL.Valid )
	{
		// Unknown URL.
		guard(UnknownURL);
		appSprintf( Error256, LocalizeError("InvalidUrl"), StringURL );
		unguard;
		return 0;
	}
	else if( URL.HasOption("failed") )
	{
		// Handle failure URL.
		guard(FailedURL);
		debugf( NAME_Log, LocalizeError("AbortToEntry") );
		GLevel = GEntry;
		GLevel->GetLevelInfo()->LevelAction = LEVACT_None;
		check(Client && Client->Viewports.Num());
		MatchViewportsToActors( Client, GLevel, URL );
		if( Audio && Client->Viewports.Num() )
			Audio->SetViewport( Client->Viewports(0) );
		GObj.CollectGarbage( GSystem, RF_Intrinsic );
		unguard;
		return 1;
	}
	else if( URL.HasOption("pop") )
	{
		// Pop the hub.
		guard(PopURL);
		if( GLevel && GLevel->GetLevelInfo()->HubStackLevel>0 )
		{
			char Filename[256], SavedPortal[256], Bare[64];
			// [KHG] Android: FURL rejects the multi-slash save path as Valid=0 (treats '/' as portal/trailing delimiters), so build the URL from the slash-FREE basename then set Map to the full path directly (FURL never re-parses Map).
			appSprintf( Filename, "%s" PATH_SEPARATOR "Game%i.usa", PATH(GSys->SavePath), GLevel->GetLevelInfo()->HubStackLevel-1 );
			appSprintf( Bare, "Game%i.usa", GLevel->GetLevelInfo()->HubStackLevel-1 );
			appStrcpy( SavedPortal, *URL.Portal );
			URL = FURL( &URL, Bare, TRAVEL_Partial );
			URL.Map = Filename;
			URL.Portal = SavedPortal;
		}
		else return 0;
		unguard;
	}
	else if( URL.HasOption("restart") )
	{
		// Handle restarting.
		guard(RestartURL);
		URL = LastURL;
		unguard;
	}
	else if( (Option=URL.GetOption("load=",NULL))!=NULL )
	{
		return LoadGame( appAtoi(Option) );
	}

	// Handle normal URL's.
	if( URL.IsLocalInternal() )
	{
		// Local map file.
		guard(LocalMapURL);
		return LoadMap( URL, NULL, Error256 )!=NULL;
		unguard;
	}
	else if( URL.IsInternal() && GIsClient && (!GLevel || !GLevel->NetDriver || GLevel->NetDriver->ServerConnection) )
	{
		// Network URL.
		guard(NetworkURL);
		if( GPendingLevel )
			CancelPending();
		char Msg1[256], Msg2[256];
		appSprintf( Msg1, "Connecting (F10 Cancels):" );
		appSprintf( Msg2, "unreal://%s/%s", *URL.Host, *URL.Map );
		SetProgress( Msg1, Msg2, 60.0 );
		GPendingLevel = new UPendingLevel( this, URL );
		if( !GPendingLevel->NetDriver )
		{
			SetProgress( "Networking Failed", GPendingLevel->Error256, 6.0 );
			delete GPendingLevel;
			GPendingLevel = NULL;
		}
		return 0;
		unguard;
	}
	else if( URL.IsInternal() )
	{
		// Invalid.
		guard(InvalidURL);
		appSprintf( Error256, LocalizeError("ServerOpen") );
		unguard;
		return 0;
	}
	else
	{
		// External URL.
		guard(ExternalURL);
		appLaunchURL( StringURL, "", Error256 );
		unguard;
		return 0;
	}
	unguard;
}

//
// Load a map.
//
// [KHG] Savegames restore script state/orders but skip BeginPlay/state BeginState,
// so AI can load with a stale Enemy/OldEnemy/Target, bStasis=true and a positive
// SightCounter. Heal every loaded level: clear dead references, wake stasis and
// let the normal SeePlayer/CheckEnemyVisible pass run. (Same idea as the EF2 port.)
static void KhgAiHealOnLoad( ULevel* Level )
{
	if( !Level || !Level->GetLevelInfo() )
		return;
	ALevelInfo* Info = Level->GetLevelInfo();
	// [KHG] The serialized PawnList can be incomplete after a save load: map
	// pawns whose AddPawn ran at level init are missing, so ShowSelf/aim-assist
	// (both walk PawnList) never see them. Rebuild from the actor table every load.
	Info->PawnList = NULL;
	INT PawnCount = 0;
	for( INT i=0; i<Level->Num(); i++ )
	{
		APawn* P = Cast<APawn>( Level->Actors(i) );
		if( P && !P->bDeleteMe )
		{
			P->nextPawn = Info->PawnList;
			Info->PawnList = P;
			PawnCount++;
		}
	}
	INT Healed = 0;
	for( APawn* P=Info->PawnList; P; P=P->nextPawn )
	{
		if( !P || P->bDeleteMe )
			continue;
		if( P->Enemy && (!P->Enemy->IsValid() || P->Enemy->bDeleteMe || P->Enemy->Health <= 0) )
			P->Enemy = NULL;
		if( P->Target && (!P->Target->IsValid() || P->Target->bDeleteMe) )
			P->Target = NULL;
		if( P->Base && (!P->Base->IsValid() || P->Base->bDeleteMe) )
			P->SetBase( NULL );
		for( INT i=0; i<4; i++ )
			if( P->Touching[i] && (!P->Touching[i]->IsValid() || P->Touching[i]->bDeleteMe) )
				P->Touching[i] = NULL;
		if( !P->bIsPlayer )
		{
			UObjectProperty* OldProp = FindField<UObjectProperty>( P->GetClass(), "OldEnemy" );
			if( OldProp )
			{
				AActor** OldPtr = (AActor**)((BYTE*)P + OldProp->Offset);
				if( *OldPtr && (!(*OldPtr)->IsValid() || (*OldPtr)->bDeleteMe) )
					*OldPtr = NULL;
			}
			P->bStasis = 0;
			P->SightCounter = -1.f;
			Healed++;
		}
	}

}

ULevel* UGameEngine::LoadMap( const FURL& URL, UPendingLevel* Pending, char* Error256 )
{
	guard(UGameEngine::LoadMap);
	check(!GIsEditor);
	Error256[0]=0;
	FString Str;
	URL.String(Str);
	debugf( NAME_Log, "LoadMap: %s", *Str );

	// A deferred render tail can still reference the old viewport actor; finish it
	// before loading/destroying the level.
	KhgRenderTailWait();

	// Remember current level's stack level.
	INT SavedHubStackLevel = GLevel ? GLevel->GetLevelInfo()->HubStackLevel : 0;

	// Display loading screen.
	guard(LoadingScreen);
	if( Client && Client->Viewports.Num() && GLevel )
	{
		GLevel->GetLevelInfo()->LevelAction = LEVACT_Loading;
		PaintProgress();
		if( Audio )
			Audio->SetViewport( Client->Viewports(0) );
		GLevel->GetLevelInfo()->LevelAction = LEVACT_None;
	}
	unguard;

	// Verify that we can load all packages we need.
	FGuid* Guid = NULL;
	UObject* MapParent = NULL;
	guard(VerifyPackages);
	try
	{
		if( Pending )
		{
			UNetConnection* Connection = Pending->NetDriver->ServerConnection;
			for( INT i=0; i<Connection->Driver->Map.Num(); i++ )
				GObj.GetPackageLinker( Connection->Driver->Map(i).Parent, NULL, LOAD_Verify | LOAD_Throw | LOAD_KeepImports | LOAD_NoWarn, NULL, &Connection->Driver->Map(i).Guid );
			if( Connection->Driver->Map.Num() )
			{
				MapParent = Connection->Driver->Map(0).Parent;
				Guid = &Connection->Driver->Map(0).Guid;
			}
		}
		LoadObject<ULevel>( MapParent, "MyLevel", PATH(*URL.Map), LOAD_Verify | LOAD_Throw | LOAD_KeepImports | LOAD_NoWarn, NULL );
	}
	catch( char* Error )
	{
		// Safely failed loading.
		appStrcpy( Error256, Error );
		SetProgress( "Failed To Load Map", Error, 6.0 );
		return NULL;
	}
	unguard;

	// Dissociate Viewport actors.
	guard(DissociateViewports);
	if( Client )
	{
		for( INT i=0; i<Client->Viewports.Num(); i++ )
		{
			APlayerPawn* Actor          = Client->Viewports(i)->Actor;
			ULevel*      Level          = Actor->XLevel;
			Actor->Player               = NULL;
			Client->Viewports(i)->Actor = NULL;
			Level->DestroyActor( Actor );
		}
	}
	unguard;

	// Clean up game state.
	guard(ExitLevel);
	if( GLevel )
	{
		// Shut down.
		GObj.ResetLoaders( GLevel->GetParent() );
		if( GLevel->BrushTracker )
		{
			GLevel->BrushTracker->Exit();
			delete GLevel->BrushTracker;
			GLevel->BrushTracker = NULL;
		}
		if( GLevel->NetDriver )
		{
			delete GLevel->NetDriver;
			GLevel->NetDriver = NULL;
		}
		if( URL.HasOption("push") )
		{
			// Save the current level sans players actors.
			GLevel->CleanupDestroyed( 1 );
			char Filename[256];
			appSprintf( Filename, "%s" PATH_SEPARATOR "Game%i.usa", PATH(GSys->SavePath), SavedHubStackLevel );
			GObj.SavePackage( GLevel->GetParent(), GLevel, 0, Filename );
		}
		GLevel = NULL;
	}
	unguard;

	// Load all packages we need.
	guard(LoadLevel);
	if( MapParent && Guid )
		GObj.GetPackageLinker( MapParent, NULL, LOAD_Verify | LOAD_Throw | LOAD_KeepImports | LOAD_NoWarn, NULL, Guid );
	GLevel = LoadObject<ULevel>( MapParent, "MyLevel", PATH(*URL.Map), LOAD_KeepImports | LOAD_NoFail, NULL );
	check(!GLevel->NetDriver);
	unguard;

	// Setup network package info.
	if( Pending )
	{
		if( Pending->LonePlayer )
		{
			Pending = NULL;
		}
		else
		{
			Pending->NetDriver->ServerConnection->Driver->Map.Compute();
		}
	}

	// Verify classes.
	guard(VerifyClasses);
	VERIFY_CLASS_OFFSET( A, Actor,       Owner         );
	VERIFY_CLASS_OFFSET( A, Actor,       TimerCounter  );
	VERIFY_CLASS_OFFSET( A, PlayerPawn,  Player        );
	VERIFY_CLASS_OFFSET( A, PlayerPawn,  MaxStepHeight );
	unguard;

	// Get LevelInfo.
	check(GLevel);
	ALevelInfo* Info = GLevel->GetLevelInfo();
	appStrcpy( Info->ComputerName, GComputerName );

	// Handle pushing.
	guard(ProcessHubStack);
	Info->HubStackLevel
	=	URL.HasOption("load") ? Info->HubStackLevel
	:	URL.HasOption("push") ? SavedHubStackLevel+1
	:	URL.HasOption("pop" ) ? Max(SavedHubStackLevel-1,0)
	:	URL.HasOption("peer") ? SavedHubStackLevel
	:	                        0;
	unguard;

	// Handle pending level.
	guard(ActivatePending);
	if( Pending )
	{
		check(Pending==GPendingLevel);

		// Hook network driver up to level.
		GLevel->NetDriver         = Pending->NetDriver;
		GLevel->NetDriver->Notify = GLevel;

		// Setup level.
		GLevel->GetLevelInfo()->NetMode    = NM_Client;
		GLevel->GetLevelInfo()->bInternet  = GLevel->NetDriver->IsInternet();
	}
	else check(!GLevel->NetDriver);
	unguard;

	// Set level info.
	guard(InitLevel);
	if( !URL.GetOption("load",NULL) )
		GLevel->URL = URL;
	appStrncpy( Info->EngineVersion, "1.0", ARRAY_COUNT(Info->EngineVersion) );
	GLevel->Engine = this;
	unguard;

	// Purge unused objects and flush caches.
	guard(Cleanup);
	Flush();
	GObj.CollectGarbage( GSystem, RF_Intrinsic );
	unguard;

	// Init collision.
	GLevel->SetActorCollision( 1 );

	// Setup zone distance table for sound damping.
	guard(SetupZoneTable);
	QWORD OldConvConn[64];
	QWORD ConvConn[64];
	INT i, j;
	for( i=0; i<64; i++ )
	{
		for ( INT j=0; j<64; j++ )
		{
			OldConvConn[i] = GLevel->Model->Nodes->Zones[i].Connectivity;
			if( i == j )
				GLevel->ZoneDist[i][j] = 0;
			else
				GLevel->ZoneDist[i][j] = 255;
		}
	}
	for( i=1; i<64; i++ )
	{
		for( j=0; j<64; j++ )
			for( INT k=0; k<64; k++ )
				if( (GLevel->ZoneDist[j][k] > i) && ((OldConvConn[j] & ((QWORD)1 << k)) != 0) )
					GLevel->ZoneDist[j][k] = i;
		for( j=0; j<64; j++ )
			ConvConn[j] = 0;
		for( j=0; j<64; j++ )
			for( INT k=0; k<64; k++ )
				if( (OldConvConn[j] & ((QWORD)1 << k)) != 0 )
					ConvConn[j] = ConvConn[j] | OldConvConn[k];
		for( j=0; j<64; j++ )
			OldConvConn[j] = ConvConn[j];
	}
	unguard;

	// Init the game info.
	char Options[1024]="";
	char Error256[256]="";
	char GameClassName[256]="";
	guard(InitGameInfo);
	for( INT i=0; i<URL.Op.Num(); i++ )
	{
		appStrcat( Options, "?" );
		appStrcat( Options, *URL.Op(i) );
		Parse( *URL.Op(i), "GAME=", GameClassName, ARRAY_COUNT(GameClassName) );
	}
	if( GLevel->IsServer() && !Info->Game )
	{
		// Get the GameInfo class.
		UClass* GameClass=NULL;
		if( !GameClassName[0] )
		{
			GameClass=Info->DefaultGameType;
			if( !GameClass )
				GameClass = GObj.LoadClass( AGameInfo::StaticClass, NULL, Client ? "ini:Engine.Engine.DefaultGame" : "ini:Engine.Engine.DefaultServerGame", NULL, LOAD_NoFail | LOAD_KeepImports, GLevel->GetSandbox() );
		}
		else GameClass = GObj.LoadClass( AGameInfo::StaticClass, NULL, GameClassName, NULL, LOAD_NoFail | LOAD_KeepImports, GLevel->GetSandbox() );

		// Spawn the GameInfo.
		debugf( NAME_Log, "Game class is '%s'", GameClass->GetName() );
		Info->Game = (AGameInfo*)GLevel->SpawnActor( GameClass );
		check(Info->Game!=NULL);
	}
	unguard;

	// Listen for clients.
	guard(Listen);
	if( !Client || URL.HasOption("Listen") )
	{
		char Error256[256];
		if( !GLevel->Listen( Error256 ) )
			appErrorf( LocalizeError("ServerListen"), Error256 );
	}
	unguard;

	// Init detail.
	Info->bHighDetailMode = 1;
	if
	(	Client
	&&	Client->Viewports.Num()
	&&	Client->Viewports(0)->RenDev
	&&	!Client->Viewports(0)->RenDev->HighDetailActors )
		Info->bHighDetailMode = 0;

	// Init level gameplay info.
	guard(BeginPlay);
	GLevel->iFirstDynamicActor = 0;
	if( !Info->bBegunPlay )
	{
		// Lock the level.
		debugf( NAME_Log, "Bringing %s up for play...", GLevel->GetFullName() );
		GLevel->TimeSeconds = 0;
		GLevel->GetLevelInfo()->TimeSeconds = 0;

		// Init touching actors.
		INT i;
		for( i=0; i<GLevel->Num(); i++ )
			if( GLevel->Actors(i) )
				for( INT j=0; j<ARRAY_COUNT(GLevel->Actors(i)->Touching); j++ )
					GLevel->Actors(i)->Touching[j] = NULL;

		// Handle network issues.
		if( !GLevel->IsServer() )
		{
			// Kill off actors that aren't interesting to the client.
			for( INT i=0; i<GLevel->Num(); i++ )
			{
				AActor* Actor = GLevel->Actors(i);
				if( Actor )
				{
					if( Actor->bStatic || Actor->bNoDelete )
						Exchange( Actor->Role, Actor->RemoteRole );
					else
						GLevel->DestroyActor( Actor );
				}
			}
		}

		// Init scripting.
		for( i=0; i<GLevel->Num(); i++ )
			if( GLevel->Actors(i) )
				GLevel->Actors(i)->InitExecution();

		// Enable actor script calls.
		Info->bBegunPlay = 1;
		Info->bStartup = 1;

		// Init the game.
		if( Info->Game )
			Info->Game->eventInitGame( Options, Error256 );

		// Send PreBeginPlay.
		for( i=0; i<GLevel->Num(); i++ )
			if( GLevel->Actors(i) )
				GLevel->Actors(i)->eventPreBeginPlay();

		// Set BeginPlay.
		for( i=0; i<GLevel->Num(); i++ )
			if( GLevel->Actors(i) )
				GLevel->Actors(i)->eventBeginPlay();

		// Set zones.
		for( i=0; i<GLevel->Num(); i++ )
			if( GLevel->Actors(i) )
				GLevel->SetActorZone( GLevel->Actors(i), 1, 1 );

		// Post begin play.
		for( i=0; i<GLevel->Num(); i++ )
			if( GLevel->Actors(i) )
				GLevel->Actors(i)->eventPostBeginPlay();

		// Begin scripting.
		for( i=0; i<GLevel->Num(); i++ )
			if( GLevel->Actors(i) )
				GLevel->Actors(i)->eventSetInitialState();

		// Find bases
		for( i=0; i<GLevel->Num(); i++ )
		{
			if( GLevel->Actors(i) && !GLevel->Actors(i)->Base && GLevel->Actors(i)->bCollideWorld 
				 && (GLevel->Actors(i)->IsA(ADecoration::StaticClass) || GLevel->Actors(i)->IsA(AInventory::StaticClass) || GLevel->Actors(i)->IsA(APawn::StaticClass)) 
				 &&	((GLevel->Actors(i)->Physics == PHYS_None) || (GLevel->Actors(i)->Physics == PHYS_Rotating)) )
			{
				 GLevel->Actors(i)->FindBase();
				 if ( GLevel->Actors(i)->Base == Info )
					 GLevel->Actors(i)->SetBase(NULL, 0);
			}
		}
		Info->bStartup = 0;
	}
	unguard;

	// Rearrange actors: static first, then others.
	guard(Rearrange);
	TArray<AActor*> Actors;
	Actors.AddItem(GLevel->Element(0));
	Actors.AddItem(GLevel->Element(1));
	INT i;
	for( i=2; i<GLevel->Num(); i++ )
		if( GLevel->Element(i) && GLevel->Element(i)->bStatic )
			Actors.AddItem( GLevel->Element(i) );
	GLevel->iFirstDynamicActor=Actors.Num();
	for( i=2; i<GLevel->Num(); i++ )
		if( GLevel->Element(i) && !GLevel->Element(i)->bStatic )
			Actors.AddItem( GLevel->Element(i) );
	GLevel->Empty();
	GLevel->Add( Actors.Num() );
	for( i=0; i<Actors.Num(); i++ )
		GLevel->Element(i) = Actors(i);
	unguard;

	// Cleanup profiling.
#if DO_SLOW_GUARD
	guard(CleanupProfiling);
	for( TObjectIterator<UFunction> It; It; ++It )
		It->Calls = It->Cycles=0;
	GTicks=1;
	unguard;
#endif

	// Client init.
	guard(ClientInit);
	if( Client )
	{
		// [KHG] Load: GameInfo.Login resets ViewRotation to body Rotation (pitch 0),
		// which breaks MagBootWalk's surface trace. Catch the saved pawn's view first.
		FRotator SavedViewRotation;
		UBOOL bRestoreSavedView = 0;
		if( URL.HasOption("load") )
		{
			ULevel* PawnLevel = GLevel->IsServer() ? GLevel : GEntry;
			for( INT i=0; i<PawnLevel->Num(); i++ )
			{
				APlayerPawn* SavedPawn = Cast<APlayerPawn>(PawnLevel->Actors(i));
				if( SavedPawn && SavedPawn->Player==NULL )
				{
					SavedViewRotation = SavedPawn->ViewRotation;
					bRestoreSavedView = 1;
					break;
				}
			}
		}

		// Match Viewports to actors.
		MatchViewportsToActors( Client, GLevel->IsServer() ? GLevel : GEntry, URL );

		// [KHG] Heal savegame AI state/stasis/stale refs on every load.
		if( URL.HasOption("load") )
			KhgAiHealOnLoad( GLevel->IsServer() ? GLevel : GEntry );

		// Reset input.
		for( INT i=0; i<Client->Viewports.Num(); i++ )
			Client->Viewports(i)->Input->ResetInput();

		// Init brush tracker.
		GLevel->BrushTracker = GNewBrushTracker( GLevel );

		// Set up audio.
		if( Audio && Client->Viewports.Num()>0 )
			Audio->SetViewport( Client->Viewports(0) );

		// [KHG] Restore saved view. Also re-run ZoneChange on load: bBegunPlay skips
		// the BeginPlay SetActorZone pass, so MagBoots never auto-activate in zero-G.
		if( Client->Viewports.Num() )
		{
			APlayerPawn* P = Client->Viewports(0)->Actor;
			if( P )
			{
				if( bRestoreSavedView )
					P->ViewRotation = SavedViewRotation;
				AZoneInfo* Zone = P->Region.Zone;
				if( Zone && (Abs(Zone->ZoneGravity.Z) <= 100.0f || Zone->bGravityZone) )
					P->eventZoneChange( Zone );
			}
		}
	}
	unguard;

	// Init detail.
	GLevel->DetailChange( Info->bHighDetailMode );

	// Remember the URL.
	guard(RememberURL);
	LastURL = URL;
	unguard;

	// Successfully started local level.
	return GLevel;
	unguard;
}

/*-----------------------------------------------------------------------------
	Game Viewport functions.
-----------------------------------------------------------------------------*/

//
// Draw a global view.
//
#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__) || defined(PLATFORM_LINUX)
// [KHG] FMV compositing hooks, implemented in NSDLDrv/FMVPlayer.cpp; resolved at the final libUnreal link (no CMake dependency between the Engine and NSDLDrv static modules).
extern "C" int  UE1FMVIsActive( void );
extern "C" void UE1FMVDrawActiveFrame( void );
extern "C" int  UE1FMVGetFrameBGRA( const unsigned char** outData, int* outW, int* outH );
extern "C" int  UE1FMVIsComposite( void );
extern "C" int  UE1FMVGetOverlayBGRA( const unsigned char** outData, int* outW, int* outH );

// [KHG] Present the active FMV's current frame via the render device DrawTile (Vulkan + GLES); bBlackBackdrop also paints a full-screen black rect first so when drawn ON TOP of the menu/HUD nothing shows through the letterbox bars.
static void UE1FMVPresentFrame( UViewport* Viewport, FSceneNode* Frame, UBOOL bBlackBackdrop )
{
	// Paint the black backdrop FIRST and UNCONDITIONALLY: it covers world + HUD/menu AND the stale 3D frame that lingers while a large clip (intro.avi ~140MB) opens before its first frame decodes (legacy UE1FMVBlackout uses SDL_GL swaps which no-op under Vulkan, so without this the last engine frame flashes through).
	if( bBlackBackdrop && Viewport->RenDev )
		Viewport->RenDev->Draw2DPoint( Frame, FPlane(0,0,0,1), 0, 0.f, 0.f, Frame->FX, Frame->FY );

	const unsigned char* FMVData = NULL; INT FMVW = 0, FMVH = 0;
	if( !Viewport->RenDev || !UE1FMVGetFrameBGRA( &FMVData, &FMVW, &FMVH ) || !FMVData || FMVW <= 0 || FMVH <= 0 )
	{
		UE1FMVDrawActiveFrame();   // legacy GLES path (no-ops cleanly when no GL context)
		return;
	}

	FMipmap FMVMip;
	FMVMip.DataPtr = (BYTE*)FMVData;
	FMVMip.USize = FMVW; FMVMip.VSize = FMVH;
	FMVMip.UBits = 0; FMVMip.VBits = 0;
	FTextureInfo FMVInfo;
	appMemset( &FMVInfo, 0, sizeof(FMVInfo) );
	FMVInfo.CacheID      = (QWORD)0x4B4847464D560001ULL;  // fixed "KHGFMV\0\1" slot (one reused image)
	FMVInfo.Format       = TEXF_RGB32;   // 32-bit BGRA (VulkanDrv GetTexture swaps to RGBA)
	FMVInfo.UScale       = FMVInfo.VScale = 1.f;
	FMVInfo.USize        = FMVW; FMVInfo.VSize = FMVH;
	FMVInfo.UClamp       = FMVW; FMVInfo.VClamp = FMVH;
	FMVInfo.NumMips      = 1;
	FMVInfo.Mips[0]      = &FMVMip;
	FMVInfo.Palette      = NULL;
	FMVInfo.TextureFlags = TF_RealtimeChanged;   // force re-upload of the new frame each tick
	// Letterbox to the frame, preserving the video's aspect.
	FLOAT Sx = Frame->FX, Sy = Frame->FY;
	FLOAT Scale = Min( Sx / (FLOAT)FMVW, Sy / (FLOAT)FMVH );
	FLOAT Dw = (FLOAT)FMVW * Scale, Dh = (FLOAT)FMVH * Scale;
	FLOAT Dx = ( Sx - Dw ) * 0.5f, Dy = ( Sy - Dh ) * 0.5f;
	// [KHG] Content drawn FULL/OPAQUE; for composite clips the masked overlay drawn ON TOP (below) carries the window alpha and does ALL the masking, so the content needs no cut here (replaces the old PF_Masked + hardcoded hex-cut that could mis-center/ring the edge).
	DWORD FMVFlags = PF_NoSmooth;
	Viewport->RenDev->DrawTile( Frame, FMVInfo, Dx, Dy, Dw, Dh, 0.f, 0.f, (FLOAT)FMVW, (FLOAT)FMVH,
		NULL, 1.f, FPlane(1,1,1,1), FPlane(0,0,0,0), FMVFlags );

	// [KHG] Composite clips: draw the retained alpha-masked Klingon console-frame overlay (buildup.avi final frame: ornate border opaque, hex window alpha=0) ON TOP of the hex content at the same letterbox rect — the Vulkan equivalent of the GL DrawComposite path.
	const unsigned char* OvData = NULL; INT OvW = 0, OvH = 0;
	if( UE1FMVIsComposite() && UE1FMVGetOverlayBGRA( &OvData, &OvW, &OvH ) && OvData && OvW > 0 && OvH > 0 )
	{
		FMipmap OvMip;
		OvMip.DataPtr = (BYTE*)OvData;
		OvMip.USize = OvW; OvMip.VSize = OvH; OvMip.UBits = 0; OvMip.VBits = 0;
		FTextureInfo OvInfo;
		appMemset( &OvInfo, 0, sizeof(OvInfo) );
		OvInfo.CacheID      = (QWORD)0x4B4847464D560002ULL;  // distinct "KHGFMV\0\2" overlay slot
		OvInfo.Format       = TEXF_RGB32;
		OvInfo.UScale       = OvInfo.VScale = 1.f;
		OvInfo.USize        = OvW; OvInfo.VSize = OvH;
		OvInfo.UClamp       = OvW; OvInfo.VClamp = OvH;
		OvInfo.NumMips      = 1;
		OvInfo.Mips[0]      = &OvMip;
		OvInfo.Palette      = NULL;
		OvInfo.TextureFlags = TF_RealtimeChanged;   // re-upload (overlay differs per briefing)
		Viewport->RenDev->DrawTile( Frame, OvInfo, Dx, Dy, Dw, Dh, 0.f, 0.f, (FLOAT)OvW, (FLOAT)OvH,
			NULL, 1.f, FPlane(1,1,1,1), FPlane(0,0,0,0), PF_NoSmooth | PF_Masked );
	}
}
#endif

#if defined(PLATFORM_ANDROID) || defined(PLATFORM_LINUX)
// The KHG player setup menu (and its mesh-selection subclass) is authored for
// 640x480: the 2D MenuBck2 frame and the 3D preview are both composed for 4:3.
// Other KHG menus keep native 16:9. For this one menu, keep the full 16:9
// viewport but render the 3D preview with a 4:3 vertical FOV so it stretches
// across the same width as the 4:3-authored frame. This matches the working
// 4:3 composition without pillarboxing or touching shipped game data.
static UBOOL UE1AndroidIsPlayerSetupMenu( UViewport* Viewport )
{
	if( !Viewport || !Viewport->Actor || !Viewport->Actor->myHUD )
		return 0;
	AMenu* Menu = Viewport->Actor->myHUD->MainMenu;
	if( !Menu )
		return 0;
	for( UClass* C = Menu->GetClass(); C; C = C->GetSuperClass() )
		if( !appStricmp( C->GetName(), "KlingonMenuPlayer" ) )
			return 1;
	return 0;
}
#endif

//-----------------------------------------------------------------------------
// Dedicated render thread: producer / renderer handoff.
//
// The renderer traverses the level and records command buffers. It reads actor,
// level, model and texture state, so the producer is parked at the handoff
// while it runs; simulation for the next frame starts only after the render
// thread has released the world. With KHG_RENDER_THREAD=1 the Vulkan backend
// thread is compiled out and this thread owns submit/present too, so there is
// one render handoff rather than a second submit handoff. This is the ownership
// boundary UE1's mutable world permits without a full render-world snapshot.
//-----------------------------------------------------------------------------
#if KHG_RENDER_THREAD
namespace
{
	std::thread					GRenderThread;
#if defined(__linux__) || defined(__ANDROID__)
	pthread_t					GRenderPthread = 0;
#endif
	std::mutex					GRenderMutex;
	std::condition_variable		GRenderCv;
	std::condition_variable		GRenderDoneCv;
	UEngine*					GRenderEngine = nullptr;
	UViewport*					GRenderViewport = nullptr;
	uint64_t					GRenderRequest = 0;
	uint64_t					GRenderDone = 0;
	bool						GRenderStop = false;
	bool						GRenderStarted = false;
	bool						GRenderJoined = false;
	UViewport*					GRenderTailViewport = nullptr;
	bool						GRenderTailPending = false;
	std::condition_variable		GRenderTailCv;
	std::exception_ptr			GRenderError;

	// [KHG] Park census. A notification is only issued to a thread that is
	// actually parked, so an unparked handoff costs one atomic load instead of a
	// futex_wake syscall. Every flag is set while holding GRenderMutex and read
	// by the waker under it, so a publish cannot race past a park.
	std::atomic<bool>			GRenderParked { false };
	std::atomic<bool>			GProducerParked { false };
	std::atomic<bool>			GTailParked { false };

	// Producer-side barrier before touching the window/swapchain. The world
	// simulation is already finished at this point, so overlap is retained; this
	// only prevents SDL/Android surface or viewport-size mutation from racing the
	// renderer-owned tail.
	void KhgRenderTailWaitImpl()
	{
#if KHG_OVERLAP_TAIL && KHG_RENDER_THREAD
#if defined(__linux__) || defined(__ANDROID__)
		if( GRenderStarted && pthread_equal( pthread_self(), GRenderPthread ) )
			return;
#else
		if( GRenderStarted && std::this_thread::get_id() == GRenderThread.get_id() )
			return;
#endif
		std::unique_lock<std::mutex> Lock( GRenderMutex );
		// Look before parking: the tail is usually already finished by the time
		// the producer asks, and a predicate test under the lock costs no syscall.
		if( !GRenderTailPending && GRenderDone == GRenderRequest )
			return;
		GTailParked.store( true, std::memory_order_relaxed );
		GRenderTailCv.wait( Lock, []
		{
			// No renderer-owned tail and no in-flight recording. Producer-side
			// window/swapchain/readback mutation is only legal in this state.
			return ( !GRenderTailPending && GRenderDone == GRenderRequest ) || GRenderStop;
		} );
		GTailParked.store( false, std::memory_order_relaxed );
#endif
	}

	// Called on the render thread at the end of UEngine::Draw. The actual
	// Viewport::Unlock is run by RenderThreadMain after it signals the producer,
	// so simulation overlaps postprocess + queue submit + present.
	void KhgRenderTailSubmit( UViewport* Viewport )
	{
#if KHG_OVERLAP_TAIL && KHG_RENDER_THREAD
		GRenderTailViewport = Viewport;
#else
		if( Viewport )
			Viewport->Unlock( 1 );
#endif
	}

	void RenderThreadMain()
	{
#if defined(__linux__) || defined(__ANDROID__)
		pthread_setname_np( pthread_self(), "KHGRender" );
#endif
		// Frame-critical class: the census showed this thread's involuntary
		// switches are preemption outside every wait, so it takes the scheduler
		// class that stops incidental threads preempting it mid-recording.
		if( !KhgSetCurrentThreadNice( KHG_RENDER_THREAD_NICE ) )
		{
		}
		for( ;; )
		{
			UEngine* Engine = nullptr;
			UViewport* Viewport = nullptr;
			uint64_t Seq = 0;
			{
				std::unique_lock<std::mutex> Lock( GRenderMutex );
				// Look before parking: a request published while the tail ran is
				// already visible here, so back-to-back frames cost no futex.
				if( !GRenderStop && GRenderRequest <= GRenderDone )
				{
					GRenderParked.store( true, std::memory_order_relaxed );
					GRenderCv.wait( Lock, [&] { return GRenderStop || GRenderRequest > GRenderDone; } );
					GRenderParked.store( false, std::memory_order_relaxed );
				}
				if( GRenderStop && GRenderRequest == GRenderDone )
					return;
				Engine = GRenderEngine;
				Viewport = GRenderViewport;
				Seq = GRenderRequest;
			}

			try
			{
				if( Engine && Viewport )
					Engine->Draw( Viewport, 0, 0 );
			}
			catch( ... )
			{
				std::lock_guard<std::mutex> Lock( GRenderMutex );
				if( !GRenderError )
					GRenderError = std::current_exception();
			}

			UViewport* TailViewport = nullptr;
			bool ProducerParked = false;
			{
				std::lock_guard<std::mutex> Lock( GRenderMutex );
				TailViewport = GRenderTailViewport;
				GRenderTailViewport = nullptr;
				GRenderTailPending = TailViewport != nullptr;
				GRenderDone = Seq;
				// One notification for the frame: release the producer only if it
				// is actually parked on the handoff.
				ProducerParked = GProducerParked.load( std::memory_order_relaxed );
			}
			if( ProducerParked )
				GRenderDoneCv.notify_one();

			// Producer is now free to simulate; run the renderer-owned tail.
			if( TailViewport )
			{
				TailViewport->Unlock( 1 );
				bool TailParked = false;
				{
					std::lock_guard<std::mutex> Lock( GRenderMutex );
					GRenderTailPending = false;
					TailParked = GTailParked.load( std::memory_order_relaxed );
				}
				if( TailParked )
					GRenderTailCv.notify_one();
			}
		}
	}

	bool StartRenderThread()
	{
		if( GRenderStarted )
			return true;
#if defined(__linux__) || defined(__ANDROID__)
		pthread_attr_t Attr;
		pthread_attr_init( &Attr );
		pthread_attr_setstacksize( &Attr, 2 * 1024 * 1024 );
		int Rc = pthread_create( &GRenderPthread, &Attr, [](void*) -> void* { RenderThreadMain(); return nullptr; }, nullptr );
		pthread_attr_destroy( &Attr );
		if( Rc != 0 )
			return false;
		GRenderStarted = true;
		GRenderJoined = false;
		return true;
#else
		try
		{
			GRenderThread = std::thread( RenderThreadMain );
			GRenderStarted = true;
			return true;
		}
		catch( ... )
		{
			return false;
		}
#endif
	}
}

ENGINE_API void KhgRenderFrame( UEngine* Engine, UViewport* Viewport )
{
	std::unique_lock<std::mutex> Lock( GRenderMutex );
	if( GRenderStop )
	{
		// Shutdown has begun; the engine/level may already be gone.
		return;
	}
	if( !StartRenderThread() )
	{
		// Thread creation failed: execute on the caller rather than dropping the
		// frame. This is not a runtime optimization switch; it only covers an
		// unavailable thread.
		Lock.unlock();
		if( Engine && Viewport )
			Engine->Draw( Viewport, 0, 0 );
		return;
	}
	GRenderEngine = Engine;
	GRenderViewport = Viewport;
	uint64_t Seq = ++GRenderRequest;
	// Signal only a parked renderer; while the mutex is held a racing park cannot
	// miss the request because it re-tests the predicate under the same lock.
	if( GRenderParked.load( std::memory_order_relaxed ) )
		GRenderCv.notify_one();
	// Look before parking: a renderer that finished the recording inside this
	// critical section already published Done, and parking would cost a futex
	// pair for a wait that is over.
	if( GRenderDone < Seq )
	{
		GProducerParked.store( true, std::memory_order_relaxed );
		GRenderDoneCv.wait( Lock, [&] { return GRenderDone >= Seq || GRenderStop; } );
		GProducerParked.store( false, std::memory_order_relaxed );
	}
	if( GRenderError )
	{
		std::exception_ptr Error = GRenderError;
		GRenderError = nullptr;
		Lock.unlock();
		std::rethrow_exception( Error );
	}
}

ENGINE_API void KhgRenderThreadShutdown()
{
#if defined(__linux__) || defined(__ANDROID__)
	{
		std::lock_guard<std::mutex> Lock( GRenderMutex );
		GRenderStop = true;
	}
	GRenderCv.notify_all();
	GRenderTailCv.notify_all();
	if( GRenderStarted && !GRenderJoined )
	{
		pthread_join( GRenderPthread, nullptr );
		GRenderJoined = true;
	}
#else
	{
		std::lock_guard<std::mutex> Lock( GRenderMutex );
		GRenderStop = true;
	}
	GRenderCv.notify_all();
	GRenderTailCv.notify_all();
	if( GRenderThread.joinable() )
		GRenderThread.join();
#endif
}
#else
ENGINE_API void KhgRenderFrame( UEngine* Engine, UViewport* Viewport )
{
	if( Engine && Viewport )
		Engine->Draw( Viewport, 0, 0 );
}
ENGINE_API void KhgRenderThreadShutdown() {}
#endif

ENGINE_API void KhgRenderTailWait()
{
#if KHG_RENDER_THREAD
	KhgRenderTailWaitImpl();
#endif
}

void UGameEngine::Draw( UViewport* Viewport, BYTE* HitData, INT* HitSize )
{
	guard(UGameEngine::Draw);

	// One monotonic sample for everything in this frame that needs only the
	// current time (render stats, corona decay, audio listener time).
	appUpdateFrameClock();


	// Get view location.
	AActor*      ViewActor    = Viewport->Actor;
	FVector      ViewLocation = ViewActor->Location;
	FRotator     ViewRotation = ViewActor->Rotation;
	Viewport->Actor->eventPlayerCalcView( ViewActor, ViewLocation, ViewRotation );
	check(ViewActor);

	// See if viewer is inside world.
	DWORD LockFlags=0;
	FCheckResult Hit;
	if( !GLevel->Model->PointCheck(Hit,NULL,ViewLocation,FVector(0,0,0),0) )
		LockFlags |= LOCKR_ClearScreen;

	// Lock the Viewport.
	check(Render);
	FPlane FlashScale = Client->ScreenFlashes ? 0.5*Viewport->Actor->FlashScale : FVector(0.5,0.5,0.5);
	FPlane FlashFog   = Client->ScreenFlashes ? Viewport->Actor->FlashFog : FVector(0,0,0);
	FlashScale.X = Clamp( FlashScale.X, 0.f, 1.f );
	FlashScale.Y = Clamp( FlashScale.Y, 0.f, 1.f );
	FlashScale.Z = Clamp( FlashScale.Z, 0.f, 1.f );
	FlashFog.X   = Clamp( FlashFog.X  , 0.f, 1.f );
	FlashFog.Y   = Clamp( FlashFog.Y  , 0.f, 1.f );
	FlashFog.Z   = Clamp( FlashFog.Z  , 0.f, 1.f );
	if( !Viewport->Lock(FlashScale,FlashFog,FPlane(0,0,0,0),LockFlags,HitData,HitSize) )
	{
		debugf( NAME_Warning, "Couldn't lock Viewport for drawing" );
		return;
	}

	// Setup rendering coords.
	FMemMark SceneMark(GSceneMem);
	FSceneNode* Frame = Render->CreateMasterFrame( Viewport, ViewLocation, ViewRotation, NULL );
#if defined(PLATFORM_ANDROID) || defined(PLATFORM_LINUX)
	Frame->bAndroidSetupMenu = UE1AndroidIsPlayerSetupMenu( Viewport );
#endif

	// Update level audio. The render thread executes this path, so make the
	// OpenAL context current for this thread before any AL call.
	if( Audio )
	{
		Audio->MakeRenderThreadCurrent();
		uclock(GLevel->AudioTickCycles);
		// The AL update can block on the mixer's device lock; counted as its own
		// site so an audio wake misattributed to the renderer is visible.
		Audio->Update( ViewActor->Region, Frame->Coords );
		uunclock(GLevel->AudioTickCycles);
	}
	FMemMark MemMark(GMem);
	FMemMark DynMark(GDynMem);

	// Render.
	Render->PreRender( Frame );
	if( Viewport->Console )
		Viewport->Console->PreRender( Frame );
	Viewport->Canvas->Update( Frame );
	Viewport->Actor->eventPreRender( Viewport->Canvas );
	if( Frame->X>0 && Frame->Y>0 )
		Render->DrawWorld( Frame );
#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__) || defined(PLATFORM_LINUX)
	// [KHG] FMV (playavi) present: while ANY clip is active, present it ON TOP of the world AND HUD/menu with a black backdrop. The KHG menu keeps drawing during the blocking playavi loop, so presenting under it let the menu composite over the briefing; drawing on top after PostRender guarantees the movie is what the player sees.
	const UBOOL bFMVActive = UE1FMVIsActive();
#endif
	Viewport->RenDev->EndFlash();
	Viewport->Actor->eventPostRender( Viewport->Canvas );
	if( Viewport->Console )
		Viewport->Console->PostRender( Frame );
	Render->PostRender( Frame );
#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(__ANDROID__) || defined(PLATFORM_LINUX)
	if( bFMVActive )
		UE1FMVPresentFrame( Viewport, Frame, /*bBlackBackdrop=*/1 );
#endif

	// Done. Under KHG_OVERLAP_TAIL the render thread defers Unlock until after
	// it has signalled the producer, so simulation overlaps postprocess/submit.
#if KHG_RENDER_THREAD
	KhgRenderTailSubmit( Viewport );
#else
	Viewport->Unlock( 1 );
#endif
	MemMark.Pop();
	DynMark.Pop();
	SceneMark.Pop();

	unguard;
}

void ExportTravel( FOutputDevice& Out, AActor* Actor )
{
	guard(ExportTravel);
	check(Actor);
	if( !Actor->bTravel )
		return;
	Out.Logf( "Class=%s Name=%s\r\n{\r\n", Actor->GetClass()->GetPathName(), Actor->GetName() );
	for( TFieldIterator<UProperty> It(Actor->GetClass()); It; ++It )
	{
		for( INT Index=0; Index<It->ArrayDim; Index++ )
		{
			char Value[1024];
			if
			(	(It->PropertyFlags & CPF_Travel)
			&&	It->ExportText( Index, Value, (BYTE*)Actor, &Actor->GetClass()->Defaults(0), 0 ) )
			{
				Out.Log( It->GetName() );
				if( It->ArrayDim!=1 )
					Out.Logf( "[%i]", Index );
				Out.Log( "=" );
				UObjectProperty* Ref = Cast<UObjectProperty>( *It );
				if( Ref && Ref->PropertyClass->IsChildOf(AActor::StaticClass) )
				{
					UObject* Obj = *(UObject**)( (BYTE*)Actor + It->Offset + Index*It->GetElementSize() );
					Out.Logf( "%s\r\n", Obj ? Obj->GetName() : "None" );
				}
				Out.Logf( "%s\r\n", Value );
			}
		}
	}
	Out.Logf( "}\r\n" );
	unguard;
}

//
// Jumping viewport.
//
void UGameEngine::SetClientTravel( UPlayer* Player, const char* NextURL, UBOOL bURL, UBOOL bItems, ETravelType TravelType )
{
	guard(UGameEngine::SetClientTravel);
	if( !Player && Client && Client->Viewports.Num() )
	{
		Player = Client->Viewports(0);
	}
	if( Player )
	{
		if( NextURL && appStricmp(NextURL,"?RESTART")==0 && Player->Actor && Player->Actor->CarryInfo )
		{
			// Automatically carry items the player had at start.
			Player->TravelItems = Player->Actor->CarryInfo->Text;
		}
		else if( bItems )
		{
			// Export items and self.
			FStringOut CarryInfo;
			ExportTravel( CarryInfo, Player->Actor );
			for( AActor* Inv=Player->Actor->Inventory; Inv; Inv=Inv->Inventory )
				ExportTravel( CarryInfo, Inv );
			Player->TravelItems = CarryInfo;
		}
		if( bURL && Cast<UViewport>(Player) )
		{
			// Set next URL.
			Cast<UViewport>(Player)->TravelURL = NextURL;
			Cast<UViewport>(Player)->TravelType = TravelType;
		}
	}
	unguard;
}

/*-----------------------------------------------------------------------------
	Tick.
-----------------------------------------------------------------------------*/

//
// Get tick rate limitor.
//
INT UGameEngine::GetMaxTickRate()
{
	guard(UEngine::GetMaxTickRate);
	if( GLevel && GLevel->NetDriver && !GLevel->NetDriver->ServerConnection )
		return GLevel->NetDriver->MaxTicksPerSecond;
	else
		// [KHG] Single player has no NetDriver, and this override used to return
		// 0 here, which silently bypassed UEngine::GetMaxTickRate()'s Android
		// IMMEDIATE-present frame cap: MainLoop asked the engine for its rate,
		// got 0 and never ran the budget.
		return UEngine::GetMaxTickRate();
	unguard;
}

//
// Update everything.
//
#if defined(PLATFORM_ANDROID)
// KHG can restore a saved HUD actor whose HudMode is 5 (the intro/null value),
// which renders no weapon/armour HUD until the player cycles the HUD setting.
// On each new level/HUD, promote a null mode to the port default 2.  Only the
// initial value is repaired: a deliberate later 5 is left alone.
static AHUD* GAndroidLastHud = NULL;
static ULevel* GAndroidLastHudLevel = NULL;
static void AndroidDefaultHudMode( ULevel* Level, UClient* InClient )
{
	if( !Level || !InClient || !InClient->Viewports.Num() )
	{
		GAndroidLastHud = NULL;
		GAndroidLastHudLevel = NULL;
		return;
	}
	if( Level != GAndroidLastHudLevel )
	{
		GAndroidLastHudLevel = Level;
		GAndroidLastHud = NULL;
	}
	APlayerPawn* P = Cast<APlayerPawn>( InClient->Viewports(0)->Actor );
	if( !P || !P->myHUD )
		return;
	AHUD* H = P->myHUD;
	if( H == GAndroidLastHud )
		return;
	GAndroidLastHud = H;
	// The config/class default is 2. A restored save can still carry 0/1/5
	// (retail/hidden HUD) even though the config now says 2; promote those to
	// the class default. A deliberate default (e.g. 1 or 3) loaded from config
	// is left alone because the default object matches it.
	AHUD* Defaults = (AHUD*)H->GetClass()->GetDefaultObject();
	const INT DefaultHudMode = Defaults ? Defaults->HudMode : 0;
	if( DefaultHudMode == 2 && ( H->HudMode == 0 || H->HudMode == 1 || H->HudMode == 5 ) )
		H->HudMode = 2;
	UProperty* Dm = FindField<UProperty>( H->GetClass(), "DMHudMode" );
	if( Dm && Dm->GetElementSize() >= (INT)sizeof(INT) )
	{
		INT* Value = (INT*)((BYTE*)H + Dm->Offset);
		INT* DefaultValue = Defaults ? (INT*)((BYTE*)Defaults + Dm->Offset) : NULL;
		if( DefaultValue && *DefaultValue == 2 && ( *Value == 0 || *Value == 1 || *Value == 5 ) )
			*Value = 2;
	}
}
#endif

void UGameEngine::Tick( FLOAT DeltaSeconds )
{
	guard(UGameEngine::Tick);
	INT LocalTickCycles=0;
	uclock(LocalTickCycles);

	// If all viewports closed, time to exit.
	if( Client && Client->Viewports.Num()==0 )
	{
		debugf("All Windows Closed");
		appRequestExit();
		return;
	}

	// If game is paused, release the cursor.
	static UBOOL WasPaused=1;
	if( Client && Client->CaptureMouse && Client->Viewports.Num()==1 && GLevel && !Client->FullscreenViewport )
	{
		UBOOL IsPaused = (GLevel->GetLevelInfo()->Pauser[0]!=0) || (Client->Viewports(0)->Actor->bShowMenu);
		if( IsPaused && !WasPaused )
			Client->Viewports(0)->SetMouseCapture( 0, 0 );
		else if( WasPaused && !IsPaused )
			Client->Viewports(0)->SetMouseCapture( 1, 1, 1 );
		WasPaused = IsPaused;
	}
	else WasPaused=0;

	// Update subsystems.
	GObj.Tick();				
	GCache.Tick();

	// Update the level.
	guard(TickLevel);
	GameCycles=0;
	uclock(GameCycles);
	// Auto Aim is a single-player option: suppress the retail MyAutoAim
	// correction for every player pawn while a networked level ticks, then
	// restore the configured values. This never changes the saved setting.
	TArray<APlayerPawn*> NetAimPawns;
	TArray<FLOAT> NetAimSaved;
	if( GLevel && GLevel->GetLevelInfo()->NetMode != NM_Standalone )
	{
		for( APawn* N = GLevel->GetLevelInfo()->PawnList; N; N = N->nextPawn )
		{
			APlayerPawn* P = Cast<APlayerPawn>(N);
			if( P )
			{
				NetAimPawns.AddItem(P);
				NetAimSaved.AddItem(P->MyAutoAim);
				P->MyAutoAim = 1.0f;
			}
		}
	}
	if( GLevel )
		GLevel->Tick( LEVELTICK_All, DeltaSeconds );
	if( Client && Client->Viewports.Num() && Client->Viewports(0)->Actor->XLevel!=GLevel )
		Client->Viewports(0)->Actor->XLevel->Tick( LEVELTICK_All, DeltaSeconds );
	for( INT i=0; i<NetAimPawns.Num(); i++ )
		if( NetAimPawns(i) && NetAimPawns(i)->IsValid() )
			NetAimPawns(i)->MyAutoAim = NetAimSaved(i);

	KhgShuttleDoorEncroachFix( GLevel );
	KhgSentryHitboxFix( GLevel );
	uunclock(GameCycles);
	unguard;

	// Service native IpDrv sockets (UdpLink/TcpLink) after actors tick.
	guard(NetTickHook);
	if( GNetTickHook )
		GNetTickHook();
	unguard;

#if defined(PLATFORM_ANDROID)
	AndroidDefaultHudMode( GLevel, Client );
#endif

	// Handle server travelling.
	guard(ServerTravel);
	if( GLevel && *GLevel->GetLevelInfo()->NextURL )
	{
		if( (GLevel->GetLevelInfo()->NextSwitchCountdown-=DeltaSeconds) <= 0.0 )
		{
			// Travel to new level, and exit.
			TArray<FString> TravelNames;
			TArray<FString>	TravelItems;
			for( INT i=0; i<GLevel->Num(); i++ )
			{
				APlayerPawn* P = Cast<APlayerPawn>( GLevel->Element(i) );
				if( P && P->Player )
				{
					P->Player->TravelItems="";
					if( Cast<UNetConnection>(P->Player) )
						SetClientTravel( P->Player, GLevel->GetLevelInfo()->NextURL, 1, GLevel->GetLevelInfo()->bNextItems, TRAVEL_Relative );
					if( Cast<UViewport>( P->Player ) )
						Cast<UViewport>( P->Player )->TravelURL = "";
					new(TravelNames)FString(P->PlayerName);
					new(TravelItems)FString(P->Player->TravelItems);
				}
			}
			debugf( "Server switch level: %s", GLevel->GetLevelInfo()->NextURL );
			char Error256[256];
			Browse( FURL(&LastURL,GLevel->GetLevelInfo()->NextURL,TRAVEL_Relative), Error256 );
			*GLevel->GetLevelInfo()->NextURL = 0;
			GLevel->TravelNames = TravelNames;
			GLevel->TravelItems = TravelItems;
			return;
		}
	}
	unguard;

	// Handle client travelling.
	guard(ClientTravel);
	if( Client && Client->Viewports.Num() && Client->Viewports(0)->TravelURL!="" )
	{
		// Travel to new level, and exit.
		FString NextURL = Client->Viewports(0)->TravelURL;
		Client->Viewports(0)->TravelURL="";
		char Error256[256];
		Browse( FURL(&LastURL,*NextURL,Client->Viewports(0)->TravelType), Error256 );
		return;
	}
	unguard;

	// Update the pending level.
	guard(TickPending);
	if( GPendingLevel )
	{
		GPendingLevel->Tick( DeltaSeconds );
		if( GPendingLevel && GPendingLevel->Error256[0] )
		{
			// Pending connect failed.
			guard(PendingFailed);
			FString Str;
			GPendingLevel->URL.String( Str );
			debugf( NAME_Log, LocalizeError("Pending"), *Str, GPendingLevel->Error256 );
			delete GPendingLevel;
			GPendingLevel = NULL;
			//!!should convey this failure to the user by an in-game message.
			unguard;
		}
		else if( GPendingLevel->Success && !GPendingLevel->FilesNeeded && !GPendingLevel->SentJoin )
		{
			// Attempt to load the map.
			char Error256[256];
			guard(AttemptLoadPending);
			LoadMap( GPendingLevel->URL, GPendingLevel, Error256 );
			if( Error256[0] )
			{
				//!!report the error.
			}
			else if( !GPendingLevel->LonePlayer )
			{
				GPendingLevel->SentJoin = 1;
				GPendingLevel->NetDriver->ServerConnection->Logf( "JOIN" );
				GPendingLevel->NetDriver->ServerConnection->FlushNet();
				GPendingLevel->NetDriver = NULL;
				GLevel->GetLevelInfo()->LevelAction = LEVACT_Connecting;
				GEntry->GetLevelInfo()->LevelAction = LEVACT_Connecting;
			}
			unguard;

			// Kill the pending level.
			guard(KillPending);
			delete GPendingLevel;
			GPendingLevel = NULL;
			unguard;
		}
	}
	unguard;

	// Render everything.
	guard(ClientTick);
	INT LocalClientCycles=0;
	if( Client )
	{
		uclock(LocalClientCycles);
		Client->Tick();
		uunclock(LocalClientCycles);
	}
	ClientCycles=LocalClientCycles;
	unguard;

	uunclock(LocalTickCycles);
	TickCycles=LocalTickCycles;
	GTicks++;
	unguard;
}

/*-----------------------------------------------------------------------------
	Saving the game.
-----------------------------------------------------------------------------*/

//
// Save the current game state to a file.
//
UBOOL UGameEngine::LoadGame( INT SaveIndex )
{
	guard(UGameEngine::LoadGame);
	char Temp[256], Bare[64], Error256[256];
	if( SaveIndex < 0 )
		return 0;
	// [KHG] FURL rejects a multi-slash '/' save path as Valid=0 (it treats '/'
	// as a portal/trailing delimiter), so parse a slash-free dummy that sets the
	// "load" option, then point Map at the real file path directly.
	appSprintf( Bare, "Save%i.usa?load", SaveIndex );
	appSprintf( Temp, "%s" PATH_SEPARATOR "Save%i.usa", PATH(GSys->SavePath), SaveIndex );
	FURL LoadFileURL( &LastURL, Bare, TRAVEL_Partial );
	LoadFileURL.Map = Temp;
	if( !LoadMap(LoadFileURL,NULL,Error256) )
		return 0;

	// Copy the hub stack.
	INT i;
	for( i=0; i<GLevel->GetLevelInfo()->HubStackLevel; i++ )
	{
		char Src[256], Dest[256];
		appSprintf( Src, "%s" PATH_SEPARATOR "Save%i%i.usa", PATH(GSys->SavePath), SaveIndex, i );
		appSprintf( Dest, "%s" PATH_SEPARATOR "Game%i.usa", PATH(GSys->SavePath), i );
		appCopyFile( Src, Dest );
	}
	while( 1 )
	{
		appSprintf( Temp, "%s" PATH_SEPARATOR "Game%i.usa", PATH(GSys->SavePath), i++ );
		if( appFSize(Temp)<=0 )
			break;
		appUnlink( Temp );
	}
	LastURL = GLevel->URL;
	// A save created by the original PC game carries a khg: URL while this
	// port's config uses unreal: (or vice versa). Normalize the in-memory level
	// URL so a later Travel uses the configured protocol.
	if( appStricmp(*LastURL.Protocol, *FURL::DefaultProtocol)!=0 )
	{
		LastURL.Protocol = FURL::DefaultProtocol;
		GLevel->URL.Protocol = FURL::DefaultProtocol;
	}
	return 1;
	unguard;
}

void UGameEngine::SaveGame( INT Position )
{
	guard(UGameEngine::SaveGame);
	char Filename[256];
	appMkdir( PATH(GSys->SavePath) );
	appSprintf( Filename, "%s" PATH_SEPARATOR "Save%i.usa", PATH(GSys->SavePath), Position );
	GLevel->GetLevelInfo()->LevelAction=LEVACT_Saving;
	PaintProgress();
	GSystem->BeginSlowTask( LocalizeProgress("Saving"), 1, 0 );
	if( GLevel->BrushTracker )
	{
		GLevel->BrushTracker->Exit();
		delete GLevel->BrushTracker;
	}
	GLevel->CleanupDestroyed( 1 );
	if( GObj.SavePackage( GLevel->GetParent(), GLevel, 0, Filename ) )
	{
		// Copy the hub stack.
		INT i;
		for( i=0; i<GLevel->GetLevelInfo()->HubStackLevel; i++ )
		{
			char Src[256], Dest[256];
			appSprintf( Src, "%s" PATH_SEPARATOR "Game%i.usa", PATH(GSys->SavePath), i );
			appSprintf( Dest, "%s" PATH_SEPARATOR "Save%i%i.usa", PATH(GSys->SavePath), Position, i );
			appCopyFile( Src, Dest );
		}
		while( 1 )
		{
			appSprintf( Filename, "%s" PATH_SEPARATOR "Save%i%i.usa", PATH(GSys->SavePath), Position, i++ );
			if( appFSize(Filename)<=0 )
				break;
			appUnlink( Filename );
		}
	}
	for( INT i=0; i<GLevel->Num(); i++ )
		if( Cast<AMover>(GLevel->Actors(i)) )
			Cast<AMover>(GLevel->Actors(i))->SavedPos = FVector(-1,-1,-1);
	GLevel->BrushTracker = GNewBrushTracker( GLevel );
	GSystem->EndSlowTask();
	GLevel->GetLevelInfo()->LevelAction=LEVACT_None;

	unguard;
}

/*-----------------------------------------------------------------------------
	Mouse feedback.
-----------------------------------------------------------------------------*/

//
// Mouse delta while dragging.
//
void UGameEngine::MouseDelta( UViewport* Viewport, DWORD ClickFlags, FLOAT DX, FLOAT DY )
{
	guard(UGameEngine::MouseDelta);
	if( (ClickFlags & MOUSE_FirstHit) && Client && Client->Viewports.Num()==1 && GLevel && !Client->FullscreenViewport && GLevel->GetLevelInfo()->Pauser[0]==0 && !Viewport->Actor->bShowMenu )
	{
		Viewport->SetMouseCapture( 1, 1, 1 );
	}
	else if( (ClickFlags & MOUSE_LastRelease) && !Client->CaptureMouse )
	{
		Viewport->SetMouseCapture( 0, 0 );
	}
	unguard;
}

//
// Absolute mouse position.
//
void UGameEngine::MousePosition( UViewport* Viewport, DWORD ClickFlags, FLOAT X, FLOAT Y )
{
	guard(UGameEngine::MousePosition);
	unguard;
}

//
// Mouse clicking.
//
void UGameEngine::Click( UViewport* Viewport, DWORD ClickFlags, FLOAT X, FLOAT Y )
{
	guard(UGameEngine::Click);
	unguard;
}

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
