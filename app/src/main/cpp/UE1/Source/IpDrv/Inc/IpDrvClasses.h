/*===========================================================================
	IpDrvClasses.h: Native bindings for the KHG IpDrv.u script classes.

	KHG ships the 1998 UT-style IpDrv.u:
	    InternetLink (intrinsic) -> UdpLink (intrinsic) -> UdpBeacon ...
	The script package is the ABI contract.  These C++ classes are *function
	hosts* only: they deliberately have no data members and are NOT registered
	with IMPLEMENT_CLASS, so the engine keeps the script class objects (and
	their property layouts/defaults) and binds the FUNC_Intrinsic functions to
	the exported intA<Class>exec<Func> symbols below.  All socket state lives in
	the script properties (Socket/Port/...) or in the native side tables in
	InternetLink.cpp/UdpLink.cpp.
===========================================================================*/
#pragma pack (push,4)

#ifndef IPDRV_API
#ifdef IPDRV_EXPORTS
#define IPDRV_API DLL_EXPORT
#else
#define IPDRV_API DLL_IMPORT
#endif
#endif

#ifndef NAMES_ONLY
#define DECLARE_NAME(name) extern IPDRV_API FName IPDRV_##name;
#endif

DECLARE_NAME(Accepted)
DECLARE_NAME(Connected)
DECLARE_NAME(Closed)
DECLARE_NAME(Opened)
DECLARE_NAME(ReceivedBinary)
DECLARE_NAME(ReceivedText)
DECLARE_NAME(ReceivedLine)
DECLARE_NAME(Resolved)
DECLARE_NAME(ResolveFailed)

#ifndef NAMES_ONLY

// Native function hosts.  No members, no DECLARE_CLASS/IMPLEMENT_CLASS.
class IPDRV_API AInternetLink : public AInfo
{
public:
	void execParseURL( FFrame& Stack, BYTE*& Result );
	void execResolve( FFrame& Stack, BYTE*& Result );
	void execGetLastError( FFrame& Stack, BYTE*& Result );
	void execIpAddrToString( FFrame& Stack, BYTE*& Result );
	void execStringToIpAddr( FFrame& Stack, BYTE*& Result );
};

class IPDRV_API AUdpLink : public AInternetLink
{
public:
	void execBindPort( FFrame& Stack, BYTE*& Result );
	void execSendText( FFrame& Stack, BYTE*& Result );
	void execSendBinary( FFrame& Stack, BYTE*& Result );
	void execIpAddrToURL( FFrame& Stack, BYTE*& Result );
	void execParseNextQuery( FFrame& Stack, BYTE*& Result );
	void execValidate( FFrame& Stack, BYTE*& Result );
};

class IPDRV_API ATcpLink : public AInternetLink
{
public:
	void execBindPort( FFrame& Stack, BYTE*& Result );
	void execListen( FFrame& Stack, BYTE*& Result );
	void execOpen( FFrame& Stack, BYTE*& Result );
	void execClose( FFrame& Stack, BYTE*& Result );
	void execIsConnected( FFrame& Stack, BYTE*& Result );
	void execIsDataPending( FFrame& Stack, BYTE*& Result );
	void execSendText( FFrame& Stack, BYTE*& Result );
	void execSendBinary( FFrame& Stack, BYTE*& Result );
	void execReadText( FFrame& Stack, BYTE*& Result );
	void execReadBinary( FFrame& Stack, BYTE*& Result );
};

// Native helpers shared by the IpDrv sources.
INT KhgGetIntProp( UObject* Obj, const char* Name, INT Default=0 );
void KhgSetIntProp( UObject* Obj, const char* Name, INT Value );

#endif

#undef DECLARE_NAME
#pragma pack (pop)
