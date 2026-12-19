#ifndef ARCADIA_NETWORK_PLUGIN_H
#define ARCADIA_NETWORK_PLUGIN_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Original ARCADIA demo API. Explicit opt-in calls by an authorized
 * homebrew host, never automatic hooks. Use one worker per context.
 * Network stack must already be initialized by the PS4 host. */
typedef struct ArcadiaNetwork ArcadiaNetwork;
typedef struct { int32_t id,seq,x,y; } ArcadiaPeerState;
#define ARCADIA_NET_ABI 3u
#define ARCADIA_VIEW_ROOMS 24
typedef struct { char id[13],name[65]; int32_t players,capacity,is_owner; } ArcadiaRoomView;
typedef struct {
    char code[7],name[25],error[128],active_room[13];
    int32_t user_id,count,friends,connected;
    ArcadiaRoomView rooms[ARCADIA_VIEW_ROOMS];
} ArcadiaView;
uint32_t arcadia_net_abi_version(void);
int arcadia_net_view(const ArcadiaNetwork *ctx, ArcadiaView *out, size_t size);
int arcadia_net_create(ArcadiaNetwork *ctx);
ArcadiaNetwork *arcadia_net_open(const char *private_ipv4, unsigned port);
void arcadia_net_close(ArcadiaNetwork *ctx); /* local cleanup only; logout first */
int arcadia_net_pair(ArcadiaNetwork *ctx);
int arcadia_net_poll(ArcadiaNetwork *ctx); /* pending=0, approved=1, error=-1 */
int arcadia_net_refresh(ArcadiaNetwork *ctx);
const char *arcadia_net_code(const ArcadiaNetwork *ctx);
const char *arcadia_net_error(const ArcadiaNetwork *ctx);
const char *arcadia_net_name(const ArcadiaNetwork *ctx);
const char *arcadia_net_room(const ArcadiaNetwork *ctx);
int arcadia_net_id(const ArcadiaNetwork *ctx);
int arcadia_net_match(ArcadiaNetwork *ctx);
int arcadia_net_join(ArcadiaNetwork *ctx, const char *room_id);
int arcadia_net_leave(ArcadiaNetwork *ctx);
int arcadia_net_send(ArcadiaNetwork *ctx, int seq, int x, int y);
int arcadia_net_read(ArcadiaNetwork *ctx, ArcadiaPeerState *out, size_t capacity);
int arcadia_net_logout(ArcadiaNetwork *ctx);
#ifdef __cplusplus
}
#endif
#endif
