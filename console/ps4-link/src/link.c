#include "link.h"
ArcadiaLinkResult arcadia_link_request(const ArcadiaLinkOps *ops,int user_confirmed){
 ArcadiaLinkResult r={ARC_LINK_NOT_REQUESTED,0};
 if(!user_confirmed)return r;
 if(!ops||!ops->foreground_user||!ops->launch_arcadia)return (ArcadiaLinkResult){ARC_LINK_USER_ERROR,-1};
 int32_t user=-1;
 r.native_rc=ops->foreground_user(&user);
 if(r.native_rc<0||user<0||user==0xff){r.status=ARC_LINK_USER_ERROR;return r;}
 r.native_rc=ops->launch_arcadia((uint32_t)user);
 r.status=r.native_rc<0?ARC_LINK_LAUNCH_ERROR:ARC_LINK_ACCEPTED;
 return r;
}
