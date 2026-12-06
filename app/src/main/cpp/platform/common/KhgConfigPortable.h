#ifndef KHG_CONFIG_PORTABLE_H
#define KHG_CONFIG_PORTABLE_H
#ifdef __cplusplus
extern "C" {
#endif
/* Line-preserving Linux config repair. Idempotent. Returns 1 on success. */
int KhgConfigRepairFile(const char* path, char* err, int errSize);
#ifdef __cplusplus
}
#endif
#endif
