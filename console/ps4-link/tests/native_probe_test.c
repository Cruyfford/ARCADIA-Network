#include "../src/link.h"
#include <orbis/libkernel.h>
#include <orbis/SystemService.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
static int load_ok,export_ok,version_ok=1,launches,loads,symbol_checks,user_ok=1,list_ok=1;
static uint32_t raw=0x14040001;
static int32_t read_version(OrbisKernelSwVersion *v){assert(v->Size==sizeof *v);v->Version=raw;return version_ok?0:-1;}
static int32_t launch(const char *id,const char *argv[],LncAppParam *p){
 assert(!strcmp(id,ARCADIA_NETWORK_TITLE_ID)&&argv==NULL);
 assert(p->size==sizeof *p&&p->user_id==42&&p->app_opt==0&&p->crash_report==0&&p->LaunchAppCheck_flag==LaunchApp_None);
 launches++;return 0;
}
int32_t sceUserServiceGetForegroundUser(int32_t *out){*out=user_ok?42:-1;return user_ok?0:-2;}
uint32_t sceKernelLoadStartModule(const char *name,size_t a,const void*b,uint32_t c,void*d,void *result){
 (void)a;(void)b;(void)c;(void)d;assert(!strcmp(name,"libSceLncUtil.sprx"));loads++;*(int*)result=0;return load_ok?99:(uint32_t)-10;
}
int32_t sceKernelGetModuleList(OrbisKernelModule *m,size_t size,size_t *count){
 assert(size==256);if(!list_ok)return -1;m[0]=12;m[1]=34;*count=2;return 0;
}
int32_t sceKernelGetModuleInfo(OrbisKernelModule m,OrbisKernelModuleInfo *info){
 assert(info->size==sizeof *info);strcpy(info->name,m==34?"/system/common/lib/libkernel.sprx":"unrelated.sprx");return 0;
}
int32_t sceKernelDlsym(int32_t m,const char *name,void **out){
 *out=NULL;
 if(m==34){assert(!strcmp(name,"sceKernelGetSystemSwVersion"));int32_t(*f)(OrbisKernelSwVersion*)=read_version;memcpy(out,&f,sizeof f);return 0;}
 assert(m==99&&!strcmp(name,"sceLncUtilLaunchApp"));symbol_checks++;if(!export_ok)return -20;
 int32_t(*f)(const char*,const char*[],LncAppParam*)=launch;memcpy(out,&f,sizeof f);return 0;
}
int main(void){
 ArcadiaCompatibility c=arcadia_link_firmware();
 assert(c.major==14&&c.minor==4&&c.group==ARCADIA_FW_GOLDHEN_B19&&!c.system_integration_enabled);
 raw=0x04050001;c=arcadia_link_firmware();assert(c.group==ARCADIA_FW_LEGACY_REFERENCE);
 raw=0x14050001;c=arcadia_link_firmware();assert(c.group==ARCADIA_FW_UNLISTED);
 version_ok=0;c=arcadia_link_firmware();assert(c.group==ARCADIA_FW_UNKNOWN);
 list_ok=0;c=arcadia_link_firmware();assert(c.group==ARCADIA_FW_UNKNOWN);
 assert(!loads&&!launches);
 ArcadiaLinkProbe p=arcadia_link_probe();assert(p.user_ok&&!p.module_ok&&!p.symbol_ok&&p.native_rc==-10&&!launches);
 load_ok=1;p=arcadia_link_probe();assert(p.user_ok&&p.module_ok&&!p.symbol_ok&&p.native_rc==-20&&!launches);
 export_ok=1;p=arcadia_link_probe();assert(p.user_ok&&p.module_ok&&p.symbol_ok&&!launches);
 assert(loads==2&&symbol_checks==2);
 assert(arcadia_link_ps4(0).status==ARC_LINK_NOT_REQUESTED&&!launches);
 user_ok=0;assert(arcadia_link_ps4(1).status==ARC_LINK_USER_ERROR&&!launches);
 user_ok=1;assert(arcadia_link_ps4(1).status==ARC_LINK_ACCEPTED&&launches==1);
 puts("Native adapter simulation: optional version, absent module/export, no launch during probe, explicit launch.");
 return 0;
}
