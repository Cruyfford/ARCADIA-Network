#include "../src/bridge.h"
#include "../src/arena.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc,char **argv){
 if(argc!=4)return 2;
 ArcadiaBridge b={0};
 assert(bridge_load(&b,argv[2])<0&&!b.handle);
 assert(bridge_load(&b,argv[1])==0&&b.version()==ARCADIA_NET_ABI);
 assert(bridge_load(&b,argv[1])<0);
 unsigned port=(unsigned)atoi(argv[3]);
 ArcadiaNetwork *a=b.open("127.0.0.1",port),*c=b.open("127.0.0.1",port);
 assert(a&&c);ArcadiaView va={0},vc={0};
 assert(b.pair(a)==0&&b.pair(c)==0);
 assert(b.view(a,&va,sizeof va)==0&&b.view(c,&vc,sizeof vc)==0);
 assert(b.view(a,&va,1)<0);
 printf("%s %s\n",va.code,vc.code);fflush(stdout);
 if(getchar()==EOF)return 3;
 assert(b.poll(a)==1&&b.poll(c)==1);
 assert(b.refresh(a)==0&&b.refresh(c)==0);
 assert(b.create(a)==0&&b.refresh(a)==0&&b.view(a,&va,sizeof va)==0);
 assert(va.connected&&va.user_id>0&&va.active_room[0]&&va.count==1&&va.rooms[0].is_owner);
 assert(b.join(c,va.active_room)==0&&b.refresh(c)==0&&b.view(c,&vc,sizeof vc)==0);
 assert(strcmp(va.active_room,vc.active_room)==0&&vc.connected);
 ArenaLocal pos;arena_reset(&pos);arena_move(&pos,-9000,9000);
 assert(pos.x==0&&pos.y==10000);
 assert(arena_canvas_x(0)<arena_canvas_x(10000)&&arena_canvas_y(0)<arena_canvas_y(10000));
 assert(b.send(a,1,pos.x,pos.y)==0&&b.send(c,1,4000,3000)==0);
 ArcadiaPeerState peers[32];assert(b.read(a,peers,32)==2&&b.read(c,peers,32)==2);
 int first=0,second=0;
 for(int i=0;i<2;i++){
   if(peers[i].id==va.user_id)first=(peers[i].x==0&&peers[i].y==10000);
   if(peers[i].id==vc.user_id)second=(peers[i].x==4000&&peers[i].y==3000);
 }
 assert(first&&second);
 assert(b.leave(c)==0&&b.leave(a)==0);
 assert(b.logout(a)==0&&b.logout(c)==0);
 b.close(a);b.close(c);bridge_unload(&b);assert(!b.handle);
 puts("PASS: dynamic host binding, ABI gate, linked accounts, lobby, movement and unload");
 return 0;
}
