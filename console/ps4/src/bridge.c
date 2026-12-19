/* Explicit module loading only within the authorized ARCADIA host process. */
#include "bridge.h"
#include <string.h>
#include <stdint.h>
#ifdef ARCADIA_PS4
#include <orbis/libkernel.h>
static void *load_module(const char *path){
    int result=0;
    int32_t handle=(int32_t)sceKernelLoadStartModule(path,0,NULL,0,NULL,&result);
    if(handle<0)return NULL;
    if(result!=0){sceKernelStopUnloadModule(handle,0,NULL,0,NULL,&result);return NULL;}
    return (void*)(intptr_t)((int64_t)handle+1);
}
static void *get_symbol(void *handle,const char *name){
    void *p=NULL;
    int32_t h=(int32_t)((intptr_t)handle-1);
    return sceKernelDlsym(h,name,&p)==0?p:NULL;
}
static void unload_module(void *handle){
    int result=0;
    sceKernelStopUnloadModule((int32_t)((intptr_t)handle-1),0,NULL,0,NULL,&result);
}
#else
#include <dlfcn.h>
static void *load_module(const char *path){return dlopen(path,RTLD_NOW|RTLD_LOCAL);}
static void *get_symbol(void *handle,const char *name){return dlsym(handle,name);}
static void unload_module(void *handle){dlclose(handle);}
#endif
void bridge_unload(ArcadiaBridge *b){
    if(!b)return;
    if(b->handle)unload_module(b->handle);
    memset(b,0,sizeof *b);
}
int bridge_load(ArcadiaBridge *b,const char *path){
    if(!b||!path||b->handle)return -1;
    memset(b,0,sizeof *b);
    b->handle=load_module(path);
    if(!b->handle)return -1;
#define RESOLVE(member,suffix) do { \
    void *symbol=get_symbol(b->handle,"arcadia_net_" suffix); \
    if(!symbol||sizeof b->member!=sizeof symbol)goto fail; \
    memcpy(&b->member,&symbol,sizeof symbol); \
    } while(0)
    RESOLVE(version,"abi_version");
    if(b->version()!=ARCADIA_NET_ABI)goto fail;
    RESOLVE(open,"open");RESOLVE(close,"close");RESOLVE(pair,"pair");
    RESOLVE(poll,"poll");RESOLVE(refresh,"refresh");RESOLVE(view,"view");
    RESOLVE(match,"match");RESOLVE(create,"create");RESOLVE(join,"join");
    RESOLVE(leave,"leave");RESOLVE(send,"send");RESOLVE(read,"read");
    RESOLVE(logout,"logout");
#undef RESOLVE
    return 0;
fail:
    bridge_unload(b);return -1;
}
