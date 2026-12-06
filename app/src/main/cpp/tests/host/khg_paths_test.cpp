#include "KhgPaths.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>

static void mk(const std::string& p) { mkdir(p.c_str(), 0775); }
static void touch(const std::string& p) { FILE* f = fopen(p.c_str(), "wb"); if (f) { fputs("x", f); fclose(f); } }

int main()
{
	char tmpl[] = "/tmp/khg-paths-XXXXXX";
	char* base = mkdtemp(tmpl);
	if (!base) return 2;
	std::string root = base;
	std::string data = root + "/Data";
	std::string sys = data + "/System";
	std::string maps = data + "/Maps";
	std::string user = root + "/User";
	std::string cfg = root + "/Config";
	std::string asset = root + "/Unreal.ini.default";
	mk(data); mk(sys); mk(maps); mk(cfg);
	touch(sys + "/core.u");          /* case-insensitive read test */
	touch(sys + "/Engine.u");
	touch(sys + "/Klingons.u");
	touch(maps + "/Entry.unr");
	touch(asset);
	setenv("XDG_CONFIG_HOME", cfg.c_str(), 1);
	setenv("XDG_DATA_HOME", root.c_str(), 1);
	setenv("KHG_CONFIG_TEMPLATE", asset.c_str(), 1);
	setenv("KHG_SKIP_PICKER", "1", 1);

	char why[256];
	int rc = 0;
	if (!KhgValidateDataRoot(data.c_str(), why, sizeof(why)))
	{
		fprintf(stderr, "valid root rejected: %s\n", why);
		rc = 3;
	}
	{
		std::string bad = root + "/Bad";
		mk(bad);
		if (KhgValidateDataRoot(bad.c_str(), why, sizeof(why)))
		{
			fprintf(stderr, "invalid root accepted\n");
			rc = 4;
		}
	}
	if (!KhgPathsInit(data.c_str(), user.c_str(), 0, why, sizeof(why)))
	{
		fprintf(stderr, "KhgPathsInit failed: %s\n", why);
		rc = 5;
	}
	if (std::string(KhgDataRoot()) != data) { fprintf(stderr, "data root mismatch\n"); rc = 6; }
	if (std::string(KhgSaveDir()) != user + "/Save/") { fprintf(stderr, "save dir mismatch: %s\n", KhgSaveDir()); rc = 7; }
	if (access(KhgConfigPath(), R_OK) != 0) { fprintf(stderr, "config not seeded\n"); rc = 8; }
	if (access((user + "/Cache").c_str(), F_OK) != 0) { fprintf(stderr, "cache not created\n"); rc = 9; }

	char cmd[512];
	snprintf(cmd, sizeof(cmd), "rm -rf '%s'", root.c_str());
	if (system(cmd) != 0) { /* best effort */ }
	if (rc == 0) printf("khg_paths_test: OK\n");
	return rc;
}
