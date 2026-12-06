/*=============================================================================
	KhgPaths.h: Linux desktop data/user root contract.

	The retail data root is read-only and user supplied. The user root is
	writable and contains System/Unreal.ini, Save/, Cache/ and logs. Android
	continues to use its existing OBB root and does not include this file.
=============================================================================*/
#ifndef KHG_PATHS_H
#define KHG_PATHS_H

#ifdef __cplusplus
extern "C" {
#endif

/* Resolve and create the paths. dataRootArg/userRootArg may be NULL.
   Returns 1 on success. On failure returns 0 and fills err. */
int KhgPathsInit(const char* dataRootArg, const char* userRootArg, int portable,
                 char* err, int errSize);

int KhgValidateDataRoot(const char* root, char* why, int whySize);
int KhgEnsureUserLayout(char* err, int errSize);

const char* KhgDataRoot(void);
const char* KhgDataSystemDir(void);
const char* KhgUserRoot(void);
const char* KhgUserSystemDir(void);
const char* KhgConfigPath(void);
const char* KhgSaveDir(void);
const char* KhgCacheDir(void);
const char* KhgLogDir(void);
const char* KhgConfigTemplatePath(void);

/* Write the remembered data root under $XDG_CONFIG_HOME/khg/data-root.conf. */
int KhgRememberDataRoot(const char* root);

#ifdef __cplusplus
}
#endif

#endif
