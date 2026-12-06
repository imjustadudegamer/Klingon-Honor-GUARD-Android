/*=============================================================================
	TcpLink.cpp: Script-compatible TCP functions for KHG IpDrv.u.

	Used by optional master/HTTP paths.  The class is not replaced; all state
	lives in the script properties (Socket, Port, RemoteSocket, LinkState,
	RemoteAddr, DataPending) so the compiled UdpLink/InternetLink layout is
	never disturbed.
=============================================================================*/

#include "IpDrvPrivate.h"

static UBOOL KhgTcpValid( INT Fd )
{
	return Fd > 0;
}

static void KhgTcpFire( UObject* Link, FName EventName )
{
	if( !Link )
		return;
	UFunction* Fn = Link->FindFunction( EventName );
	if( Fn )
		Link->ProcessEvent( Fn, NULL );
}

static void KhgTcpSetState( UObject* Link, BYTE State )
{
	KhgSetByteProp( Link, "LinkState", State );
}

//
// BindPort(optional int Port, optional bool bUseNextAvailable) -> bool
//
void ATcpLink::execBindPort( FFrame& Stack, BYTE*& Result )
{
	guard(ATcpLink::execBindPort);
	P_GET_INT_OPT(InPort,0);
	P_GET_UBOOL_OPT(bUseNextAvailable,0);
	P_FINISH;

	INT Existing = KhgGetIntProp( this, "Socket", 0 );
	if( Existing > 0 )
	{
		*(DWORD*)Result = 1;
		return;
	}

	INT Fd = (INT)socket( AF_INET, SOCK_STREAM, IPPROTO_TCP );
	if( Fd < 0 )
	{
		*(DWORD*)Result = 0;
		return;
	}
	INT One = 1;
	setsockopt( Fd, SOL_SOCKET, SO_REUSEADDR, (char*)&One, sizeof(One) );

	INT BoundPort = 0;
	INT Tries = bUseNextAvailable ? 20 : 1;
	for( INT t=0; t<Tries; t++ )
	{
		sockaddr_in Addr;
		appMemset( &Addr, 0, sizeof(Addr) );
		Addr.sin_family      = AF_INET;
		Addr.sin_addr.s_addr = INADDR_ANY;
		Addr.sin_port        = htons( (_WORD)(InPort ? InPort+t : 0) );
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
		closesocket( Fd );
		*(DWORD*)Result = 0;
		return;
	}

	INT Flags = fcntl( Fd, F_GETFL, 0 );
	if( Flags >= 0 )
		fcntl( Fd, F_SETFL, Flags | O_NONBLOCK );

	KhgSetIntProp( this, "Socket", Fd );
	KhgSetIntProp( this, "Port", BoundPort );
	KhgTcpSetState( this, 1 ); // STATE_Ready
	*(DWORD*)Result = 1;
	unguard;
}
AUTOREGISTER_INTRINSIC( ATcpLink, INDEX_NONE, execBindPort );

//
// Listen() -> bool
//
void ATcpLink::execListen( FFrame& Stack, BYTE*& Result )
{
	guard(ATcpLink::execListen);
	P_FINISH;
	INT Fd = KhgGetIntProp( this, "Socket", 0 );
	if( !KhgTcpValid(Fd) || listen( Fd, 5 ) != 0 )
	{
		*(DWORD*)Result = 0;
		return;
	}
	KhgTcpSetState( this, 2 ); // STATE_Listening
	*(DWORD*)Result = 1;
	unguard;
}
AUTOREGISTER_INTRINSIC( ATcpLink, INDEX_NONE, execListen );

//
// Open(IpAddr Addr) -> bool
//
void ATcpLink::execOpen( FFrame& Stack, BYTE*& Result )
{
	guard(ATcpLink::execOpen);
	P_GET_STRUCT(FIpAddr,Addr);
	P_FINISH;

	INT Fd = (INT)socket( AF_INET, SOCK_STREAM, IPPROTO_TCP );
	if( Fd < 0 || Addr.Port == 0 )
	{
		*(DWORD*)Result = 0;
		return;
	}

	sockaddr_in To;
	appMemset( &To, 0, sizeof(To) );
	To.sin_family      = AF_INET;
	To.sin_port        = htons( (_WORD)Addr.Port );
	To.sin_addr.s_addr = htonl( Addr.Addr );

	INT Flags = fcntl( Fd, F_GETFL, 0 );
	if( Flags >= 0 )
		fcntl( Fd, F_SETFL, Flags | O_NONBLOCK );

	INT rc = connect( Fd, (sockaddr*)&To, sizeof(To) );
	if( rc != 0 && errno != EINPROGRESS )
	{
		closesocket( Fd );
		*(DWORD*)Result = 0;
		return;
	}

	KhgSetIntProp( this, "Socket", Fd );
	KhgSetIntProp( this, "RemoteSocket", Fd );
	KhgSetIntProp( this, "RemoteAddr", (INT)Addr.Addr ); // best-effort; script struct is native-sized
	KhgTcpSetState( this, 3 ); // STATE_Connecting

	if( rc == 0 )
	{
		KhgTcpSetState( this, 4 ); // STATE_Connected
		KhgTcpFire( this, IPDRV_Opened );
	}
	*(DWORD*)Result = 1;
	unguard;
}
AUTOREGISTER_INTRINSIC( ATcpLink, INDEX_NONE, execOpen );

//
// Close() -> bool
//
void ATcpLink::execClose( FFrame& Stack, BYTE*& Result )
{
	guard(ATcpLink::execClose);
	P_FINISH;

	INT Fd = KhgGetIntProp( this, "Socket", 0 );
	INT Remote = KhgGetIntProp( this, "RemoteSocket", 0 );
	if( Remote > 0 && Remote != Fd )
		closesocket( Remote );
	if( Fd > 0 )
		closesocket( Fd );
	KhgSetIntProp( this, "Socket", 0 );
	KhgSetIntProp( this, "RemoteSocket", 0 );
	KhgTcpSetState( this, 0 );
	KhgTcpFire( this, IPDRV_Closed );
	*(DWORD*)Result = 1;
	unguard;
}
AUTOREGISTER_INTRINSIC( ATcpLink, INDEX_NONE, execClose );

//
// IsConnected() -> bool
//
void ATcpLink::execIsConnected( FFrame& Stack, BYTE*& Result )
{
	guard(ATcpLink::execIsConnected);
	P_FINISH;
	INT Fd = KhgGetIntProp( this, "RemoteSocket", 0 );
	if( Fd <= 0 )
	{
		*(DWORD*)Result = 0;
		return;
	}
	sockaddr_in Peer;
	socklen_t Len = sizeof(Peer);
	*(DWORD*)Result = (getpeername( Fd, (sockaddr*)&Peer, &Len ) == 0);
	unguard;
}
AUTOREGISTER_INTRINSIC( ATcpLink, INDEX_NONE, execIsConnected );

//
// IsDataPending() -> bool
//
void ATcpLink::execIsDataPending( FFrame& Stack, BYTE*& Result )
{
	guard(ATcpLink::execIsDataPending);
	P_FINISH;
	INT Fd = KhgGetIntProp( this, "RemoteSocket", 0 );
	if( Fd <= 0 )
	{
		*(DWORD*)Result = 0;
		return;
	}
	fd_set Set;
	FD_ZERO( &Set );
	FD_SET( Fd, &Set );
	timeval Tv;
	Tv.tv_sec = 0;
	Tv.tv_usec = 0;
	*(DWORD*)Result = (select( Fd+1, &Set, NULL, NULL, &Tv ) > 0);
	unguard;
}
AUTOREGISTER_INTRINSIC( ATcpLink, INDEX_NONE, execIsDataPending );

//
// SendText(string[240]) -> int
//
void ATcpLink::execSendText( FFrame& Stack, BYTE*& Result )
{
	guard(ATcpLink::execSendText);
	P_GET_STRING(Str);
	P_FINISH;
	INT Fd = KhgGetIntProp( this, "RemoteSocket", 0 );
	if( Fd <= 0 || !Str )
	{
		*(INT*)Result = -1;
		return;
	}
	INT Len = appStrlen( Str );
	*(INT*)Result = (INT)send( Fd, Str, Len, 0 );
	unguard;
}
AUTOREGISTER_INTRINSIC( ATcpLink, INDEX_NONE, execSendText );

//
// SendBinary(byte B[240]) -> int
//
void ATcpLink::execSendBinary( FFrame& Stack, BYTE*& Result )
{
	guard(ATcpLink::execSendBinary);
	struct FByte240 { BYTE B[240]; };
	P_GET_STRUCT(FByte240,Data);
	P_FINISH;
	INT Fd = KhgGetIntProp( this, "RemoteSocket", 0 );
	if( Fd <= 0 )
	{
		*(INT*)Result = -1;
		return;
	}
	*(INT*)Result = (INT)send( Fd, (char*)Data.B, 240, 0 );
	unguard;
}
AUTOREGISTER_INTRINSIC( ATcpLink, INDEX_NONE, execSendBinary );

//
// ReadText(out string[240]) -> int
//
void ATcpLink::execReadText( FFrame& Stack, BYTE*& Result )
{
	guard(ATcpLink::execReadText);
	P_GET_STRING_REF(Str);
	P_FINISH;
	INT Fd = KhgGetIntProp( this, "RemoteSocket", 0 );
	if( Fd <= 0 )
	{
		*(INT*)Result = -1;
		return;
	}
	INT Got = (INT)recv( Fd, Str, 239, 0 );
	if( Got > 0 )
		Str[Got] = 0;
	*(INT*)Result = Got;
	unguard;
}
AUTOREGISTER_INTRINSIC( ATcpLink, INDEX_NONE, execReadText );

//
// ReadBinary(out byte B[240]) -> int
//
void ATcpLink::execReadBinary( FFrame& Stack, BYTE*& Result )
{
	guard(ATcpLink::execReadBinary);
	struct FByte240 { BYTE B[240]; };
	P_GET_STRUCT_REF(FByte240,Data);
	P_FINISH;
	INT Fd = KhgGetIntProp( this, "RemoteSocket", 0 );
	if( Fd <= 0 )
	{
		*(INT*)Result = -1;
		return;
	}
	*(INT*)Result = (INT)recv( Fd, (char*)Data->B, 240, 0 );
	unguard;
}
AUTOREGISTER_INTRINSIC( ATcpLink, INDEX_NONE, execReadBinary );

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
