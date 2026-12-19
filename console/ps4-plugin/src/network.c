#include <stdlib.h>
#include <string.h>
#include "network.h"
#include "arcadia.h"

#define API __attribute__((visibility("default")))
struct ArcadiaNetwork { ArcClient client; };

API ArcadiaNetwork *arcadia_net_open(const char *host,unsigned port) {
    if(!host || strlen(host)>15 || strspn(host,"0123456789.")!=strlen(host) ||
       !arc_local_host(host) || port<1 || port>65535) return NULL;
    ArcadiaNetwork *ctx=calloc(1,sizeof *ctx);
    if(ctx) arc_init(&ctx->client,host,port);
    return ctx;
}
API void arcadia_net_close(ArcadiaNetwork *ctx) {
    if(!ctx)return;
    /* Wipe the local pairing/session material without a blocking unload hook. */
    volatile unsigned char *p=(volatile unsigned char *)ctx;
    for(size_t i=0;i<sizeof *ctx;i++)p[i]=0;
    free(ctx);
}
API int arcadia_net_pair(ArcadiaNetwork *ctx) {
    if(!ctx || ctx->client.token[0])return -1;
    return arc_pair_start(&ctx->client);
}
API int arcadia_net_poll(ArcadiaNetwork *ctx) {
    return ctx?arc_pair_poll(&ctx->client):-1;
}
API int arcadia_net_refresh(ArcadiaNetwork *ctx) {
    return ctx?arc_refresh(&ctx->client):-1;
}
API const char *arcadia_net_code(const ArcadiaNetwork *ctx) {
    return ctx?ctx->client.code:"";
}
API const char *arcadia_net_error(const ArcadiaNetwork *ctx) {
    return ctx?ctx->client.error:"Invalid context";
}
API const char *arcadia_net_name(const ArcadiaNetwork *ctx) {
    return ctx?ctx->client.name:"";
}
API const char *arcadia_net_room(const ArcadiaNetwork *ctx) {
    return ctx?ctx->client.active_room:"";
}
API int arcadia_net_id(const ArcadiaNetwork *ctx) {
    return ctx?ctx->client.user_id:0;
}
API int arcadia_net_match(ArcadiaNetwork *ctx) {
    if(!ctx||ctx->client.active_room[0])return -1;
    return arc_match(&ctx->client);
}
API int arcadia_net_join(ArcadiaNetwork *ctx,const char *room_id) {
    if(!ctx||!room_id||ctx->client.active_room[0])return -1;
    return arc_join(&ctx->client,room_id);
}
API int arcadia_net_leave(ArcadiaNetwork *ctx) {
    return ctx?arc_leave(&ctx->client):-1;
}
API int arcadia_net_send(ArcadiaNetwork *ctx,int seq,int x,int y) {
    return ctx?arc_state_send(&ctx->client,seq,x,y):-1;
}
API int arcadia_net_read(ArcadiaNetwork *ctx,ArcadiaPeerState *out,size_t cap) {
    ArcPeerState states[ARC_MAX_PEERS];
    if(!ctx||!out||cap<1||cap>ARC_MAX_PEERS)return -1;
    int count=arc_state_read(&ctx->client,states,cap);
    if(count<0)return count;
    for(int i=0;i<count;i++){
        out[i]=(ArcadiaPeerState){states[i].id,states[i].seq,states[i].x,states[i].y};
    }
    return count;
}
API int arcadia_net_logout(ArcadiaNetwork *ctx) {
    if(!ctx)return -1;
    int rc=arc_logout(&ctx->client);
    ctx->client.secret[0]=ctx->client.code[0]=0;
    ctx->client.user_id=0;
    return rc;
}
