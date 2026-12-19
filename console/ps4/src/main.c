/* ARCADIA Network original TV companion, OpenOrbis SDL2. */
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "arcadia.h"
#include "bridge.h"
#include "arena.h"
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
static int peer_count=0,overlay=0,arena_needs_sync=1;
static uint32_t next_tick=0;
static Job work;
static int screen=SETUP,select_item=0,digit=0,quit=0,net_ok=0;
static char ipdigits[]="192168001100";
static char notice[145]="Set the IP address of your own ARCADIA server.";
static uint32_t next_poll=0,next_refresh=0;
static void color(int r,int g,int b,int a){SDL_SetRenderDrawColor(renderer,r,g,b,a);}
static void box(int x,int y,int w,int h,int r,int g,int b,int a){SDL_Rect d={x,y,w,h};color(r,g,b,a);SDL_RenderFillRect(renderer,&d);}
static void text(int x,int y,int scale,const char*s,int r,int g,int b){if(!font)return;
 SDL_SetTextureColorMod(font,r,g,b);
 for(;*s;s++){unsigned int v=(unsigned char)*s;int n=(v>=32&&v<=126)?(int)v-32:'?'-32;SDL_Rect src={(n%16)*40,(n/16)*48,40,48},dst={x,y,40*scale/100,48*scale/100};SDL_RenderCopy(renderer,font,&src,&dst);x+=22*scale/100;if(x>W-42)break;}}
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
  arena_reset(&local);peer_count=0;arena_needs_sync=1;screen=ARENA;overlay=0;next_tick=SDL_GetTicks();
  snprintf(notice,sizeof notice,"Joining original ARCADIA test arena.");break;
 case LEAVE:peer_count=0;arena_reset(&local);screen=HOME;overlay=0;
  snprintf(notice,sizeof notice,"Left the room.");break;
 default:if(select_item>3+client.count)select_item=0;snprintf(notice,sizeof notice,"Network updated.");break;
 }
}
static void format_ip(char out[16]){unsigned a[4];for(int i=0;i<4;i++)a[i]=(unsigned)((ipdigits[i*3]-'0')*100+(ipdigits[i*3+1]-'0')*10+ipdigits[i*3+2]-'0');snprintf(out,16,"%u.%u.%u.%u",a[0]%1000,a[1]%1000,a[2]%1000,a[3]%1000);}
static void action(int b){
 if(screen==ARENA){
  if(b==OPTIONS){overlay=!overlay;return;}
  if(b==O){overlay=0;screen=HOME;return;}
  if(!overlay){
   if(b==LEFT)arena_move(&local,-450,0);else if(b==RIGHT)arena_move(&local,450,0);
   else if(b==UP)arena_move(&local,0,-450);else if(b==DOWN)arena_move(&local,0,450);
  }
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
  else if(b==TRIANGLE&&client.active_room[0]){screen=ARENA;overlay=0;arena_needs_sync=1;next_tick=SDL_GetTicks();}
  else if(b==O&&client.active_room[0])run(LEAVE,NULL);
  else if(b==X){if(select_item==0||select_item==1||select_item>=4){if(client.active_room[0]){snprintf(notice,sizeof notice,"Leave your current room with O before joining another.");return;}}
   if(select_item==0)run(MATCH,NULL);else if(select_item==1)run(CREATE,NULL);else if(select_item==2)run(REFRESH,NULL);else if(select_item==3)run(LOGOUT,NULL);else if(select_item-4<client.count)run(JOIN,client.rooms[select_item-4].id);}
 }}
static SDL_Texture*load(const char*path,int keyed){SDL_Surface*s=SDL_LoadBMP(path);if(!s)return NULL;if(keyed)SDL_SetColorKey(s,SDL_TRUE,SDL_MapRGB(s->format,255,0,255));SDL_Texture*t=SDL_CreateTextureFromSurface(renderer,s);SDL_FreeSurface(s);return t;}
static void draw_button(int i,int y,const char*label){int selected=i==select_item;
 box(70,y,440,48,selected?98:25,selected?68:29,selected?170:49,230);
 if(selected)box(70,y,5,48,213,190,255,255);
 text(88,y+6,82,label,255,255,255);}
static void draw(void){color(9,11,20,255);SDL_RenderClear(renderer);
 if(hero){SDL_Rect dst={0,0,W,H};SDL_RenderCopy(renderer,hero,NULL,&dst);}box(0,0,W,H,7,9,18,145);box(0,0,W,82,10,12,22,230);box(0,80,W,2,153,118,244,200);
 text(68,13,115,"ARCADIA  NETWORK",246,242,255);text(1000,25,68,"PRX TEST HOST",193,178,237);
 box(48,103,1184,520,12,15,27,218);
 if(screen==SETUP){text(83,124,125,"CONNECT YOUR PS4",255,255,255);text(85,201,75,"Enter your PC's local IPv4 address (port 8765).",211,204,236);
 for(int i=0;i<12;i++){int x=90+i*54+(i/3)*19;char ch[2]={ipdigits[i],0};if(i&&i%3==0)text(x-24,278,115,".",181,156,241);
  box(x,262,49,73,i==digit?105:27,i==digit?75:31,i==digit?182:49,245);text(x+9,272,120,ch,255,255,255);}
 text(90,359,77,"Left / Right: select digit   Up / Down: change",206,197,236);text(90,424,85,"X  Connect and link console",225,213,255);
 }else if(screen==PAIR){text(83,127,125,"LINK CONSOLE",255,255,255);
 text(85,207,75,"Sign in on the ARCADIA web portal.",218,214,240);text(85,246,75,"Open your profile, select Link PS4 console.",218,214,240);
 char code[16];snprintf(code,sizeof code,"%c %c %c %c %c %c",client.code[0],client.code[1],client.code[2],client.code[3],client.code[4],client.code[5]);text(85,310,170,code,212,185,255);
 text(85,450,78,"X  Check status   Square  New code   O  Back",225,213,255);
 }else if(screen==ARENA){
 char label[80];text(78,116,100,"ARCADIA  |  LIVE SESSION",249,246,255);
 snprintf(label,sizeof label,"Room %.12s",client.active_room);text(80,159,62,label,188,176,232);
 box(80,200,794,354,16,24,43,245);
 for(int i=0;i<=10;i++){box(84+i*78,200,1,354,81,89,131,110);box(80,202+i*34,794,1,81,89,131,110);}
 for(int i=0;i<peer_count;i++)if(peers[i].id!=client.user_id){
  int x=arena_canvas_x(peers[i].x),y=arena_canvas_y(peers[i].y);
  box(x-9,y-9,18,18,74,224,203,255);box(x-13,y-13,26,2,134,255,232,150);
  snprintf(label,sizeof label,"P%d",peers[i].id);text(x+11,y-20,55,label,132,253,225);
 }
 int mx=arena_canvas_x(local.x),my=arena_canvas_y(local.y);
 box(mx-11,my-11,22,22,203,160,255,255);box(mx-15,my-15,30,2,242,220,255,255);
 text(mx+12,my-24,60,"YOU",245,235,255);
 box(899,200,304,354,24,29,49,235);
 text(917,215,72,"NETWORK",211,189,255);
 snprintf(label,sizeof label,"%d live snapshots",peer_count);text(917,258,63,label,233,229,248);
 text(917,301,60,"Your profile",186,179,226);text(917,334,70,client.name,255,255,255);
 text(917,392,61,"Plugin module",191,181,226);text(917,425,62,api.handle?"LOADED":"UNAVAILABLE",132,244,210);
 text(80,581,62,"D-pad Move   OPTIONS Session panel   O Back to lobby",219,210,247);
 if(overlay){
  box(0,82,W,546,7,9,19,190);box(267,151,746,380,23,25,45,251);box(267,151,746,4,180,144,245,255);
  text(298,177,103,"SESSION PANEL",249,246,255);text(300,250,73,client.name,222,204,255);
  snprintf(label,sizeof label,"Room %.12s  |  %d active",client.active_room,peer_count);
  text(300,298,70,label,220,215,243);
  snprintf(label,sizeof label,"Friends: %d",client.friends);text(300,350,70,label,220,215,243);
  text(300,437,62,"OPTIONS Close panel   O Back to lobby",194,183,232);
 }
 }else{char greet[100],count[80];snprintf(greet,sizeof greet,"WELCOME, %s",client.name);text(76,118,107,greet,255,255,255);
 snprintf(count,sizeof count,"Friends: %d   |   Arcadia Demo",client.friends);text(78,173,77,count,196,184,236);
 draw_button(0,232,"Find a match");draw_button(1,286,"Create PS4 lobby");draw_button(2,340,"Refresh rooms");draw_button(3,394,"Sign out");
 if(client.active_room[0]){snprintf(count,sizeof count,"Current room: %s",client.active_room);text(78,478,70,count,208,188,255);text(78,515,70,"Triangle  Arena   O  Leave",230,217,255);}
 text(570,177,90,"LIVE ROOMS",235,225,255);
 int start=select_item>=4&&select_item-4>=5?select_item-8:0;
 if(!client.count)text(575,245,74,"No live rooms yet.",187,179,214);
 for(int i=start;i<client.count&&i<start+5;i++){int y=229+(i-start)*67;ArcadiaRoomView*r=&client.rooms[i];char summary[40],name[30];snprintf(name,sizeof name,"%.29s",r->name);box(565,y,610,60,i+4==select_item?73:24,i+4==select_item?51:27,i+4==select_item?132:43,232);
 text(580,y+4,78,name,255,255,255);snprintf(summary,sizeof summary,"%d / %d players",r->players,r->capacity);text(581,y+31,54,summary,205,188,246);}
 text(76,575,65,"D-pad  Navigate    X  Select    OPTIONS  Refresh",184,178,216);
 }
 box(0,634,W,86,10,12,23,235);text(66,644,65,notice,226,211,255);text(66,679,62,"Trusted LAN development only  |  Commercial game support not implemented",177,172,202);
 if(worker)box(1230,28,15,15,194,167,255,255);
}
int main(int argc,char**argv){(void)argc;(void)argv;
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK)!=0)return 1;
 net_ok=arc_net_init()>=0;
 #ifdef ARCADIA_PS4
 if(bridge_load(&api,"/app0/sce_module/arcadia_network.prx")<0)snprintf(notice,sizeof notice,"ARCADIA PRX failed to load on this console.");
 #else
 if(bridge_load(&api,"./arcadia_network.so")<0)snprintf(notice,sizeof notice,"ARCADIA test module missing or incompatible.");
 #endif
 arena_reset(&local);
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
