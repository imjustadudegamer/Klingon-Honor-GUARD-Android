/*=============================================================================
	UdpLink.cpp: Script-compatible UDP functions + native socket pump.

	KHG's IpDrv.u UdpLink is an intrinsic script class that inherits
	InternetLink.  We do not replace it (no IMPLEMENT_CLASS); the engine keeps
	the script class and binds the intrinsic functions to the intAUdpLinkexec*
	exports below.  This preserves the exact property layout that
	UdpBeacon/ClientBeaconReceiver were compiled against, and avoids the old
	DevReplace/DevKill class mismatch.
=============================================================================*/

#include "IpDrvPrivate.h"

#if defined(NDEBUG) && !defined(KHG_NET_DIAG)
#define KHGNET_INFO(...) ((void)0)
#else
#define KHGNET_INFO(...) debugf( NAME_Log, __VA_ARGS__ )
#endif
#define KHGNET_ERR(...) debugf( NAME_Log, __VA_ARGS__ )

/*-----------------------------------------------------------------------------
	Native state.
-----------------------------------------------------------------------------*/

struct FKhgUdpState
{
	UObject*	Actor;
	INT			Socket;
	DOUBLE		LastRecv;
};

static TArray<FKhgUdpState> GUdpStates;

static void KhgEnsureHooks()
{
	// UnGame.cpp calls these once per game tick.  Setting them here means a
	// script UdpLink works even though its native class is not instantiated.
	GNetTickHook            = &KhgIpDrvTick;
	GNetActorDestroyedHook  = &KhgIpDrvOnActorDestroyed;
}

static FKhgUdpState* KhgFindUdpState( UObject* Actor )
{
	for( INT i=0; i<GUdpStates.Num(); i++ )
		if( GUdpStates(i).Actor == Actor )
			return &GUdpStates(i);
	return NULL;
}

static FKhgUdpState* KhgEnsureUdpState( UObject* Actor )
{
	FKhgUdpState* S = KhgFindUdpState( Actor );
	if( S )
		return S;
	INT i = GUdpStates.AddZeroed();
	GUdpStates(i).Actor  = Actor;
	GUdpStates(i).Socket = 0;
	return &GUdpStates(i);
}

static void KhgCloseUdpState( UObject* Actor )
{
	for( INT i=0; i<GUdpStates.Num(); i++ )
	{
		if( GUdpStates(i).Actor == Actor )
		{
			if( GUdpStates(i).Socket > 0 )
				closesocket( GUdpStates(i).Socket );
			GUdpStates.Remove( i, 1 );
			return;
		}
	}
}

/*-----------------------------------------------------------------------------
	Mobile/desktop broadcast fan-out.

	255.255.255.255 is filtered by many Android Wi-Fi stacks and APs, and
	Wi-Fi AP isolation can block it entirely. Linux hosts benefit from the
	same directed-broadcast fan-out.  For a broadcast destination we
	send to the limited broadcast, every non-loopback interface's directed
	broadcast, and the interface's /24 broadcast.  This mirrors the proven
	UT99 Android LAN fix without changing the script-visible protocol.
-----------------------------------------------------------------------------*/

#if defined(PLATFORM_ANDROID) || defined(UNREAL_ANDROID) || defined(KHG_TARGET_LINUX)
static INT KhgSendOne( INT Socket, DWORD AddrHost, INT Port, const char* Data, INT Len )
{
	sockaddr_in To;
	appMemset( &To, 0, sizeof(To) );
	To.sin_family      = AF_INET;
	To.sin_port        = htons( (_WORD)Port );
	To.sin_addr.s_addr = htonl( AddrHost );
	return (INT)sendto( Socket, Data, Len, 0, (sockaddr*)&To, sizeof(To) );
}

static INT KhgSendBroadcast( INT Socket, INT Port, const char* Data, INT Len )
{
	DWORD Targets[384];
	INT Count = 0;
	#define KHG_ADD_TARGET( A ) \
		{ DWORD _a=(A); UBOOL _dup=0; for( INT _i=0; _i<Count; _i++ ) if( Targets[_i]==_a ) { _dup=1; break; } \
		  if( !_dup && Count<(INT)ARRAY_COUNT(Targets) ) Targets[Count++]=_a; }

	KHG_ADD_TARGET( 0xffffffffu );

	// Enumerate IPv4 interfaces with SIOCGIFCONF (portable to Android 23 and
	// Linux; getifaddrs is API 24+ on old Android).
	INT Probe = (INT)socket( AF_INET, SOCK_DGRAM, IPPROTO_UDP );
	if( Probe >= 0 )
	{
		char IfBuf[4096];
		appMemset( IfBuf, 0, sizeof(IfBuf) );
		struct ifconf IfConf;
		appMemset( &IfConf, 0, sizeof(IfConf) );
		IfConf.ifc_len = sizeof(IfBuf);
		IfConf.ifc_buf = IfBuf;
		if( ioctl( Probe, SIOCGIFCONF, &IfConf ) == 0 )
		{
			char* Ptr = IfBuf;
			char* End = IfBuf + IfConf.ifc_len;
			while( Ptr + sizeof(struct ifreq) <= End )
			{
				struct ifreq* Ifr = (struct ifreq*)Ptr;
				Ptr += sizeof(struct ifreq);
				if( Ifr->ifr_addr.sa_family != AF_INET )
					continue;

				struct ifreq FlagsReq;
				appMemset( &FlagsReq, 0, sizeof(FlagsReq) );
				appStrncpy( FlagsReq.ifr_name, Ifr->ifr_name, IFNAMSIZ-1 );
				if( ioctl( Probe, SIOCGIFFLAGS, &FlagsReq ) != 0 )
					continue;
				if( !(FlagsReq.ifr_flags & IFF_UP) || (FlagsReq.ifr_flags & IFF_LOOPBACK) )
					continue;

				DWORD Ip = ntohl( ((sockaddr_in*)&Ifr->ifr_addr)->sin_addr.s_addr );
				if( Ip == 0 || (Ip >> 24) == 127 )
					continue;

				DWORD Mask = 0xffffff00u;
				struct ifreq MaskReq;
				appMemset( &MaskReq, 0, sizeof(MaskReq) );
				appStrncpy( MaskReq.ifr_name, Ifr->ifr_name, IFNAMSIZ-1 );
				if( ioctl( Probe, SIOCGIFNETMASK, &MaskReq ) == 0 )
				{
					DWORD Candidate = ntohl( ((sockaddr_in*)&MaskReq.ifr_addr)->sin_addr.s_addr );
					if( Candidate != 0 )
						Mask = Candidate;
				}

				if( Mask != 0 )
					KHG_ADD_TARGET( Ip | (~Mask) );
				KHG_ADD_TARGET( (Ip & 0xffffff00u) | 0x000000ffu );
			}
		}
		closesocket( Probe );
	}

	INT Sent = 0;
	for( INT i=0; i<Count; i++ )
		if( KhgSendOne( Socket, Targets[i], Port, Data, Len ) >= 0 )
			Sent++;
	return Sent;
}
#else
static INT KhgSendBroadcast( INT Socket, INT Port, const char* Data, INT Len )
{
	sockaddr_in To;
	appMemset( &To, 0, sizeof(To) );
	To.sin_family      = AF_INET;
	To.sin_port        = htons( (_WORD)Port );
	To.sin_addr.s_addr = htonl( 0xffffffffu );
	return (INT)sendto( Socket, Data, Len, 0, (sockaddr*)&To, sizeof(To) );
}
#endif

/*-----------------------------------------------------------------------------
	Script events.
-----------------------------------------------------------------------------*/

// ClientBeaconReceiver (shipped in IpDrv.u) expects "<product> <port> <text>".
// Retail ServerBeacon sends "<product> <ip:port> <text>", which the script
// parses as port 192 (the first IP octet). Normalize either format before the
// script event so old/retail servers and the port-only UdpBeacon both work.
static void KhgNormalizeClientBeaconText( CHAR* Text, INT Size )
{
	if( !Text || Size <= 1 )
		return;
	CHAR Work[240];
	appStrncpy( Work, Text, ARRAY_COUNT(Work) - 1 );
	char* FirstSpace = appStrchr( Work, ' ' );
	if( !FirstSpace )
		return;
	char* Token = FirstSpace + 1;
	char* TokenEnd = appStrchr( Token, ' ' );
	char Saved = 0;
	if( TokenEnd )
	{
		Saved = *TokenEnd;
		*TokenEnd = 0;
	}
	char* Colon = strrchr( Token, ':' );
	const char* Port = NULL;
	if( Colon && Colon[1] )
		Port = Colon + 1;
	else if( appStrchr( Token, '/' ) || appStrchr( Token, '.' ) )
		Port = "7777";   // GetAddressURL on this build is ip/map, with no port
	else
	{
		if( TokenEnd ) *TokenEnd = Saved;
		return;          // already a numeric port
	}
	for( const char* P = Port; *P; ++P )
	{
		if( *P < '0' || *P > '9' )
		{
			if( TokenEnd ) *TokenEnd = Saved;
			return;
		}
	}
	if( TokenEnd ) *TokenEnd = Saved;
	CHAR Out[240];
	snprintf( Out, sizeof(Out), "%.*s%s%s",
		(INT)( Token - Work ), Work, Port, TokenEnd ? TokenEnd : "" );
	appStrncpy( Text, Out, Size - 1 );
	Text[Size - 1] = 0;
}

static void KhgFireReceivedText( UObject* Link, const FIpAddr& Addr, const char* Text )
{
	if( !Link )
		return;
	const UBOOL bClientBeacon = appStrstr( Link->GetClass()->GetName(), "ClientBeaconReceiver" ) != NULL;
	if( appStrstr( Link->GetClass()->GetName(), "Beacon" ) || bClientBeacon )
		debugf( NAME_Log, "[KHGNet] RecvText class=%s from=%u:%i payload='%s'",
			Link->GetClass()->GetName(), (DWORD)Addr.Addr, (INT)Addr.Port, Text ? Text : "" );
	struct { FIpAddr Addr; CHAR Text[240]; } Parms;
	Parms.Addr = Addr;
	appStrncpy( Parms.Text, Text ? Text : "", ARRAY_COUNT(Parms.Text) );
	if( bClientBeacon )
	{
		CHAR Before[240];
		appStrncpy( Before, Parms.Text, ARRAY_COUNT(Before) - 1 );
		KhgNormalizeClientBeaconText( Parms.Text, ARRAY_COUNT(Parms.Text) );
		if( appStrcmp( Before, Parms.Text ) != 0 )
			debugf( NAME_Log, "[KHGNet] normalized client beacon payload='%s'", Parms.Text );
	}
	UFunction* Fn = Link->FindFunction( IPDRV_ReceivedText );
	if( Fn )
		Link->ProcessEvent( Fn, &Parms );
}

static void KhgFireReceivedLine( UObject* Link, const FIpAddr& Addr, const char* Line )
{
	if( !Link )
		return;
	struct { FIpAddr Addr; CHAR Line[240]; } Parms;
	Parms.Addr = Addr;
	appStrncpy( Parms.Line, Line ? Line : "", ARRAY_COUNT(Parms.Line) );
	UFunction* Fn = Link->FindFunction( IPDRV_ReceivedLine );
	if( Fn )
		Link->ProcessEvent( Fn, &Parms );
}

static void KhgFireReceivedBinary( UObject* Link, const FIpAddr& Addr, INT Count, const BYTE* Data )
{
	if( !Link )
		return;
	struct { FIpAddr Addr; INT Count; BYTE B[240]; } Parms;
	Parms.Addr  = Addr;
	Parms.Count = Clamp( Count, 0, 240 );
	appMemset( Parms.B, 0, sizeof(Parms.B) );
	appMemcpy( Parms.B, Data, Parms.Count );
	UFunction* Fn = Link->FindFunction( IPDRV_ReceivedBinary );
	if( Fn )
		Link->ProcessEvent( Fn, &Parms );
}

/*-----------------------------------------------------------------------------
	Socket pump.
-----------------------------------------------------------------------------*/

static UClass* GKhgUdpLinkClass = NULL;

static UBOOL KhgIsUdpLink( UObject* Obj )
{
	if( !GKhgUdpLinkClass )
		GKhgUdpLinkClass = FindObject<UClass>( ANY_PACKAGE, "UdpLink" );
	return GKhgUdpLinkClass && Obj && Obj->IsA( GKhgUdpLinkClass );
}

void KhgIpDrvTick()
{
	// Reclaim abandoned requests whose DNS thread has finished.
	KhgSweepResolves();

	// Harvest resolver results first.
	TArray<AActor*> Links;
	for( TObjectIterator<AActor> It; It; ++It )
	{
		AActor* A = *It;
		if( A && A->IsValid() && KhgIsUdpLink(A) )
			Links.AddItem( A );
	}

	for( INT i=0; i<Links.Num(); i++ )
	{
		AActor* A = Links(i);
		if( !A->IsValid() )
			continue;

		INT Handle = KhgGetIntProp( A, "PrivateResolveInfo", 0 );
		if( Handle )
		{
			FResolveInfo* Info = KhgGetResolve( Handle );
			if( Info && Info->ThreadId == 0 )
			{
				if( !Info->Orphaned )
				{
					if( *Info->Error )
						KhgFireResolveFailed( A );
					else
						KhgFireResolved( A, ntohl( Info->Addr.s_addr ) );
				}
				KhgSetIntProp( A, "PrivateResolveInfo", 0 );
				KhgFreeResolve( Handle );
			}
		}

		INT Fd = KhgGetIntProp( A, "Socket", 0 );
		if( Fd <= 0 )
			continue;

		for( INT Packet=0; Packet<64; Packet++ )
		{
			char Buffer[1024];
			sockaddr_in From;
			socklen_t FromSize = sizeof(From);
			INT Size = (INT)recvfrom( Fd, Buffer, sizeof(Buffer)-1, 0, (sockaddr*)&From, &FromSize );
			if( Size < 0 )
				break;
			if( Size == 0 )
				continue;

			FIpAddr Addr;
			Addr.Addr = ntohl( From.sin_addr.s_addr );
			Addr.Port = ntohs( From.sin_port );

			BYTE Mode = KhgGetByteProp( A, "LinkMode", 0 );
			if( Mode == 1 )
			{
				// Line mode: strip one trailing CR/LF pair.
				while( Size>0 && (Buffer[Size-1]=='\n' || Buffer[Size-1]=='\r') )
					Size--;
				Buffer[Size] = 0;
				KhgFireReceivedLine( A, Addr, Buffer );
			}
			else if( Mode == 2 )
			{
				KhgFireReceivedBinary( A, Addr, Size, (const BYTE*)Buffer );
			}
			else
			{
				Buffer[Size] = 0;
				KhgFireReceivedText( A, Addr, Buffer );
			}
		}
	}
}

void KhgIpDrvOnActorDestroyed( AActor* Actor )
{
	if( Actor && KhgIsUdpLink(Actor) )
	{
		INT Handle = KhgGetIntProp( Actor, "PrivateResolveInfo", 0 );
		if( Handle )
		{
			KhgSetIntProp( Actor, "PrivateResolveInfo", 0 );
			// Mark orphaned if the DNS thread is still running; the tick sweeper
			// frees it only after ThreadId reaches 0.
			KhgAbandonResolve( Handle );
		}
		KhgCloseUdpState( Actor );
		KhgSetIntProp( Actor, "Socket", 0 );
	}
}

/*-----------------------------------------------------------------------------
	AUdpLink natives.
-----------------------------------------------------------------------------*/

//
// BindPort(optional int Port, optional bool bUseNextAvailable) -> bool
// On success also stores the actual port in the script Port property.
//
void AUdpLink::execBindPort( FFrame& Stack, BYTE*& Result )
{
	guard(AUdpLink::execBindPort);
	P_GET_INT_OPT(InPort,0);
	P_GET_UBOOL_OPT(bUseNextAvailable,0);
	P_FINISH;
	KhgEnsureHooks();

	if( !GInitialized )
	{
		UClass* Drv = FindObject<UClass>( ANY_PACKAGE, "TcpNetDriver" );
		(void)Drv;
		InitSockets( NULL );
	}

	INT Existing = KhgGetIntProp( this, "Socket", 0 );
	if( Existing > 0 )
	{
		*(DWORD*)Result = 1;
		return;
	}

	INT Fd = (INT)socket( AF_INET, SOCK_DGRAM, IPPROTO_UDP );
	if( Fd < 0 )
	{
		KHGNET_ERR( "[KHGNet] BindPort: socket failed (%s)", SocketError() );
		*(DWORD*)Result = 0;
		return;
	}

	INT One = 1;
	setsockopt( Fd, SOL_SOCKET, SO_BROADCAST, (char*)&One, sizeof(One) );

	// Try the requested port (or 0 = ephemeral); bUseNextAvailable walks 20
	// ports, matching UT99's bindnextport behavior and the KHG IpServer script.
	INT BoundPort = 0;
	INT FirstPort = InPort;
	INT Tries     = bUseNextAvailable ? 20 : 1;
	for( INT t=0; t<Tries; t++ )
	{
		sockaddr_in Addr;
		appMemset( &Addr, 0, sizeof(Addr) );
		Addr.sin_family      = AF_INET;
		Addr.sin_addr.s_addr = INADDR_ANY;
		Addr.sin_port        = htons( (_WORD)(FirstPort ? FirstPort+t : 0) );
		if( bind( Fd, (sockaddr*)&Addr, sizeof(Addr) ) == 0 )
		{
			socklen_t Len = sizeof(Addr);
			getsockname( Fd, (sockaddr*)&Addr, &Len );
			BoundPort = ntohs( Addr.sin_port );
			break;
		}
	}

	if( !BoundPort )
	{
		KHGNET_ERR( "[KHGNet] BindPort: bind %i failed (%s)", InPort, SocketError() );
		closesocket( Fd );
		*(DWORD*)Result = 0;
		return;
	}

	// Non-blocking.
	INT Flags = fcntl( Fd, F_GETFL, 0 );
	if( Flags >= 0 )
		fcntl( Fd, F_SETFL, Flags | O_NONBLOCK );

	KhgSetIntProp( this, "Socket", Fd );
	KhgSetIntProp( this, "Port", BoundPort );
	if( KhgGetIntProp( this, "BroadcastAddr", 0 ) == 0 )
		KhgSetIntProp( this, "BroadcastAddr", (INT)0xffffffffu );
	if( KhgGetByteProp( this, "LinkMode", 0 ) > 2 )
		KhgSetByteProp( this, "LinkMode", 0 );

	FKhgUdpState* S = KhgEnsureUdpState( this );
	S->Socket = Fd;

	KHGNET_INFO( "[KHGNet] BindPort requested=%i bound=%i next=%i class=%s", InPort, BoundPort, (INT)bUseNextAvailable, GetClass()->GetName() );
	*(DWORD*)Result = 1;
	unguard;
}
AUTOREGISTER_INTRINSIC( AUdpLink, INDEX_NONE, execBindPort );

//
// SendText(IpAddr Addr, string[240] Str) -> bool
//
void AUdpLink::execSendText( FFrame& Stack, BYTE*& Result )
{
	guard(AUdpLink::execSendText);
	P_GET_STRUCT(FIpAddr,Addr);
	P_GET_STRING(Str);
	P_FINISH;

	INT Fd = KhgGetIntProp( this, "Socket", 0 );
	if( Fd <= 0 || !Str )
	{
		*(DWORD*)Result = 0;
		return;
	}

	// Instrument the LAN beacon wire format on both Android and Linux. This is
	// intentionally unconditional: discovery failures need the actual payload.
	CHAR OutPayload[240];
	const char* Payload = Str;
	if( !appStricmp( GetClass()->GetName(), "UdpBeacon" ) )
	{
		appStrncpy( OutPayload, Str, ARRAY_COUNT(OutPayload) - 1 );
		KhgNormalizeClientBeaconText( OutPayload, ARRAY_COUNT(OutPayload) );
		Payload = OutPayload;
	}
	if( appStrstr( GetClass()->GetName(), "Beacon" ) || appStrstr( GetClass()->GetName(), "ClientBeacon" ) )
		debugf( NAME_Log, "[KHGNet] SendText class=%s to=%u:%i payload='%s'",
			GetClass()->GetName(), (DWORD)Addr.Addr, (INT)Addr.Port, Payload );

	INT Len = appStrlen( Payload );
	if( Len <= 0 || Addr.Port == 0 )
	{
		*(DWORD*)Result = 0;
		return;
	}

	INT Sent;
	if( Addr.Addr == 0xffffffffu )
		Sent = KhgSendBroadcast( Fd, (INT)Addr.Port, Payload, Len );
	else
	{
		sockaddr_in To;
		appMemset( &To, 0, sizeof(To) );
		To.sin_family      = AF_INET;
		To.sin_port        = htons( (_WORD)Addr.Port );
		To.sin_addr.s_addr = htonl( Addr.Addr );
		Sent = (INT)sendto( Fd, Payload, Len, 0, (sockaddr*)&To, sizeof(To) );
	}

	if( Sent < 0 )
	{
		KHGNET_ERR( "[KHGNet] SendText to %u:%i failed (%s)", Addr.Addr, (INT)Addr.Port, SocketError() );
		*(DWORD*)Result = 0;
	}
	else
	{
		*(DWORD*)Result = 1;
	}
	unguard;
}
AUTOREGISTER_INTRINSIC( AUdpLink, INDEX_NONE, execSendText );

//
// SendBinary(IpAddr Addr, int Count, byte B[240]) -> bool
//
void AUdpLink::execSendBinary( FFrame& Stack, BYTE*& Result )
{
	guard(AUdpLink::execSendBinary);
	P_GET_STRUCT(FIpAddr,Addr);
	P_GET_INT(Count);
	struct FByte240 { BYTE B[240]; };
	P_GET_STRUCT(FByte240,Data);
	P_FINISH;

	INT Fd = KhgGetIntProp( this, "Socket", 0 );
	if( Fd <= 0 || Count <= 0 || Addr.Port == 0 )
	{
		*(DWORD*)Result = 0;
		return;
	}
	Count = Clamp( Count, 0, 240 );

	sockaddr_in To;
	appMemset( &To, 0, sizeof(To) );
	To.sin_family      = AF_INET;
	To.sin_port        = htons( (_WORD)Addr.Port );
	To.sin_addr.s_addr = htonl( Addr.Addr );
	INT Sent = (INT)sendto( Fd, (char*)Data.B, Count, 0, (sockaddr*)&To, sizeof(To) );
	*(DWORD*)Result = (Sent >= 0);
	unguard;
}
AUTOREGISTER_INTRINSIC( AUdpLink, INDEX_NONE, execSendBinary );

//
// IpAddrToURL(IpAddr Addr) -> string
//
void AUdpLink::execIpAddrToURL( FFrame& Stack, BYTE*& Result )
{
	guard(AUdpLink::execIpAddrToURL);
	P_GET_STRUCT(FIpAddr,Addr);
	P_FINISH;

	if( Addr.Addr == 0 )
	{
		*(char*)Result = 0;
		return;
	}
	appSprintf
	(
		(char*)Result,
		"%i.%i.%i.%i:%i",
		(INT)((Addr.Addr>>24)&255),
		(INT)((Addr.Addr>>16)&255),
		(INT)((Addr.Addr>>8)&255),
		(INT)(Addr.Addr&255),
		(INT)Addr.Port
	);
	unguard;
}
AUTOREGISTER_INTRINSIC( AUdpLink, INDEX_NONE, execIpAddrToURL );

//
// ParseNextQuery: split a GameSpy "\key\value\..." string.
//
void AUdpLink::execParseNextQuery( FFrame& Stack, BYTE*& Result )
{
	guard(AUdpLink::execParseNextQuery);
	P_GET_STRING(Text);
	P_GET_STRING_REF(QueryType);
	P_GET_STRING_REF(QueryValue);
	P_GET_STRING_REF(QueryRest);
	P_GET_STRING_REF(FinalPacket);
	P_FINISH;

	*QueryType = 0;
	*QueryValue = 0;
	*QueryRest = 0;
	*FinalPacket = 0;
	*(DWORD*)Result = 0;

	if( !Text || Text[0] != '\\' )
		return;

	const char* TypeStart = Text+1;
	const char* TypeEnd   = appStrchr( TypeStart, '\\' );
	if( !TypeEnd )
		return;

	INT TypeLen = (INT)(TypeEnd-TypeStart);
	if( TypeLen <= 0 || TypeLen >= 240 )
		return;
	appStrncpy( QueryType, TypeStart, TypeLen+1 );

	const char* Rest = TypeEnd+1;
	const char* ValueEnd = appStrchr( Rest, '\\' );
	if( !ValueEnd )
	{
		appStrncpy( QueryValue, Rest, 240 );
		appStrncpy( FinalPacket, "final", 32 );
		*(DWORD*)Result = 1;
		return;
	}

	INT ValueLen = (INT)(ValueEnd-Rest);
	if( ValueLen > 0 )
		appStrncpy( QueryValue, Rest, Min(ValueLen+1,240) );

	const char* Tail = ValueEnd;
	if( *Tail == '\\' )
		Tail++;
	appStrncpy( QueryRest, Tail, 240 );
	if( !*QueryRest )
		appStrncpy( FinalPacket, "final", 32 );

	*(DWORD*)Result = 1;
	unguard;
}
AUTOREGISTER_INTRINSIC( AUdpLink, INDEX_NONE, execParseNextQuery );

//
// Validate(string[128]) -> string[128].
// KHG's IpServer uses this for GameSpy validation.  The master/uplink path is
// optional in this port; return a deterministic, non-empty token so scripts
// do not treat the response as a missing native.  (No secret is stored here.)
//
void AUdpLink::execValidate( FFrame& Stack, BYTE*& Result )
{
	guard(AUdpLink::execValidate);
	P_GET_STRING(ValidationString);
	P_FINISH;

	if( !ValidationString || !*ValidationString )
	{
		*(char*)Result = 0;
		return;
	}

	// Small, stable FNV-1a token.  It is not a security boundary; it exists so
	// the GameSpy-shaped query scripts get a well-formed response.
	DWORD Hash = 2166136261u;
	for( const char* p=ValidationString; *p; p++ )
	{
		Hash ^= (BYTE)*p;
		Hash *= 16777619u;
	}
	appSprintf( (char*)Result, "%08x", Hash );
	unguard;
}
AUTOREGISTER_INTRINSIC( AUdpLink, INDEX_NONE, execValidate );

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
