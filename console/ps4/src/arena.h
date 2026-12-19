#ifndef ARCADIA_ARENA_H
#define ARCADIA_ARENA_H
#include <stdint.h>
typedef struct {int x,y,seq;} ArenaLocal;
void arena_reset(ArenaLocal *a);
void arena_move(ArenaLocal *a,int dx,int dy);
int arena_canvas_x(int x);
int arena_canvas_y(int y);
#endif
