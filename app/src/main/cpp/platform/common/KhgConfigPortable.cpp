/*=============================================================================
	KhgConfigPortable.cpp: Linux-side repair of a copied Android/retail ini.

	Only platform-neutral and port-fixed rows are touched. Existing values,
	comments, unknown rows and line endings are otherwise preserved.
=============================================================================*/
#include "KhgConfigPortable.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string>
#include <vector>

static std::string KhgTrim(const std::string& S)
{
	size_t A = 0, B = S.size();
	while (A < B && (S[A] == ' ' || S[A] == '\t' || S[A] == '\r')) ++A;
	while (B > A && (S[B - 1] == ' ' || S[B - 1] == '\t' || S[B - 1] == '\r')) --B;
	return S.substr(A, B - A);
}

static bool KhgIsHeader(const std::string& L)
{
	std::string T = KhgTrim(L);
	return T.size() >= 2 && T[0] == '[' && T[T.size() - 1] == ']';
}

static bool KhgIsSection(const std::string& L, const char* Section)
{
	std::string T = KhgTrim(L);
	if (T.size() < 2 || T[0] != '[' || T[T.size() - 1] != ']') return false;
	T = KhgTrim(T.substr(1, T.size() - 2));
	return strcasecmp(T.c_str(), Section) == 0;
}

static bool KhgKeyLine(const std::string& L, const char* Key, std::string* Value)
{
	std::string T = KhgTrim(L);
	size_t Eq = T.find('=');
	if (Eq == std::string::npos) return false;
	std::string K = KhgTrim(T.substr(0, Eq));
	if (strcasecmp(K.c_str(), Key) != 0) return false;
	if (Value) *Value = KhgTrim(T.substr(Eq + 1));
	return true;
}

static bool KhgGet(const std::string& Text, const char* Section, const char* Key, std::string* Value)
{
	size_t Pos = 0;
	bool In = false;
	while (Pos <= Text.size())
	{
		size_t End = Text.find('\n', Pos);
		if (End == std::string::npos) End = Text.size();
		std::string L = Text.substr(Pos, End - Pos);
		if (KhgIsHeader(L))
			In = KhgIsSection(L, Section);
		else if (In && KhgKeyLine(L, Key, Value))
			return true;
		if (End == Text.size()) break;
		Pos = End + 1;
	}
	return false;
}

static void KhgSet(std::string& Text, const char* Section, const char* Key, const char* Value)
{
	size_t Pos = 0, Header = std::string::npos, Insert = std::string::npos;
	bool In = false;
	while (Pos <= Text.size())
	{
		size_t End = Text.find('\n', Pos);
		if (End == std::string::npos) End = Text.size();
		std::string L = Text.substr(Pos, End - Pos);
		if (KhgIsHeader(L))
		{
			if (In && Insert == std::string::npos) Insert = Pos;
			In = KhgIsSection(L, Section);
			if (In) Header = Pos;
		}
		else if (In)
		{
			std::string Dummy;
			if (KhgKeyLine(L, Key, &Dummy))
			{
				std::string Eol = (End > Pos && Text[End - 1] == '\r') ? "\r\n" : "\n";
				std::string New = std::string(Key) + "=" + Value + Eol;
				Text.replace(Pos, End - Pos, New);
				return;
			}
			Insert = End + (End < Text.size() ? 1 : 0);
		}
		if (End == Text.size()) break;
		Pos = End + 1;
	}

	std::string Eol = "\n";
	std::string Add = std::string(Key) + "=" + Value + Eol;
	if (Header != std::string::npos)
	{
		if (Insert == std::string::npos) Insert = Text.size();
		if (Insert > 0 && Text[Insert - 1] != '\n') Add = Eol + Add;
		Text.insert(Insert, Add);
	}
	else
	{
		if (!Text.empty() && Text[Text.size() - 1] != '\n') Text += Eol;
		if (!Text.empty()) Text += Eol;
		Text += std::string("[") + Section + "]" + Eol;
		Text += Add;
	}
}

static void KhgSetIfAbsent(std::string& Text, const char* Section, const char* Key, const char* Value)
{
	std::string Dummy;
	if (!KhgGet(Text, Section, Key, &Dummy))
		KhgSet(Text, Section, Key, Value);
}

static void KhgForce(std::string& Text, const char* Section, const char* Key, const char* Value)
{
	std::string Cur;
	if (!KhgGet(Text, Section, Key, &Cur) || Cur != Value)
		KhgSet(Text, Section, Key, Value);
}

static bool KhgEnsureServerActor(std::string& Text, const char* Actor)
{
	/* Migrate the retail ServerBeacon class to the base UdpBeacon. ServerBeacon
	   broadcasts the full "ip:port" URL, but the stock ClientBeaconReceiver
	   parses the first token after the product as a port (so "192.168..." becomes
	   port 192). UdpBeacon sends the port-only payload the client expects. */
	if (strcmp(Actor, "IpDrv.UdpBeacon") == 0)
	{
		for (int i = 0; i < 16; ++i)
		{
			char Key[32];
			snprintf(Key, sizeof(Key), "ServerActors[%d]", i);
			std::string V;
			if (KhgGet(Text, "Engine.GameEngine", Key, &V) &&
			    strcasecmp(V.c_str(), "IpDrv.ServerBeacon") == 0)
				KhgSet(Text, "Engine.GameEngine", Key, Actor);
		}
	}
	for (int i = 0; i < 16; ++i)
	{
		char Key[32];
		snprintf(Key, sizeof(Key), "ServerActors[%d]", i);
		std::string V;
		if (KhgGet(Text, "Engine.GameEngine", Key, &V) && strcasecmp(V.c_str(), Actor) == 0)
			return true;
	}
	for (int i = 0; i < 16; ++i)
	{
		char Key[32];
		snprintf(Key, sizeof(Key), "ServerActors[%d]", i);
		std::string V;
		if (!KhgGet(Text, "Engine.GameEngine", Key, &V) || V.empty())
		{
			KhgSet(Text, "Engine.GameEngine", Key, Actor);
			return true;
		}
	}
	return false;
}

static bool KhgRead(const char* Path, std::string* Out)
{
	FILE* F = fopen(Path, "rb");
	if (!F) return false;
	char Buf[8192];
	size_t N;
	Out->clear();
	while ((N = fread(Buf, 1, sizeof(Buf), F)) > 0) Out->append(Buf, N);
	fclose(F);
	return true;
}

static bool KhgWriteAtomic(const char* Path, const std::string& Data)
{
	std::string Tmp = std::string(Path) + ".tmp";
	std::string Bak = std::string(Path) + ".bak";
	FILE* F = fopen(Tmp.c_str(), "wb");
	if (!F) return false;
	bool Ok = fwrite(Data.data(), 1, Data.size(), F) == Data.size();
	if (Ok && fflush(F) != 0) Ok = false;
	if (Ok && fsync(fileno(F)) != 0) Ok = false;
	if (fclose(F) != 0) Ok = false;
	if (!Ok) { unlink(Tmp.c_str()); return false; }

	if (access(Path, F_OK) == 0)
	{
		FILE* In = fopen(Path, "rb");
		FILE* Out = fopen(Bak.c_str(), "wb");
		if (In && Out)
		{
			char Buf[8192];
			size_t N;
			while ((N = fread(Buf, 1, sizeof(Buf), In)) > 0) fwrite(Buf, 1, N, Out);
		}
		if (In) fclose(In);
		if (Out) fclose(Out);
	}
	if (rename(Tmp.c_str(), Path) != 0) { unlink(Tmp.c_str()); return false; }
	return true;
}

int KhgConfigRepairFile(const char* Path, char* Err, int ErrSize)
{
	if (Err && ErrSize > 0) Err[0] = 0;
	std::string Text;
	if (!KhgRead(Path, &Text))
	{
		if (Err) snprintf(Err, ErrSize, "cannot read %s", Path ? Path : "(null)");
		return 0;
	}
	const std::string Original = Text;

	/* Core paths stay portable; runtime resolves them against the user root. */
	KhgForce(Text, "Core.System", "SavePath", "../Save");
	KhgForce(Text, "Core.System", "CachePath", "../Cache");
	KhgSetIfAbsent(Text, "Core.System", "PurgeCacheDays", "30");
	KhgSetIfAbsent(Text, "Core.System", "CacheExt", ".uxx");
	KhgSetIfAbsent(Text, "Core.System", "Paths[0]", "../System/*.u");
	KhgSetIfAbsent(Text, "Core.System", "Paths[1]", "../Maps/*.unr");
	KhgSetIfAbsent(Text, "Core.System", "Paths[2]", "../Textures/*.utx");
	KhgSetIfAbsent(Text, "Core.System", "Paths[3]", "../Sounds/*.uax");
	KhgSetIfAbsent(Text, "Core.System", "Paths[4]", "../Music/*.umx");
	KhgSetIfAbsent(Text, "Core.System", "Paths[5]", "../Meshes/*.u");

	/* Linux desktop: enable mouse look on first run. The Android template
	   ships bAlwaysMouseLook=False for its touch/right-stick path; Linux has a
	   real mouse and no touch bLook hold, so that would leave vertical mouse
	   look gated off. Apply once so a later in-game choice is preserved. */
	if (Text.find("InputDefaultsApplied") == std::string::npos)
	{
		KhgForce(Text, "Engine.PlayerPawn", "bAlwaysMouseLook", "True");
		KhgForce(Text, "KHG.Linux", "InputDefaultsApplied", "1");
	}

	/* Renderer: Vulkan only. */
	KhgForce(Text, "Engine.Engine", "GameRenderDevice", "VulkanDrv.VulkanRenderDevice");
	KhgForce(Text, "Engine.Engine", "WindowedRenderDevice", "VulkanDrv.VulkanRenderDevice");
	KhgSetIfAbsent(Text, "Engine.Engine", "ViewportManager", "NSDLDrv.NSDLClient");
	KhgSetIfAbsent(Text, "Engine.Engine", "AudioDevice", "NOpenALDrv.NOpenALAudioSubsystem");
	KhgSetIfAbsent(Text, "Engine.Engine", "NetworkDevice", "IpDrv.TcpNetDriver");

	/* Multiplayer rows used by both Android and Linux. */
	KhgSetIfAbsent(Text, "IpDrv.TcpNetDriver", "ConnectionTimeout", "15.0");
	KhgForce(Text, "IpDrv.TcpNetDriver", "InitialConnectTimeout", "20.0");
	KhgSetIfAbsent(Text, "IpDrv.TcpNetDriver", "AckTimeout", "1.0");
	KhgSetIfAbsent(Text, "IpDrv.TcpNetDriver", "KeepAliveTime", "1.0");
	KhgSetIfAbsent(Text, "IpDrv.TcpNetDriver", "DefaultByteLimit", "12000");
	KhgSetIfAbsent(Text, "IpDrv.TcpNetDriver", "MaxClientByteLimit", "25000");
	KhgForce(Text, "IpDrv.TcpNetDriver", "MaxTicksPerSecond", "60");
	KhgSetIfAbsent(Text, "IpDrv.TcpNetDriver", "ServerTravelPause", "4.0");

	KhgSetIfAbsent(Text, "IpDrv.UdpBeacon", "DoBeacon", "True");
	KhgSetIfAbsent(Text, "IpDrv.UdpBeacon", "BeaconTime", "0.50");
	KhgSetIfAbsent(Text, "IpDrv.UdpBeacon", "BeaconTimeout", "5.0");
	KhgForce(Text, "IpDrv.UdpBeacon", "BeaconPort", "7776");
	KhgForce(Text, "IpDrv.UdpBeacon", "ServerBeaconPort", "7778");
	KhgForce(Text, "IpDrv.UdpBeacon", "BeaconProduct", "KHG");
	/* UdpBeacon is the LAN advertiser used by the stock client parser. Do not
	   spawn UdpServerQuery: it binds GetServerPort() with bUseNextAvailable,
	   i.e. 7778, and would prevent the beacon from binding its port. */
	KhgEnsureServerActor(Text, "IpDrv.UdpBeacon");

	/* Desktop input defaults: the Android-derived template omitted KHG's PC
	   weapon bindings and left CaptureMouse=False. Apply once so a later user
	   rebind or display choice is preserved. */
	if (Text.find("PcBindingsApplied") == std::string::npos)
	{
		KhgForce(Text, "NSDLDrv.NSDLClient", "CaptureMouse", "True");
		KhgSetIfAbsent(Text, "Engine.Input", "0", "SwitchWeapon 10");
		for (int i = 1; i <= 9; ++i)
		{
			char Key[8], Cmd[32];
			snprintf(Key, sizeof(Key), "%d", i);
			snprintf(Cmd, sizeof(Cmd), "SwitchWeapon %d", i);
			KhgSetIfAbsent(Text, "Engine.Input", Key, Cmd);
		}
		KhgSetIfAbsent(Text, "Engine.Input", "MouseWheelDown", "NextWeapon");
		KhgSetIfAbsent(Text, "Engine.Input", "MouseWheelUp", "PrevWeapon");
		KhgSetIfAbsent(Text, "Engine.Input", "Slash", "NextWeapon");
		KhgSetIfAbsent(Text, "Engine.Input", "GreyPlus", "NextWeapon");
		KhgSetIfAbsent(Text, "Engine.Input", "GreyMinus", "PrevWeapon");
		KhgSetIfAbsent(Text, "Engine.Input", "R", "ReloadWeapon");
		KhgSetIfAbsent(Text, "Engine.Input", "Semicolon", "ThrowWeapon");
		KhgForce(Text, "KHG.Linux", "PcBindingsApplied", "1");
	}

	/* Do not write a host-absolute path or a platform-specific input row. */
	if (Text == Original)
		return 1;
	if (!KhgWriteAtomic(Path, Text))
	{
		if (Err) snprintf(Err, ErrSize, "cannot write %s", Path ? Path : "(null)");
		return 0;
	}
	return 1;
}
