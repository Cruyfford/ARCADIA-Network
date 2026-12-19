#ifndef ARCADIA_OVERLAY_H
#define ARCADIA_OVERLAY_H
/* Independent UI layer for a consenting homebrew host.
 * All functions are synchronous, use no platform hooks, no network and no SDL.
 * A host owns the current frame, its controls and the copied network snapshot. */
#include <stddef.h>
#include "../../ps4-plugin/src/network.h"
#define ARCADIA_OVERLAY_ABI 1u
#define ARCADIA_OVERLAY_ROWS 3
typedef struct {
 int visible, selected, opacity;
} ArcadiaOverlay;
typedef enum {
 ARC_OVERLAY_UP, ARC_OVERLAY_DOWN, ARC_OVERLAY_LEFT, ARC_OVERLAY_RIGHT,
 ARC_OVERLAY_SELECT, ARC_OVERLAY_BACK
} ArcadiaOverlayInput;
typedef enum {
 ARC_OVERLAY_IGNORED, ARC_OVERLAY_HANDLED, ARC_OVERLAY_CLOSE, ARC_OVERLAY_LOBBY
} ArcadiaOverlayAction;
/* Coordinates refer to a 1280x720 logical frame. rgba is straight alpha.
 * The host must blend these commands over its existing scene without clearing.
 * Callbacks are immediate; string data is valid during the call only.
 * Each primitive must clip to the requested bounding rectangle. */
typedef struct {
 void *user;
 void (*panel)(void *,int,int,int,int,int,int); /* x,y,w,h,focused,fill alpha */
 void (*text)(void *,int,int,int,int,const char*,int,int,int,int); /* x,y,px,bold,text,r,g,b,max width */
 void (*line)(void *,int,int,int,int,int,int,int,int);
} ArcadiaOverlayPainter;

void arcadia_overlay_init(ArcadiaOverlay *o);
void arcadia_overlay_show(ArcadiaOverlay *o);
ArcadiaOverlayAction arcadia_overlay_input(ArcadiaOverlay *o,ArcadiaOverlayInput input);
int arcadia_overlay_alpha(const ArcadiaOverlay *o);
/* Returns 1 if painted, 0 when hidden, -1 for invalid visible arguments.
 * No host framebuffer is modified while hidden. */
int arcadia_overlay_draw(const ArcadiaOverlay *o,const ArcadiaOverlayPainter *p,
                         const ArcadiaView *view,int active_snapshots);
#endif
