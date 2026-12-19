/* Native PS4 launch utility. Resolve the documented launcher entry point
   at runtime because older OpenOrbis release headers declare some launch
   functions as void. No activation on load, no patching, no process injection. */
#include "link.h"
#include <orbis/SystemService.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>
#include <stddef.h>
#include <string.h>
_Static_assert(sizeof(LncAppParam)==32,"Unexpected OpenOrbis launch parameter ABI");

typedef int32_t (*ArcadiaLncLaunch)(const char *,const char *[],LncAppParam *);
static ArcadiaLncLaunch launcher;
static int32_t module_handle=-1;

static int32_t launch_arcadia(uint32_t user){
 if(!launcher){
  if(module_handle<0){
   int result=0;
   int32_t handle=(int32_t)sceKernelLoadStartModule("libSceLncUtil.sprx",0,NULL,0,NULL,&result);
   if(handle<0)return handle;
   if(result<0)return result;
   module_handle=handle;
  }
  void *symbol=NULL;
  int32_t rc=sceKernelDlsym(module_handle,"sceLncUtilLaunchApp",&symbol);
  if(rc<0)return rc;
  if(!symbol||sizeof launcher!=sizeof symbol)return -1;
  memcpy(&launcher,&symbol,sizeof launcher);
 }
 LncAppParam p;
 memset(&p,0,sizeof p);
 p.size=sizeof p;p.user_id=user;p.LaunchAppCheck_flag=LaunchApp_None;
 return launcher(ARCADIA_NETWORK_TITLE_ID,NULL,&p);
}
ArcadiaLinkResult arcadia_link_ps4(int user_confirmed){
 const ArcadiaLinkOps ops={sceUserServiceGetForegroundUser,launch_arcadia};
 return arcadia_link_request(&ops,user_confirmed);
}
