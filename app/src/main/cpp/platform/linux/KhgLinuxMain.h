#ifndef KHG_LINUX_MAIN_H
#define KHG_LINUX_MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Parse Linux-only options, leaving the engine's argv in outArgc/outArgv. */
void KhgLinuxParseArgs(int argc, const char** argv, int* outArgc, const char*** outArgv);

/* Resolve paths, seed the config, chdir to the writable System dir.
   Returns 1 on success; prints an actionable error and returns 0 otherwise. */
int KhgLinuxPreInit(void);

int KhgLinuxStartupLoadSave(void);
int KhgLinuxRequestedWidth(void);
int KhgLinuxRequestedHeight(void);
int KhgLinuxForceFullscreen(void);
int KhgLinuxForceWindowed(void);

#ifdef __cplusplus
}
#endif

#endif
