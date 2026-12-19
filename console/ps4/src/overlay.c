#include "overlay.h"
#include <stdio.h>
#include <string.h>

static const int levels[]={0,38,76,114,160};
static const char *const level_names[]={"Clear","Light","Glass","Tinted","Darker"};
#define LEVEL_COUNT ((int)(sizeof levels/sizeof *levels))
static int level(const ArcadiaOverlay *o){
 return o->opacity>=0&&o->opacity<LEVEL_COUNT?o->opacity:2;
}
void arcadia_overlay_init(ArcadiaOverlay *o){
 if(o){o->visible=0;o->selected=0;o->opacity=2;}
}
void arcadia_overlay_show(ArcadiaOverlay *o){
 if(o){o->visible=1;o->selected=0;}
}
int arcadia_overlay_alpha(const ArcadiaOverlay *o){return o?levels[level(o)]:0;}
ArcadiaOverlayAction arcadia_overlay_input(ArcadiaOverlay *o,ArcadiaOverlayInput input){
 if(!o||!o->visible)return ARC_OVERLAY_IGNORED;
 switch(input){
 case ARC_OVERLAY_UP:o->selected=(o->selected+ARCADIA_OVERLAY_ROWS-1)%ARCADIA_OVERLAY_ROWS;break;
 case ARC_OVERLAY_DOWN:o->selected=(o->selected+1)%ARCADIA_OVERLAY_ROWS;break;
 case ARC_OVERLAY_LEFT:if(o->selected==1&&level(o)>0)o->opacity=level(o)-1;break;
 case ARC_OVERLAY_RIGHT:if(o->selected==1&&level(o)<LEVEL_COUNT-1)o->opacity=level(o)+1;break;
 case ARC_OVERLAY_BACK:o->visible=0;return ARC_OVERLAY_CLOSE;
 case ARC_OVERLAY_SELECT:
  if(o->selected==0){o->visible=0;return ARC_OVERLAY_CLOSE;}
  if(o->selected==2){o->visible=0;return ARC_OVERLAY_LOBBY;}
  o->opacity=(level(o)+1)%LEVEL_COUNT;break;
 default:return ARC_OVERLAY_IGNORED;
 }
 return ARC_OVERLAY_HANDLED;
}
static void t(const ArcadiaOverlayPainter *p,int x,int y,int sz,int bold,const char *s,int max){
 p->text(p->user,x,y,sz,bold,s,bold?240:198,bold?249:222,bold?255:236,max);
}
int arcadia_overlay_draw(const ArcadiaOverlay *o,const ArcadiaOverlayPainter *p,
                        const ArcadiaView *v,int active){
 if(!o)return -1;
 if(!o->visible)return 0;
 if(!p||!p->panel||!p->text||!p->line||!v)return -1;
 int a=arcadia_overlay_alpha(o);
 char value[80];
 /* Compact right-side panel, leaving most of the host scene unobstructed. */
 p->panel(p->user,768,112,464,509,1,a);
 t(p,792,125,16,1,"ARCADIA NETWORK",410);
 t(p,790,154,36,1,"Quick panel",418);
 p->line(p->user,792,212,1208,212,170,211,231,117);
 snprintf(value,sizeof value,"%.24s",v->name[0]?v->name:"Not linked");
 t(p,793,219,23,1,value,408);
 snprintf(value,sizeof value,"%d friends  /  %d live snapshots",v->friends<0?0:v->friends,active<0?0:active);
 t(p,793,252,16,0,value,408);
 snprintf(value,sizeof value,"Room %.12s",v->active_room[0]?v->active_room:"-");
 t(p,793,279,15,0,value,408);
 /* In Clear mode ALL card interiors remain clear (including selected cards).
  * In other modes avoid doubling the outer tint. */
 int inner=a/3;
 const char *labels[]={"Resume","Glass transparency","Return to lobby"};
 for(int i=0;i<ARCADIA_OVERLAY_ROWS;i++){
  int y=325+i*72,focused=o->selected==i;
  p->panel(p->user,792,y,416,61,focused,inner);
  t(p,808,y+10,21,1,labels[i],i==1?236:376);
  if(i==1){
   snprintf(value,sizeof value,"< %s >",level_names[level(o)]);
   t(p,1052,y+14,17,1,value,145);
  }
 }
 t(p,795,563,15,0,"X Select   /   O Close   /   D-pad Adjust",407);
 return 1;
}
