#ifndef MOCK_ORBIS_KERNEL_H
#define MOCK_ORBIS_KERNEL_H
#include <stdint.h>
#include <stddef.h>
typedef uint32_t OrbisKernelModule;
typedef struct {size_t size;char name[256];} OrbisKernelModuleInfo;
typedef struct {size_t Size;char VersionString[28];uint32_t Version;} OrbisKernelSwVersion;
uint32_t sceKernelLoadStartModule(const char *,size_t,const void *,uint32_t,void *,void *);
int32_t sceKernelDlsym(int32_t,const char *,void **);
int32_t sceKernelGetModuleList(OrbisKernelModule *,size_t,size_t *);
int32_t sceKernelGetModuleInfo(OrbisKernelModule,OrbisKernelModuleInfo *);
#endif
