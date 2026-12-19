#include "../src/link.h"
#include <assert.h>
#include <stdio.h>
static int users,launches;static int32_t user_rc,uid,launch_rc;
static int32_t user(int32_t *out){users++;*out=uid;return user_rc;}
static int32_t launch(uint32_t sent){launches++;assert(sent==(uint32_t)uid);return launch_rc;}
int main(void){
 ArcadiaLinkOps ops={user,launch};ArcadiaLinkResult r;
 r=arcadia_link_request(&ops,0);assert(r.status==ARC_LINK_NOT_REQUESTED&&users==0&&launches==0);
 r=arcadia_link_request(NULL,1);assert(r.status==ARC_LINK_USER_ERROR&&launches==0);
 user_rc=-3;r=arcadia_link_request(&ops,1);assert(r.status==ARC_LINK_USER_ERROR&&r.native_rc==-3&&launches==0);
 user_rc=0;uid=-1;r=arcadia_link_request(&ops,1);assert(r.status==ARC_LINK_USER_ERROR&&launches==0);
 uid=255;r=arcadia_link_request(&ops,1);assert(r.status==ARC_LINK_USER_ERROR&&launches==0);
 uid=42;launch_rc=-15;r=arcadia_link_request(&ops,1);assert(r.status==ARC_LINK_LAUNCH_ERROR&&r.native_rc==-15&&launches==1);
 launch_rc=0;r=arcadia_link_request(&ops,1);assert(r.status==ARC_LINK_ACCEPTED&&r.native_rc==0&&launches==2);
 launch_rc=123;r=arcadia_link_request(&ops,1);assert(r.status==ARC_LINK_ACCEPTED&&r.native_rc==123&&launches==3);
 puts("Shell link: no automatic launch; foreground-user and launch errors preserved; accepted is not verified running.");
 return 0;
}
