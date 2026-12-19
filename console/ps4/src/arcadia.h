#ifndef ARCADIA_CLIENT_H
#define ARCADIA_CLIENT_H
#include <stddef.h>
#define ARC_MAX_ROOMS 24
#define ARC_MAX_PEERS 32
typedef struct { int id,seq,x,y; } ArcPeerState;
typedef struct { char id[13],name[65]; int players,capacity,is_owner; } ArcRoom;
typedef struct {
    char host[16], code[7], secret[65], token[65], name[25], error[128], active_room[13];
    unsigned port; int user_id; ArcRoom rooms[ARC_MAX_ROOMS]; int count, friends;
} ArcClient;
int arc_local_host(const char *host);
int arc_net_init(void);
void arc_init(ArcClient *c,const char *host,unsigned port);
int arc_pair_start(ArcClient *c);
int arc_pair_poll(ArcClient *c); /* 1=approved, 0=pending, -1=error */
int arc_refresh(ArcClient *c);
int arc_create(ArcClient *c);
int arc_match(ArcClient *c);
int arc_join(ArcClient *c,const char *id);
int arc_leave(ArcClient *c);
int arc_logout(ArcClient *c);
int arc_state_send(ArcClient *c,int seq,int x,int y);
int arc_state_read(ArcClient *c,ArcPeerState *out,size_t capacity);
#endif
