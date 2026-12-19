#include "../src/overlay.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {int panels,lines,texts,fill,has_profile,has_level;} Capture;
static void panel(void *u,int x,int y,int w,int h,int f,int a){
 Capture*c=u;
 assert(x>=768&&y>=112&&x+w<=1232&&y+h<=621);
 assert(f==0||f==1);assert(a>=0&&a<=160);
 c->panels++;if(a)c->fill++;
}
static void text(void*u,int x,int y,int sz,int bold,const char*s,int r,int g,int b,int limit){
 Capture*c=u;
 assert(x>=768&&y>=112&&x+limit<=1232&&y+sz<=621);
 assert(sz>0&&(bold==0||bold==1));assert(r>=0&&g>=0&&b>=0);
 assert(s&&strlen(s)<80);
 c->texts++;if(strstr(s,"CRUYFFORD"))c->has_profile=1;if(strstr(s,"Clear"))c->has_level=1;
}
static void line(void*u,int x,int y,int xx,int yy,int r,int g,int b,int a){
 Capture*c=u;
 assert(x>=768&&xx<=1232&&y>=112&&yy<=621&&r>=0&&g>=0&&b>=0&&a>0);
 c->lines++;
}
int main(void){
 ArcadiaOverlay o;ArcadiaView v={0};Capture c={0};
 ArcadiaOverlayPainter p={&c,panel,text,line};
 strcpy(v.name,"CRUYFFORD");strcpy(v.active_room,"112233445566");v.friends=3;
 arcadia_overlay_init(&o);
 assert(!o.visible&&arcadia_overlay_alpha(&o)==76);
 assert(arcadia_overlay_draw(&o,&p,&v,4)==0&&c.panels==0&&c.texts==0&&c.lines==0);
 assert(arcadia_overlay_input(&o,ARC_OVERLAY_SELECT)==ARC_OVERLAY_IGNORED);
 arcadia_overlay_show(&o);
 assert(arcadia_overlay_draw(&o,&p,&v,4)==1&&c.panels==4&&c.texts>3&&c.fill==4&&c.has_profile);
 assert(arcadia_overlay_input(&o,ARC_OVERLAY_DOWN)==ARC_OVERLAY_HANDLED&&o.selected==1);
 for(int i=0;i<10;i++)arcadia_overlay_input(&o,ARC_OVERLAY_LEFT);
 assert(arcadia_overlay_alpha(&o)==0);
 memset(&c,0,sizeof c);
 assert(arcadia_overlay_draw(&o,&p,&v,4)==1&&c.panels==4&&c.fill==0&&c.has_level);
 assert(arcadia_overlay_input(&o,ARC_OVERLAY_BACK)==ARC_OVERLAY_CLOSE);
 memset(&c,0,sizeof c);
 assert(arcadia_overlay_draw(&o,&p,&v,4)==0&&c.panels==0&&c.texts==0&&c.lines==0);
 arcadia_overlay_show(&o);assert(o.opacity==0&&o.selected==0);
 assert(arcadia_overlay_input(&o,ARC_OVERLAY_UP)==ARC_OVERLAY_HANDLED&&o.selected==2);
 assert(arcadia_overlay_input(&o,ARC_OVERLAY_SELECT)==ARC_OVERLAY_LOBBY&&!o.visible);
 arcadia_overlay_show(&o);assert(arcadia_overlay_input(&o,ARC_OVERLAY_SELECT)==ARC_OVERLAY_CLOSE);
 arcadia_overlay_show(&o);arcadia_overlay_input(&o,ARC_OVERLAY_DOWN);
 for(int i=0;i<10;i++)arcadia_overlay_input(&o,ARC_OVERLAY_RIGHT);
 assert(arcadia_overlay_alpha(&o)==160);
 assert(arcadia_overlay_input(&o,ARC_OVERLAY_SELECT)==ARC_OVERLAY_HANDLED&&arcadia_overlay_alpha(&o)==0);
 assert(arcadia_overlay_draw(&o,NULL,&v,4)==-1);
 puts("Overlay ABI: hidden no-op, bounded draw, all opacity levels, controller navigation and host actions pass.");
 return 0;
}
