#include "arena.h"
static int clamp(int value){return value<0?0:value>10000?10000:value;}
void arena_reset(ArenaLocal *a){*a=(ArenaLocal){5000,5000,0};}
void arena_move(ArenaLocal *a,int dx,int dy){a->x=clamp(a->x+dx);a->y=clamp(a->y+dy);}
int arena_canvas_x(int x){return 84+clamp(x)*786/10000;}
int arena_canvas_y(int y){return 202+clamp(y)*348/10000;}
