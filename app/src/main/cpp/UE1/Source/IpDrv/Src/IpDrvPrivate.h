/*=============================================================================
	IpDrvPrivate.h: Unreal TCP/IP driver.
	Copyright 1997 Epic MegaGames, Inc. This software is a trade secret.

Revision history:
	* Created by Tim Sweeney.
=============================================================================*/

#ifdef PLATFORM_MSVC
#pragma warning( disable : 4201 )
#endif

#ifdef PLATFORM_WIN32
#include <windows.h>
#include <winsock.h>
#else
#include <unistd.h>
#include <arpa/inet.h>
#ifndef PLATFORM_PSVITA
#include <net/if.h>
#include <sys/ioctl.h>
#endif
#include <netdb.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#endif

#include <stdlib.h>
#include <string.h>

#include "Engine.h"
#include "UnNet.h"
#include "UnSocket.h"

/*-----------------------------------------------------------------------------
	Definitions.
-----------------------------------------------------------------------------*/

struct FIpAddr
{
	DWORD Addr;
	DWORD Port;
};

//
// Non-blocking DNS resolve request.  The DWORD ThreadId is set to 1 while the
// thread is running and cleared to 0 when Addr/Error are valid.  This is
// deliberately kept POD and allocated from the native side table; the script
// PrivateResolveInfo property stores index+1, never a raw pointer (32-bit
// script property on a 64-bit process).
//
struct FResolveInfo
{
	in_addr Addr;
	volatile DWORD ThreadId;
	volatile DWORD Orphaned;   // actor destroyed/cancelled while the thread was running
	char    HostName[256];
	char    Error[256];

	FResolveInfo( const char* InHostName )
	:	ThreadId( 1 )
	,	Orphaned( 0 )
	{
		appMemset( &Addr, 0, sizeof(Addr) );
		appStrcpy( HostName, InHostName );
		*Error = 0;
	}
};

extern UBOOL GInitialized;

// Implemented in IpDrv.cpp.
void* ResolveThreadEntry( void* Arg );

// Implemented in InternetLink.cpp.
UProperty* KhgFindProp( UObject* Obj, const char* Name );
BYTE KhgGetByteProp( UObject* Obj, const char* Name, BYTE Default=0 );
void KhgSetByteProp( UObject* Obj, const char* Name, BYTE Value );
FResolveInfo* KhgGetResolve( INT Handle );
void KhgFreeResolve( INT Handle );
void KhgAbandonResolve( INT Handle );
void KhgSweepResolves();
void KhgFireResolved( UObject* Link, DWORD Addr );
void KhgFireResolveFailed( UObject* Link );

// The native socket pump, called once per game tick from UnGame.cpp.
void KhgIpDrvTick();
void KhgIpDrvOnActorDestroyed( AActor* Actor );

/*-----------------------------------------------------------------------------
	Public includes.
-----------------------------------------------------------------------------*/

#include "IpDrvClasses.h"

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
