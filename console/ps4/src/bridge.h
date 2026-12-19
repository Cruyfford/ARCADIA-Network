#ifndef ARCADIA_BRIDGE_H
#define ARCADIA_BRIDGE_H
#include "../../ps4-plugin/src/network.h"
typedef struct {
    void *handle;
    uint32_t (*version)(void);
    ArcadiaNetwork *(*open)(const char *,unsigned);
    void (*close)(ArcadiaNetwork *);
    int (*pair)(ArcadiaNetwork *);
    int (*poll)(ArcadiaNetwork *);
    int (*refresh)(ArcadiaNetwork *);
    int (*view)(const ArcadiaNetwork *,ArcadiaView *,size_t);
    int (*match)(ArcadiaNetwork *);
    int (*create)(ArcadiaNetwork *);
    int (*join)(ArcadiaNetwork *,const char *);
    int (*leave)(ArcadiaNetwork *);
    int (*send)(ArcadiaNetwork *,int,int,int);
    int (*read)(ArcadiaNetwork *,ArcadiaPeerState *,size_t);
    int (*logout)(ArcadiaNetwork *);
} ArcadiaBridge;
int bridge_load(ArcadiaBridge *b,const char *path);
void bridge_unload(ArcadiaBridge *b);
#endif
