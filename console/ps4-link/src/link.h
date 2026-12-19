#ifndef ARCADIA_LINK_H
#define ARCADIA_LINK_H
#include <stdint.h>
#define ARCADIA_LINK_ABI 1u
#define ARCADIA_NETWORK_TITLE_ID "ARCA00001"
typedef enum { ARC_LINK_NOT_REQUESTED, ARC_LINK_USER_ERROR, ARC_LINK_LAUNCH_ERROR, ARC_LINK_ACCEPTED } ArcadiaLinkStatus;
typedef struct { ArcadiaLinkStatus status; int32_t native_rc; } ArcadiaLinkResult;
/* Host-owned API adapters. Only a deliberate UI action calls request; the
   target is fixed to ARCADIA Network. No arbitrary title launch or hooks. */
typedef struct {
 int32_t (*foreground_user)(int32_t *);
 int32_t (*launch_arcadia)(uint32_t);
} ArcadiaLinkOps;
ArcadiaLinkResult arcadia_link_request(const ArcadiaLinkOps *ops,int user_confirmed);
#ifdef ARCADIA_PS4
#include "../../ps4-plugin/src/compat.h"
typedef struct { int user_ok, module_ok, symbol_ok; int32_t user_rc, native_rc; } ArcadiaLinkProbe;
ArcadiaCompatibility arcadia_link_firmware(void);
ArcadiaLinkProbe arcadia_link_probe(void);
ArcadiaLinkResult arcadia_link_ps4(int user_confirmed);
#endif
#endif
