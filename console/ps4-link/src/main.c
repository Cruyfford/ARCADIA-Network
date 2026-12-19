#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <orbis/UserService.h>
#include "link.h"
#include "font_metrics.h"
#define W 1280
#define H 720
static void text(SDL_Renderer *r,SDL_Texture *font,int x,int y,int size,int bold,const char *str){
 for(int pass=0;pass<2;pass++){
  int px=x;
  SDL_SetTextureColorMod(font,pass?240:4,pass?249:10,pass?255:20);
  SDL_SetTextureAlphaMod(font,pass?255:200);
  for(const char *p=str;*p;p++){
   unsigned v=(unsigned char)*p;int n=(v>=32&&v<=126)?(int)v-32:'?'-32;
   int advance=(ui_advances[bold?1:0][n]*size+UI_FONT_PX/2)/UI_FONT_PX;
   if(px+advance>W-75)break;
   SDL_Rect src={(n%16)*UI_CELL_W,((n/16)+(bold?6:0))*UI_CELL_H,UI_CELL_W,UI_CELL_H};
   SDL_Rect dst={px+(pass?0:1),y+(pass?0:2),UI_CELL_W*size/UI_FONT_PX,UI_CELL_H*size/UI_FONT_PX};
   SDL_RenderCopy(r,font,&src,&dst);px+=advance;
  }
 }
}
static SDL_Texture *load(SDL_Renderer *r,const char *path){
 SDL_Surface *s=SDL_LoadBMP(path);if(!s)return NULL;
 SDL_Texture *t=SDL_CreateTextureFromSurface(r,s);SDL_FreeSurface(s);return t;
}
int main(void){
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK)!=0)return 1;
 SDL_Window *w=SDL_CreateWindow("ARCADIA Shell Link",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,W,H,0);
 if(!w){SDL_Quit();return 2;}
 SDL_Surface *s=SDL_GetWindowSurface(w);SDL_Renderer *r=s?SDL_CreateSoftwareRenderer(s):NULL;
 if(!r){SDL_DestroyWindow(w);SDL_Quit();return 3;}
 SDL_Texture *font=load(r,"/app0/assets/font.bmp");SDL_Texture *hero=load(r,"/app0/assets/hero.bmp");
 if(!font){if(hero)SDL_DestroyTexture(hero);SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();return 4;}
 SDL_SetTextureBlendMode(font,SDL_BLENDMODE_BLEND);SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
 SDL_Joystick *pad=SDL_NumJoysticks()>0?SDL_JoystickOpen(0):NULL;
 char detail[128]="Install ARCADIA Network v0.6.3 before testing.";
 char version_line[176];
 ArcadiaCompatibility fw=arcadia_link_firmware();
 if(fw.group==ARCADIA_FW_UNKNOWN)snprintf(version_line,sizeof version_line,"Reported firmware: unavailable / capability test still available");
 else snprintf(version_line,sizeof version_line,"Reported %u.%02u  /  %s",fw.major,fw.minor,arcadia_firmware_group_name(fw.group));
 char capability[128]="Triangle: check launch capabilities without opening ARCADIA.";
 int quit=0,requested=0;
 /* SDL may already own the service. A second initialization can report
    already-initialized, which is fine; the real query determines availability. */
 OrbisUserServiceInitializeParams params={ORBIS_KERNEL_PRIO_FIFO_NORMAL};
 (void)sceUserServiceInitialize(&params);
 while(!quit){
  SDL_Event e;
  while(SDL_PollEvent(&e)){
   if(e.type==SDL_QUIT)quit=1;
   int select=(e.type==SDL_JOYBUTTONDOWN&&e.jbutton.button==0)||(e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_RETURN);
   int back=(e.type==SDL_JOYBUTTONDOWN&&e.jbutton.button==1)||(e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_ESCAPE);
   if(back)quit=1;
   int check=(e.type==SDL_JOYBUTTONDOWN&&e.jbutton.button==3)||(e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_t);
   if(check&&!quit&&!requested){
    ArcadiaLinkProbe p=arcadia_link_probe();
    snprintf(capability,sizeof capability,"User %s / Module %s / Export %s / 0x%08X",
             p.user_ok?"OK":"--",p.module_ok?"OK":"--",p.symbol_ok?"OK":"--",(unsigned)(p.user_ok?p.native_rc:p.user_rc));
    snprintf(detail,sizeof detail,"%s",p.user_ok&&p.module_ok&&p.symbol_ok?"Capabilities found; physical compatibility still unverified.":"Capabilities missing; do not modify system settings.");
   }
   if(select&&!quit&&!requested){
    ArcadiaLinkResult result=arcadia_link_ps4(1);
    if(result.status==ARC_LINK_ACCEPTED){
     requested=1;
     snprintf(detail,sizeof detail,"Launch accepted (0x%08X). Confirm ARCADIA opens.",(unsigned)result.native_rc);
    }else if(result.status==ARC_LINK_USER_ERROR){
     snprintf(detail,sizeof detail,"Foreground user unavailable: 0x%08X. Press X to retry.",(unsigned)result.native_rc);
    }else{
     snprintf(detail,sizeof detail,"Launch error: 0x%08X. Check install; press X to retry.",(unsigned)result.native_rc);
    }
   }
  }
  SDL_SetRenderDrawColor(r,4,11,21,255);SDL_RenderClear(r);
  if(hero){SDL_Rect d={0,0,W,H};SDL_RenderCopy(r,hero,NULL,&d);}
  SDL_Rect panel={54,115,1080,464};
  SDL_SetRenderDrawColor(r,8,20,33,96);SDL_RenderFillRect(r,&panel);
  SDL_SetRenderDrawColor(r,164,225,249,165);SDL_RenderDrawRect(r,&panel);
  text(r,font,79,137,19,1,"ARCADIA NETWORK");
  text(r,font,78,177,46,1,"Shell Link");
  text(r,font,80,255,21,0,version_line);
  text(r,font,80,302,19,0,capability);
  SDL_Rect button={80,366,435,74};SDL_SetRenderDrawColor(r,16,40,61,72);SDL_RenderFillRect(r,&button);
  SDL_SetRenderDrawColor(r,180,240,255,225);SDL_RenderDrawRect(r,&button);
  text(r,font,98,379,26,1,requested?"Launch request accepted":"X   Open ARCADIA Network");
  text(r,font,80,477,19,0,detail);
  text(r,font,80,525,16,0,"Device verification pending. No system patches or PSN changes.");
  text(r,font,79,610,20,0,"Triangle  Probe     /     O  Exit");
  SDL_UpdateWindowSurface(w);SDL_Delay(16);
 }
 if(pad)SDL_JoystickClose(pad);if(hero)SDL_DestroyTexture(hero);
 SDL_DestroyTexture(font);SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();return 0;
}
