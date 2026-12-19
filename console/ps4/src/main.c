/* ARCADIA Network original TV companion, OpenOrbis SDL2. */
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "arcadia.h"
#include "bridge.h"
#include "arena.h"
#include "overlay.h"
#include "font_metrics.h"
#define W 1280
#define H 720
#define X 0
#define O 1
#define SQUARE 2
#define TRIANGLE 3
#define OPTIONS 9
#define UP 13
#define DOWN 14
#define LEFT 15
#define RIGHT 16
enum { SETUP, PAIR, HOME, ARENA };
enum { START=1,POLL,REFRESH,MATCH,CREATE,JOIN,LEAVE,LOGOUT,ARENA_SYNC,ARENA_TICK };
typedef struct {
 ArcadiaView view;SDL_atomic_t done;int op,rc;char id[13];
 int seq,x,y,sent,peer_count;ArcadiaPeerState peers[32];
} Job;
static SDL_Renderer*renderer;
static SDL_Texture *font,*hero;
static SDL_Thread*worker;
static ArcadiaView client;
static ArcadiaBridge api;
static ArcadiaNetwork *context;
static ArenaLocal local;
static ArcadiaPeerState peers[32];
static int peer_count=0,arena_needs_sync=1;
static ArcadiaOverlay overlay;
static uint32_t next_tick=0;
static Job work;
static int screen=SETUP,select_item=0,digit=0,quit=0,net_ok=0;
static char ipdigits[]="192168001100";
static char notice[145]="Set the IP address of your own ARCADIA server.";
static uint32_t next_poll=0,next_refresh=0;
static void color(int r,int g,int b,int a){SDL_SetRenderDrawColor(renderer,r,g,b,a);}
static void box(int x,int y,int w,int h,int r,int g,int b,int a){SDL_Rect d={x,y,w,h};color(r,g,b,a);SDL_RenderFillRect(renderer,&d);}
/* True alpha, proportional Manrope glyph atlas. */
static void type(int x,int y,int size,int bold,const char*s,int r,int g,int b,int limit){
 if(!font||size<1)return;
 int end=x+limit;
 /* A subtle text shadow keeps the clear layer readable over brighter scenes. */
 for(int pass=0;pass<2;pass++){
  int px=x;
  SDL_SetTextureColorMod(font,pass?r:3,pass?g:8,pass?b:14);
  SDL_SetTextureAlphaMod(font,pass?255:180);
  for(const char*p=s;*p;p++){
   unsigned int v=(unsigned char)*p;int n=(v>=32&&v<=126)?(int)v-32:'?'-32;
   int advance=(ui_advances[bold?1:0][n]*size+UI_FONT_PX/2)/UI_FONT_PX;
   if(px+advance>end||px+advance>W-20)break;
   SDL_Rect src={(n%16)*UI_CELL_W,((n/16)+(bold?6:0))*UI_CELL_H,UI_CELL_W,UI_CELL_H};
   SDL_Rect dst={px+(pass?0:1),y+(pass?0:2),UI_CELL_W*size/UI_FONT_PX,UI_CELL_H*size/UI_FONT_PX};
   SDL_RenderCopy(renderer,font,&src,&dst);px+=advance;
  }
 }
}
static void txt(int x,int y,int size,const char*s,int r,int g,int b){type(x,y,size,0,s,r,g,b,W-x-20);}
static void title(int x,int y,int size,const char*s,int limit){type(x,y,size,1,s,240,248,255,limit);}
static void muted(int x,int y,int size,const char*s){txt(x,y,size,s,199,218,231);}
static void line(int x1,int y1,int x2,int y2,int r,int g,int b,int a){
 color(r,g,b,a);SDL_RenderDrawLine(renderer,x1,y1,x2,y2);
}
static void round_box(int x,int y,int w,int h,int radius,int r,int g,int b,int a){
 if(radius<1){box(x,y,w,h,r,g,b,a);return;}
 if(radius*2>h)radius=h/2;if(radius*2>w)radius=w/2;
 box(x,y+radius,w,h-2*radius,r,g,b,a);
 color(r,g,b,a);
 for(int i=0;i<radius;i++){
  int dy=radius-i-1,dx=radius;
  while(dx>0&&dx*dx+dy*dy>radius*radius)dx--;
  int inset=radius-dx;
  SDL_RenderDrawLine(renderer,x+inset,y+i,x+w-inset-1,y+i);
  SDL_RenderDrawLine(renderer,x+inset,y+h-i-1,x+w-inset-1,y+h-i-1);
 }
}
/* Real translucent composition: a single low-alpha fill with an independent
 * silver outline. No precomputed opaque "glass" texture or double fill. */
static int inset_at(int radius,int row){
 int dy=radius-row-1,dx=radius;
 while(dx>0&&dx*dx+dy*dy>radius*radius)dx--;
 return radius-dx;
}
static void frame(int x,int y,int w,int h,int radius,int r,int g,int b,int alpha,int thickness){
 if(w<2||h<2)return;
 if(radius*2>h)radius=h/2;if(radius*2>w)radius=w/2;
 for(int t=0;t<thickness;t++){
  int xx=x+t,yy=y+t,ww=w-2*t,hh=h-2*t,rr=radius-t;
  if(rr<1||ww<2||hh<2)break;
  line(xx+rr,yy,xx+ww-rr-1,yy,r,g,b,alpha);
  line(xx+rr,yy+hh-1,xx+ww-rr-1,yy+hh-1,r,g,b,alpha);
  line(xx,yy+rr,xx,yy+hh-rr-1,r,g,b,alpha);
  line(xx+ww-1,yy+rr,xx+ww-1,yy+hh-rr-1,r,g,b,alpha);
  int previous=rr;
  for(int i=0;i<rr;i++){
   int k=inset_at(rr,i);
   line(xx+k,yy+i,xx+previous,yy+i,r,g,b,alpha);
   line(xx+ww-previous-1,yy+i,xx+ww-k-1,yy+i,r,g,b,alpha);
   line(xx+k,yy+hh-i-1,xx+previous,yy+hh-i-1,r,g,b,alpha);
   line(xx+ww-previous-1,yy+hh-i-1,xx+ww-k-1,yy+hh-i-1,r,g,b,alpha);
   previous=k;
  }
 }
}
static void glass_alpha(int x,int y,int w,int h,int focus,int opacity){
 if(opacity>0)round_box(x,y,w,h,16,9,22,35,opacity);
 frame(x,y,w,h,16,focus?184:170,focus?239:204,focus?255:223,focus?240:128,focus?2:1);
}
static void glass(int x,int y,int w,int h,int focus){glass_alpha(x,y,w,h,focus,focus?79:53);}
static void diamond(int x,int y,int size,int r,int g,int b){
 color(r,g,b,255);
 for(int i=-size;i<=size;i++){
  int w=size-(i<0?-i:i);SDL_RenderDrawLine(renderer,x-w,y+i,x+w,y+i);
 }
 line(x-size,y,x+size,y,240,252,255,155);
 line(x,y-size,x,y+size,240,252,255,170);
 line(x-size,y,x,y-size,240,252,255,255);
 line(x,y-size,x+size,y,192,246,255,230);
}
static void dot(int x,int y,int radius,int r,int g,int b){
 round_box(x-radius,y-radius,radius*2,radius*2,radius,r,g,b,255);
}
static void icon(int x,int y,int kind,int active){
 int r=active?181:135,g=active?239:178,b=active?255:200;
 switch(kind){
 case 0: /* match radar */
  line(x-7,y,x+7,y,r,g,b,255);line(x,y-7,x,y+7,r,g,b,255);
  diamond(x,y,12,r,g,b);break;
 case 1: /* create */
  line(x-10,y,x+10,y,r,g,b,255);line(x,y-10,x,y+10,r,g,b,255);
  line(x-11,y-11,x+11,y-11,r,g,b,210);line(x-11,y+11,x+11,y+11,r,g,b,210);
  line(x-11,y-11,x-11,y+11,r,g,b,210);line(x+11,y-11,x+11,y+11,r,g,b,210);break;
 case 2: /* refresh */
  line(x-9,y-8,x+9,y-8,r,g,b,255);line(x+9,y-8,x+9,y+2,r,g,b,255);
  line(x+9,y+2,x+3,y-2,r,g,b,255);line(x+9,y+2,x+14,y-3,r,g,b,255);
  line(x+9,y+9,x-9,y+9,r,g,b,255);line(x-9,y+9,x-9,y-1,r,g,b,255);
  line(x-9,y-1,x-14,y+4,r,g,b,255);line(x-9,y-1,x-4,y+4,r,g,b,255);break;
 default:
  line(x-10,y-10,x+2,y-10,r,g,b,255);line(x-10,y-10,x-10,y+10,r,g,b,255);
  line(x-10,y+10,x+2,y+10,r,g,b,255);line(x-2,y,x+11,y,r,g,b,255);
  line(x+11,y,x+5,y-6,r,g,b,255);line(x+11,y,x+5,y+6,r,g,b,255);break;
 }
}
static void button_key(int x,int y,const char*key,const char*label){
 int w=key[1]?64:28;
 round_box(x,y,w,28,8,17,36,51,70);frame(x,y,w,28,8,170,203,224,120,1);
 title(x+6,y-2,15,key,w-9);
 muted(x+w+9,y-3,16,label);
}
static int thread_run(void*arg){
 Job*j=(Job*)arg;int r=-1;j->sent=0;j->peer_count=-1;
 switch(j->op){
 case START:r=api.pair(context);break;
 case POLL:r=api.poll(context);if(r==1&&api.refresh(context)<0)r=-1;break;
 case REFRESH:r=api.refresh(context);break;
 case MATCH:r=api.match(context);if(!r)r=api.refresh(context);break;
 case CREATE:r=api.create(context);if(!r)r=api.refresh(context);break;
 case JOIN:r=api.join(context,j->id);if(!r)r=api.refresh(context);break;
 case LEAVE:r=api.leave(context);if(!r)r=api.refresh(context);break;
 case LOGOUT:if(j->view.active_room[0])api.leave(context);r=api.logout(context);break;
 case ARENA_SYNC:r=api.read(context,j->peers,32);j->peer_count=r;break;
 case ARENA_TICK:
  r=api.send(context,j->seq,j->x,j->y);
  if(!r){j->sent=1;r=api.read(context,j->peers,32);j->peer_count=r;}
  break;
 }
 if(api.view(context,&j->view,sizeof j->view)<0)r=-1;
 j->rc=r;SDL_AtomicSet(&j->done,1);return 0;
}
static void run(int op,const char*id){
 if(worker)return;
 if(!net_ok||!api.handle){snprintf(notice,sizeof notice,"Network module unavailable; no fallback or system changes.");return;}
 if(!context){snprintf(notice,sizeof notice,"Open a local ARCADIA connection first.");return;}
 work.view=client;work.op=op;work.rc=-1;work.id[0]=0;work.seq=local.seq<2147483647?local.seq+1:2147483647;work.x=local.x;work.y=local.y;
 if(id)snprintf(work.id,sizeof work.id,"%s",id);
 SDL_AtomicSet(&work.done,0);worker=SDL_CreateThread(thread_run,"arcadia-http",&work);
 if(!worker)snprintf(notice,sizeof notice,"Could not create network worker.");
 else if(op!=ARENA_SYNC&&op!=ARENA_TICK)snprintf(notice,sizeof notice,"Connecting to ARCADIA...");
}
static void release_context(void){
 if(context){api.close(context);context=NULL;}memset(&client,0,sizeof client);
}
static void complete(void){
 if(!worker||!SDL_AtomicGet(&work.done))return;
 SDL_WaitThread(worker,NULL);worker=NULL;client=work.view;next_refresh=SDL_GetTicks()+25000;
 if(work.op==ARENA_SYNC||work.op==ARENA_TICK){
  next_tick=SDL_GetTicks()+200;
  if(work.sent)local.seq=work.seq;
  if(work.peer_count>=0){
   peer_count=work.peer_count;memcpy(peers,work.peers,(size_t)peer_count*sizeof *peers);
   for(int i=0;i<peer_count;i++)if(peers[i].id==client.user_id&&peers[i].seq>local.seq)local.seq=peers[i].seq;
   arena_needs_sync=0;
   snprintf(notice,sizeof notice,"Network snapshots live | %d active player%s",peer_count,peer_count==1?"":"s");
  }else{
   peer_count=0;
   snprintf(notice,sizeof notice,"Session: %.105s",client.error[0]?client.error:"read failed");
   next_tick=SDL_GetTicks()+1000;
   if(!strcmp(client.error,"state_sequence_conflict"))arena_needs_sync=1;
  }
  return;
 }
 if(work.op==LOGOUT){release_context();screen=SETUP;select_item=0;snprintf(notice,sizeof notice,"Signed out locally.");return;}
 if(work.rc<0){
  snprintf(notice,sizeof notice,"Connection: %.110s",client.error[0]?client.error:"request failed");
  if(work.op==POLL){if(client.connected){screen=HOME;select_item=0;}else next_poll=SDL_GetTicks()+5000;}
  return;
 }
 switch(work.op){
 case START:screen=PAIR;next_poll=SDL_GetTicks()+2500;snprintf(notice,sizeof notice,"Open the web portal and approve this code.");break;
 case POLL:if(work.rc==1){screen=HOME;select_item=0;snprintf(notice,sizeof notice,"Welcome, %s.",client.name);}
  else{next_poll=SDL_GetTicks()+2500;snprintf(notice,sizeof notice,"Waiting for account approval...");}break;
 case MATCH:case CREATE:case JOIN:
  arena_reset(&local);peer_count=0;arena_needs_sync=1;screen=ARENA;overlay.visible=0;next_tick=SDL_GetTicks();
  snprintf(notice,sizeof notice,"Joining original ARCADIA test arena.");break;
 case LEAVE:peer_count=0;arena_reset(&local);screen=HOME;overlay.visible=0;
  snprintf(notice,sizeof notice,"Left the room.");break;
 default:if(select_item>3+client.count)select_item=0;snprintf(notice,sizeof notice,"Network updated.");break;
 }
}
static void format_ip(char out[16]){unsigned a[4];for(int i=0;i<4;i++)a[i]=(unsigned)((ipdigits[i*3]-'0')*100+(ipdigits[i*3+1]-'0')*10+ipdigits[i*3+2]-'0');snprintf(out,16,"%u.%u.%u.%u",a[0]%1000,a[1]%1000,a[2]%1000,a[3]%1000);}
static void action(int b){
 if(screen==ARENA){
  if(b==OPTIONS){if(overlay.visible)arcadia_overlay_input(&overlay,ARC_OVERLAY_BACK);else arcadia_overlay_show(&overlay);return;}
  if(overlay.visible){
   ArcadiaOverlayInput input;
   switch(b){
    case UP:input=ARC_OVERLAY_UP;break;case DOWN:input=ARC_OVERLAY_DOWN;break;
    case LEFT:input=ARC_OVERLAY_LEFT;break;case RIGHT:input=ARC_OVERLAY_RIGHT;break;
    case X:input=ARC_OVERLAY_SELECT;break;case O:input=ARC_OVERLAY_BACK;break;
    default:return;
   }
   if(arcadia_overlay_input(&overlay,input)==ARC_OVERLAY_LOBBY)screen=HOME;
   return;
  }
  if(b==O){screen=HOME;return;}
  if(b==LEFT)arena_move(&local,-450,0);else if(b==RIGHT)arena_move(&local,450,0);
  else if(b==UP)arena_move(&local,0,-450);else if(b==DOWN)arena_move(&local,0,450);
  return;
 }
 if(worker)return;
 if(screen==SETUP){
  if(b==LEFT)digit=(digit+11)%12;else if(b==RIGHT)digit=(digit+1)%12;
  else if(b==UP)ipdigits[digit]=(char)('0'+(ipdigits[digit]-'0'+1)%10);
  else if(b==DOWN)ipdigits[digit]=(char)('0'+(ipdigits[digit]-'0'+9)%10);
  else if(b==X){unsigned a[4];for(int i=0;i<4;i++)a[i]=(unsigned)((ipdigits[i*3]-'0')*100+(ipdigits[i*3+1]-'0')*10+ipdigits[i*3+2]-'0');for(int i=0;i<4;i++)if(a[i]>255){snprintf(notice,sizeof notice,"Each IP group must be 000 to 255.");return;}char ip[16];format_ip(ip);if(!arc_local_host(ip)){snprintf(notice,sizeof notice,"Private local network IP required.");return;}if(!api.handle){snprintf(notice,sizeof notice,"Could not load ARCADIA network PRX.");return;}
 release_context();context=api.open(ip,8765);if(!context){snprintf(notice,sizeof notice,"Invalid local server or context unavailable.");return;}run(START,NULL);}
  else if(b==O)quit=1;
 }else if(screen==PAIR){if(b==X)run(POLL,NULL);else if(b==SQUARE)run(START,NULL);else if(b==O){screen=SETUP;release_context();}}
 else if(screen==HOME){int max=3+client.count;
  if(b==UP)select_item=(select_item+max)%(max+1);else if(b==DOWN)select_item=(select_item+1)%(max+1);
  else if(b==OPTIONS)run(REFRESH,NULL);
  else if(b==TRIANGLE&&client.active_room[0]){screen=ARENA;overlay.visible=0;arena_needs_sync=1;next_tick=SDL_GetTicks();}
  else if(b==O&&client.active_room[0])run(LEAVE,NULL);
  else if(b==X){if(select_item==0||select_item==1||select_item>=4){if(client.active_room[0]){snprintf(notice,sizeof notice,"Leave your current room with O before joining another.");return;}}
   if(select_item==0)run(MATCH,NULL);else if(select_item==1)run(CREATE,NULL);else if(select_item==2)run(REFRESH,NULL);else if(select_item==3)run(LOGOUT,NULL);else if(select_item-4<client.count)run(JOIN,client.rooms[select_item-4].id);}
 }}
static SDL_Texture*load(const char*path,int alpha){
 SDL_Surface*s=SDL_LoadBMP(path);if(!s)return NULL;
 SDL_Texture*t=SDL_CreateTextureFromSurface(renderer,s);SDL_FreeSurface(s);
 if(t&&alpha)SDL_SetTextureBlendMode(t,SDL_BLENDMODE_BLEND);
 return t;
}
static void nav_card(int i,int y,const char*label,const char*detail){
 int active=i==select_item;
 glass(56,y,450,67,active);
 round_box(68,y+11,45,45,12,14,36,54,active?73:34);frame(68,y+11,45,45,12,155,205,230,active?150:72,1);
 icon(90,y+33,i,active);
 title(128,y+3,23,label,350);
 muted(129,y+33,15,detail);
 if(active){line(472,y+27,481,y+33,180,244,255,255);line(481,y+33,472,y+39,180,244,255,255);}
}
static void footer(const char*mode){
 line(46,645,1234,645,180,207,226,95);
 type(55,653,17,0,notice,223,238,247,1157);
 type(55,681,14,0,mode,190,212,229,1160);
}
static void draw_header(void){
 line(46,88,1234,88,180,207,226,75);
 diamond(59,43,20,112,201,230);
 title(94,17,27,"ARCADIA",240);
 type(97,48,12,1,"NETWORK",149,183,200,140);
 round_box(938,23,291,42,14,8,20,35,68);frame(938,23,291,42,14,179,209,230,96,1);
 dot(958,44,5,api.handle?88:245,api.handle?220:172,api.handle?188:111);
 type(974,22,17,1,api.handle?"Module ready":"Module unavailable",218,237,247,245);
 if(worker){dot(1211,44,5,141,227,255);}
}
static void draw_home(void){
 char label[96];
 snprintf(label,sizeof label,"Welcome, %s",client.name);
 title(54,106,39,label,900);
 snprintf(label,sizeof label,"%d friends  /  ARCADIA demo network",client.friends);
 muted(57,161,19,label);
 type(58,201,15,1,"QUICK ACTIONS",135,201,223,320);
 nav_card(0,232,"Find a match","Join an open game session");
 nav_card(1,309,"Create lobby","Host your own private-network room");
 nav_card(2,386,"Refresh","Update rooms and presence");
 nav_card(3,463,"Sign out","Disconnect your ARCADIA account");
 if(client.active_room[0]){
  snprintf(label,sizeof label,"Room %.12s",client.active_room);
  type(58,541,17,1,label,155,228,248,440);
  button_key(58,580,"TRI","Arena");button_key(246,580,"O","Leave room");
 }else{
  button_key(58,570,"X","Select");button_key(189,570,"OPT","Refresh");
  muted(58,608,14,"D-pad to navigate");
 }
 title(550,195,27,"Live rooms",370);
 snprintf(label,sizeof label,"%d available",client.count);
 type(813,202,17,1,label,172,218,237,164);
 line(550,241,980,241,91,139,161,185);
 int start=select_item>=4&&select_item-4>=5?select_item-8:0;
 if(!client.count){
  title(557,282,25,"No live rooms yet",580);
  muted(557,324,18,"Create a lobby to get started.");
 }
 for(int i=start;i<client.count&&i<start+5;i++){
  int y=261+(i-start)*67;ArcadiaRoomView*r=&client.rooms[i];
  int active=i+4==select_item;
  glass_alpha(550,y,448,57,active,active?116:96);
  diamond(580,y+29,10,active?161:92,active?236:169,active?255:199);
  type(605,y+2,21,1,r->name,242,250,255,288);
  snprintf(label,sizeof label,"%d / %d players",r->players,r->capacity);
  muted(605,y+29,14,label);
  int count=r->capacity>0?r->players*96/r->capacity:0;if(count>96)count=96;if(count<0)count=0;
  round_box(874,y+25,96,6,3,222,242,255,85);
  if(count)round_box(874,y+25,count,6,3,122,219,238,255);
  
 }
 footer("PS4 development preview  /  Trusted local network");
}
static void draw_setup(void){
 title(55,113,46,"Connect your console",720);
 muted(58,177,20,"Enter the local IP address of your ARCADIA server.");
 glass(54,235,702,297,0);
 type(76,254,16,1,"SERVER ADDRESS",154,205,225,400);
 for(int i=0;i<12;i++){
  int x=76+i*45+(i/3)*15;char ch[2]={ipdigits[i],0};
  if(i&&i%3==0)title(x-12,302,24,".",13);
  glass(x,296,41,59,i==digit);
  type(x+10,301,30,1,ch,242,251,255,32);
 }
 muted(77,370,16,"Port 8765  /  Private IPv4 only");
 glass_alpha(76,422,253,62,1,96);
 type(95,434,25,1,"Connect and link",221,250,255,230);
 button_key(58,570,"X","Connect");button_key(203,570,"O","Exit");
 muted(58,610,15,"Left / Right: select digit     Up / Down: change");
 footer("PS4 development preview  /  Trusted local network");
}
static void draw_pair(void){
 title(55,113,48,"Link your account",710);
 muted(58,177,19,"Open ARCADIA on your phone or computer.");
 glass(54,234,705,300,0);
 type(76,252,16,1,"PAIRING CODE",154,205,225,400);
 for(int i=0;i<6;i++){
  int x=76+i*83;char ch[2]={client.code[i]?client.code[i]:'-',0};
  glass(x,297,71,74,0);
  type(x+19,301,43,1,ch,220,249,255,54);
 }
 type(76,391,18,0,"Open your profile and select Link PS4 console.",206,223,235,655);
 muted(76,435,16,"Approve this code to connect your console.");
 button_key(58,574,"X","Check");button_key(190,574,"SQ","New code");button_key(399,574,"O","Back");
 footer("PS4 development preview  /  Never enter your PSN password");
}
/* Renderer adapter: the portable overlay only emits bounded drawing commands.
 * It never clears, presents or owns the SDL renderer. */
static void overlay_panel(void *u,int x,int y,int w,int h,int focus,int a){(void)u;glass_alpha(x,y,w,h,focus,a);}
static void overlay_text(void *u,int x,int y,int size,int bold,const char *s,int r,int g,int b,int max){(void)u;type(x,y,size,bold,s,r,g,b,max);}
static void overlay_line(void *u,int x,int y,int x2,int y2,int r,int g,int b,int a){(void)u;line(x,y,x2,y2,r,g,b,a);}
static const ArcadiaOverlayPainter overlay_painter={NULL,overlay_panel,overlay_text,overlay_line};
static void draw_arena(void){
 char label[96];
 if(!overlay.visible){
  title(55,103,40,"Live session",780);
  snprintf(label,sizeof label,"Room %.12s   /   Original ARCADIA demo",client.active_room);
  muted(58,157,17,label);
 }
 glass(54,195,826,380,0);
 round_box(66,206,802,358,13,5,15,27,30);
 for(int i=0;i<=10;i++){
  line(84+i*78,209,84+i*78,557,71,109,131,64);
  line(69,210+i*34,866,210+i*34,71,109,131,64);
 }
 for(int i=0;i<peer_count;i++)if(peers[i].id!=client.user_id){
  int x=arena_canvas_x(peers[i].x),y=arena_canvas_y(peers[i].y)+8;
  diamond(x,y,10,83,220,193);snprintf(label,sizeof label,"P%d",peers[i].id);
  if(!overlay.visible)type(x+14,y-16,15,1,label,136,246,217,65);
 }
 int mx=arena_canvas_x(local.x),my=arena_canvas_y(local.y)+8;
 diamond(mx,my,13,126,200,249);
 if(!overlay.visible)type(mx+17,my-19,16,1,"YOU",225,250,255,80);
 if(!overlay.visible){
 glass(900,195,327,380,0);
 type(922,210,15,1,"ACTIVE SESSION",141,204,224,280);
 snprintf(label,sizeof label,"%d",peer_count);
 title(920,237,62,label,280);muted(923,313,17,"Live player snapshots");
 line(922,354,1206,354,67,108,131,160);
 muted(923,369,16,"PROFILE");
 type(923,394,24,1,client.name,235,248,255,280);
 muted(923,447,16,"NETWORK MODULE");
 dot(930,488,5,api.handle?88:245,api.handle?220:172,api.handle?188:111);
 type(943,473,18,1,api.handle?"Ready":"Unavailable",186,238,242,245);
 button_key(58,598,"OPT","Session panel");button_key(338,598,"O","Lobby");muted(553,600,16,"D-pad to move");
 }
 arcadia_overlay_draw(&overlay,&overlay_painter,&client,peer_count);
 footer("PS4 development preview  /  Original demo, not commercial game support");
}
/* Only the local standalone test host paints a scene. UI drawing does not
 * clear the target or paint a full-screen opaque sheet. A real system-shell
 * integration would be separate work, not implied by alpha composition. */
static void draw_ui_layers(void){
 draw_header();
 switch(screen){case SETUP:draw_setup();break;case PAIR:draw_pair();break;case ARENA:draw_arena();break;default:draw_home();}
}
static void draw(void){
 color(3,8,14,255);SDL_RenderClear(renderer);
 if(hero){SDL_Rect dst={0,0,W,H};SDL_RenderCopy(renderer,hero,NULL,&dst);}
 draw_ui_layers();
}
int main(int argc,char**argv){(void)argc;(void)argv;
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK)!=0)return 1;
 net_ok=arc_net_init()>=0;
 #ifdef ARCADIA_PS4
 if(bridge_load(&api,"/app0/sce_module/arcadia_network.prx")<0)snprintf(notice,sizeof notice,"ARCADIA PRX failed to load on this console.");
 #else
 if(bridge_load(&api,"./arcadia_network.so")<0)snprintf(notice,sizeof notice,"ARCADIA test module missing or incompatible.");
 #endif
 arcadia_overlay_init(&overlay);arena_reset(&local);
 SDL_Window*w=SDL_CreateWindow("ARCADIA Network",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,W,H,0);if(!w){SDL_Quit();return 2;}
 SDL_Surface*surface=SDL_GetWindowSurface(w);if(!surface){SDL_DestroyWindow(w);SDL_Quit();return 3;}
 renderer=SDL_CreateSoftwareRenderer(surface);if(!renderer){SDL_DestroyWindow(w);SDL_Quit();return 4;}
 SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
 #ifdef ARCADIA_PS4
 font=load("/app0/assets/font.bmp",1);hero=load("/app0/assets/hero.bmp",0);
 #else
 font=load("assets/font.bmp",1);hero=load("assets/hero.bmp",0);
 #endif
 if(!font){SDL_DestroyRenderer(renderer);SDL_DestroyWindow(w);SDL_Quit();return 5;}
 SDL_Joystick*pad=SDL_NumJoysticks()>0?SDL_JoystickOpen(0):NULL;
 while(!quit){SDL_Event e;while(SDL_PollEvent(&e)){if(e.type==SDL_QUIT&&!worker)quit=1;
 if(e.type==SDL_JOYBUTTONDOWN)action(e.jbutton.button);
 if(e.type==SDL_KEYDOWN&&(!e.key.repeat||screen==ARENA)){switch(e.key.keysym.sym){case SDLK_UP:action(UP);break;case SDLK_DOWN:action(DOWN);break;case SDLK_LEFT:action(LEFT);break;case SDLK_RIGHT:action(RIGHT);break;case SDLK_RETURN:action(X);break;case SDLK_ESCAPE:action(O);break;case SDLK_r:action(OPTIONS);break;case SDLK_s:action(SQUARE);break;case SDLK_t:action(TRIANGLE);break;default:break;}}}
 complete();if(screen==PAIR&&!worker&&SDL_GetTicks()>=next_poll)run(POLL,NULL);
 if(screen==HOME&&!worker&&SDL_GetTicks()>=next_refresh)run(REFRESH,NULL);
 if(screen==ARENA&&!worker&&SDL_GetTicks()>=next_tick&&local.seq<2147483646)
  run(arena_needs_sync?ARENA_SYNC:ARENA_TICK,NULL);
 draw();SDL_UpdateWindowSurface(w);SDL_Delay(16);}
 if(worker)SDL_WaitThread(worker,NULL);
 release_context();bridge_unload(&api);
 if(pad)SDL_JoystickClose(pad);
 if(hero)SDL_DestroyTexture(hero);SDL_DestroyTexture(font);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(w);SDL_Quit();return 0;}
