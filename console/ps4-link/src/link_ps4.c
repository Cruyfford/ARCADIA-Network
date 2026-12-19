/* Real PS4 system-service adapter. No automatic activation and no system
   memory or configuration modification. Uses only the installed title ID. */
#include "link.h"
#include <orbis/SystemService.h>
#include <orbis/UserService.h>
#include <stddef.h>
#include <string.h>
_Static_assert(sizeof(LncAppParam)==32,"Unexpected OpenOrbis launch parameter ABI");
static int32_t launch_arcadia(uint32_t user){
 LncAppParam p;
 memset(&p,0,sizeof p);
 p.size=sizeof p;p.user_id=user;p.LaunchAppCheck_flag=LaunchApp_None;
 return sceSystemServiceLaunchApp(ARCADIA_NETWORK_TITLE_ID,NULL,&p);
}
ArcadiaLinkResult arcadia_link_ps4(int user_confirmed){
 const ArcadiaLinkOps ops={sceUserServiceGetForegroundUser,launch_arcadia};
 return arcadia_link_request(&ops,user_confirmed);
}
