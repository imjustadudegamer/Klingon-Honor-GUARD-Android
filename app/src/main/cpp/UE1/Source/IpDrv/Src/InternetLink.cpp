/*=============================================================================
	InternetLink.cpp: Script-compatible native functions for KHG IpDrv.u.

	KHG's IpDrv.u declares InternetLink as an intrinsic Actor class but ships
	no native class of its own.  We keep the script class (and therefore every
	property offset/default that UdpBeacon/ClientBeaconReceiver were compiled
	against) and bind the intrinsic functions to these exports.
=============================================================================*/

#include "IpDrvPrivate.h"

/*-----------------------------------------------------------------------------
	Property helpers.
-----------------------------------------------------------------------------*/

UProperty* KhgFindProp( UObject* Obj, const char* Name )
{
	if( !Obj )
		return NULL;
	return FindField<UProperty>( Obj->GetClass(), Name );
}

INT KhgGetIntProp( UObject* Obj, const char* Name, INT Default )
{
	UProperty* P = KhgFindProp( Obj, Name );
	if( !P || P->GetElementSize() < (INT)sizeof(INT) )
		return Default;
	return *(INT*)((BYTE*)Obj + P->Offset);
}

void KhgSetIntProp( UObject* Obj, const char* Name, INT Value )
{
	UProperty* P = KhgFindProp( Obj, Name );
	if( P && P->GetElementSize() >= (INT)sizeof(INT) )
		*(INT*)((BYTE*)Obj + P->Offset) = Value;
}

BYTE KhgGetByteProp( UObject* Obj, const char* Name, BYTE Default )
{
	UProperty* P = KhgFindProp( Obj, Name );
	if( !P || P->GetElementSize() < 1 )
		return Default;
	return *((BYTE*)Obj + P->Offset);
}

void KhgSetByteProp( UObject* Obj, const char* Name, BYTE Value )
{
	UProperty* P = KhgFindProp( Obj, Name );
	if( P && P->GetElementSize() >= 1 )
		*((BYTE*)Obj + P->Offset) = Value;
}

/*-----------------------------------------------------------------------------
	Resolve side table.
-----------------------------------------------------------------------------*/

static TArray<FResolveInfo*> GResolveInfos;

static INT KhgStoreResolve( FResolveInfo* Info )
{
	for( INT i=0; i<GResolveInfos.Num(); i++ )
	{
		if( !GResolveInfos(i) )
		{
			GResolveInfos(i) = Info;
			return i+1;
		}
	}
	return GResolveInfos.AddItem( Info ) + 1;
}

FResolveInfo* KhgGetResolve( INT Handle )
{
	if( Handle<=0 || Handle>GResolveInfos.Num() )
		return NULL;
	return GResolveInfos(Handle-1);
}

void KhgFreeResolve( INT Handle )
{
	if( Handle<=0 || Handle>GResolveInfos.Num() )
		return;
	FResolveInfo* Info = GResolveInfos(Handle-1);
	if( !Info )
		return;
	if( Info->ThreadId != 0 )
	{
		// The DNS thread may still write into this object; abandon it instead.
		// KhgIpDrvTick sweeps orphaned entries once ThreadId reaches 0.
		Info->Orphaned = 1;
		return;
	}
	GResolveInfos(Handle-1) = NULL;
	delete Info;
}

void KhgAbandonResolve( INT Handle )
{
	if( Handle<=0 || Handle>GResolveInfos.Num() )
		return;
	FResolveInfo* Info = GResolveInfos(Handle-1);
	if( !Info )
		return;
	if( Info->ThreadId != 0 )
	{
		Info->Orphaned = 1;
		return;
	}
	GResolveInfos(Handle-1) = NULL;
	delete Info;
}

void KhgSweepResolves()
{
	for( INT i=0; i<GResolveInfos.Num(); i++ )
	{
		FResolveInfo* Info = GResolveInfos(i);
		if( Info && Info->Orphaned && Info->ThreadId == 0 )
		{
			GResolveInfos(i) = NULL;
			delete Info;
		}
	}
}

/*-----------------------------------------------------------------------------
	Script events.
-----------------------------------------------------------------------------*/

void KhgFireResolved( UObject* Link, DWORD Addr )
{
	if( !Link )
		return;
	struct { FIpAddr Addr; } Parms;
	Parms.Addr.Addr = Addr;
	Parms.Addr.Port = 0;
	UFunction* Fn = Link->FindFunction( IPDRV_Resolved );
	if( Fn )
		Link->ProcessEvent( Fn, &Parms );
}

void KhgFireResolveFailed( UObject* Link )
{
	if( !Link )
		return;
	UFunction* Fn = Link->FindFunction( IPDRV_ResolveFailed );
	if( Fn )
		Link->ProcessEvent( Fn, NULL );
}

/*-----------------------------------------------------------------------------
	AInternetLink.
-----------------------------------------------------------------------------*/

//
// ParseURL: exploit the engine's FURL parser so the result matches ClientTravel.
//
void AInternetLink::execParseURL( FFrame& Stack, BYTE*& Result )
{
	guard(AInternetLink::execParseURL);
	P_GET_STRING(URL);
	P_GET_STRING_REF(Addr);
	P_GET_INT_REF(Port);
	P_GET_STRING_REF(LevelName);
	P_GET_STRING_REF(EntryName);
	P_FINISH;

	FURL Parsed( NULL, URL, TRAVEL_Absolute );
	if( !Parsed.Valid )
	{
		*(DWORD*)Result = 0;
		return;
	}
	appStrncpy( Addr, *Parsed.Host, 64 );
	*Port = Parsed.Port;
	appStrncpy( LevelName, *Parsed.Map, 64 );
	appStrncpy( EntryName, *Parsed.Portal, 64 );
	*(DWORD*)Result = 1;
	unguard;
}
AUTOREGISTER_INTRINSIC( AInternetLink, INDEX_NONE, execParseURL );

//
// Resolve: non-blocking DNS.  Numeric IPs resolve immediately; names go to a
// detached thread and are harvested by KhgIpDrvTick.  Never blocks the game
// thread (the old stub returned a zero address and never fired an event).
//
void AInternetLink::execResolve( FFrame& Stack, BYTE*& Result )
{
	guard(AInternetLink::execResolve);
	P_GET_STRING(Domain);
	P_FINISH;

	// Cancel any previous resolve on this object.
	INT Old = KhgGetIntProp( this, "PrivateResolveInfo", 0 );
	if( Old )
	{
		// Never delete a request while its DNS thread is still running.
		KhgAbandonResolve( Old );
		KhgSetIntProp( this, "PrivateResolveInfo", 0 );
	}

	if( !Domain || !*Domain )
	{
		KhgFireResolveFailed( this );
		return;
	}

	in_addr Addr;
	Addr.s_addr = inet_addr( Domain );
	if( Addr.s_addr != INADDR_NONE )
	{
		// Queue the result for KhgIpDrvTick instead of calling ProcessEvent
		// reentrantly from inside the Resolve() intrinsic.
		FResolveInfo* Info = new FResolveInfo( Domain );
		Info->Addr = Addr;
		Info->ThreadId = 0;
		KhgSetIntProp( this, "PrivateResolveInfo", KhgStoreResolve( Info ) );
		return;
	}

	FResolveInfo* Info = new FResolveInfo( Domain );
	KhgSetIntProp( this, "PrivateResolveInfo", KhgStoreResolve( Info ) );
	appThreadSpawn( (THREAD_FUNC)ResolveThreadEntry, Info, "KHGResolve", true, (DWORD*)&Info->ThreadId );
	unguard;
}
AUTOREGISTER_INTRINSIC( AInternetLink, INDEX_NONE, execResolve );

//
// GetLastError: errno, or the Winsock code.
//
void AInternetLink::execGetLastError( FFrame& Stack, BYTE*& Result )
{
	guard(AInternetLink::execGetLastError);
	P_FINISH;
	*(INT*)Result = errno;
	unguard;
}
AUTOREGISTER_INTRINSIC( AInternetLink, INDEX_NONE, execGetLastError );

//
// IpAddrToString: host-order IpAddr -> "a.b.c.d:port".
// IMPORTANT: zero addresses return an empty string.  KHG's KlingonMenuListen
// scans all 16 ClientBeaconReceiver slots with "!= \"\""; returning
// "0.0.0.0:0" would create 16 phantom servers and selecting one would stall a
// pending connection for InitialConnectTimeout.
//
void AInternetLink::execIpAddrToString( FFrame& Stack, BYTE*& Result )
{
	guard(AInternetLink::execIpAddrToString);
	P_GET_STRUCT(FIpAddr,Arg);
	P_FINISH;

	if( Arg.Addr == 0 )
	{
		*(char*)Result = 0;
		return;
	}
	appSprintf
	(
		(char*)Result,
		"%i.%i.%i.%i:%i",
		(INT)((Arg.Addr>>24)&255),
		(INT)((Arg.Addr>>16)&255),
		(INT)((Arg.Addr>>8)&255),
		(INT)(Arg.Addr&255),
		(INT)Arg.Port
	);
	unguard;
}
AUTOREGISTER_INTRINSIC( AInternetLink, INDEX_NONE, execIpAddrToString );

//
// StringToIpAddr: optional convenience used by newer IpDrv scripts.
//
void AInternetLink::execStringToIpAddr( FFrame& Stack, BYTE*& Result )
{
	guard(AInternetLink::execStringToIpAddr);
	P_GET_STRING(Str);
	P_GET_STRUCT_REF(FIpAddr,Addr);
	P_FINISH;

	in_addr In;
	In.s_addr = inet_addr( Str ? Str : "" );
	if( In.s_addr == INADDR_NONE )
	{
		*(DWORD*)Result = 0;
		return;
	}
	Addr->Addr = ntohl( In.s_addr );
	Addr->Port = 0;
	*(DWORD*)Result = 1;
	unguard;
}
AUTOREGISTER_INTRINSIC( AInternetLink, INDEX_NONE, execStringToIpAddr );

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
