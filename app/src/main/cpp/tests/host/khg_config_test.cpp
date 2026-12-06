#include "KhgConfigPortable.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>

static bool contains(const std::string& s, const char* needle)
{
	return s.find(needle) != std::string::npos;
}

int main()
{
	char path[] = "/tmp/khg-config-test-XXXXXX";
	int fd = mkstemp(path);
	if (fd < 0) return 2;
	const char* fixture =
		"; comment survives\r\n"
		"[Core.System]\r\n"
		"SavePath=C:/old/Save\r\n"
		"Paths[0]=C:/old/System/*.u\r\n"
		"\r\n"
		"[Engine.Engine]\r\n"
		"GameRenderDevice=SoftDrv.SoftwareRenderDevice\r\n"
		"ServerActors[0]=Engine.TestActor\r\n"
		"\r\n"
		"[Engine.GameEngine]\r\n"
		"ServerActors[0]=IpDrv.ServerBeacon\r\n"
		"\r\n"
		"[Klingons.KlingonHUD]\r\n"
		"HudMode=2\r\n";
	(void)!write(fd, fixture, strlen(fixture));
	close(fd);

	char err[512];
	if (!KhgConfigRepairFile(path, err, sizeof(err)))
	{
		fprintf(stderr, "repair failed: %s\n", err);
		unlink(path);
		return 3;
	}
	FILE* f = fopen(path, "rb");
	if (!f) { unlink(path); return 4; }
	std::string text;
	char buf[4096]; size_t n;
	while ((n = fread(buf, 1, sizeof(buf), f)) > 0) text.append(buf, n);
	fclose(f);

	int rc = 0;
	if (!contains(text, "; comment survives")) { fprintf(stderr, "comment lost\n"); rc = 5; }
	if (!contains(text, "SavePath=../Save")) { fprintf(stderr, "SavePath not portable\n"); rc = 6; }
	if (!contains(text, "CachePath=../Cache")) { fprintf(stderr, "CachePath missing\n"); rc = 7; }
	if (!contains(text, "GameRenderDevice=VulkanDrv.VulkanRenderDevice")) { fprintf(stderr, "renderer not repaired\n"); rc = 8; }
	if (!contains(text, "InitialConnectTimeout=20.0")) { fprintf(stderr, "timeout missing\n"); rc = 9; }
	if (!contains(text, "MaxTicksPerSecond=60")) { fprintf(stderr, "tick cap missing\n"); rc = 10; }
	if (!contains(text, "BeaconPort=7776") || !contains(text, "ServerBeaconPort=7778")) { fprintf(stderr, "beacon ports missing\n"); rc = 11; }
	if (!contains(text, "[Engine.GameEngine]") || !contains(text, "ServerActors[0]=IpDrv.UdpBeacon")) { fprintf(stderr, "server actors in wrong config section\n"); rc = 15; }
	if (!contains(text, "HudMode=2")) { fprintf(stderr, "unrelated row lost\n"); rc = 12; }
	if (!contains(text, "CaptureMouse=True")) { fprintf(stderr, "mouse capture not enabled\n"); rc = 16; }
	if (!contains(text, "1=SwitchWeapon 1") || !contains(text, "MouseWheelDown=NextWeapon")) { fprintf(stderr, "weapon bindings missing\n"); rc = 17; }

	/* Idempotence: a second pass must not change a byte. */
	std::string first = text;
	if (!KhgConfigRepairFile(path, err, sizeof(err))) { fprintf(stderr, "second repair failed\n"); rc = 13; }
	f = fopen(path, "rb");
	text.clear();
	while ((n = fread(buf, 1, sizeof(buf), f)) > 0) text.append(buf, n);
	fclose(f);
	if (text != first) { fprintf(stderr, "repair not idempotent\n"); rc = 14; }

	unlink(path);
	if (rc == 0) printf("khg_config_test: OK\n");
	return rc;
}
