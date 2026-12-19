# ARCADIA Shell Menu — developer adapter v0.1.0

This source adapter targets the Scene-Collective HEN Settings extension at
**exact upstream revision 49534177d69d17609bcc09cd185c88df42fed8b5**.
It adds one branded "ARCADIA Network" button next to existing HEN settings
entries. The existing menu event handler forwards only this button, only on
the HEN settings page, to the same native launch controller used by Shell
Link. The launch target is the installed ARCADIA Network title ARCA00001.
All other menu events retain the upstream handler. It does not redirect,
replace, or reproduce Sony's PSN interface. It does not implement a
transparent system overlay. The upstream menu loader/hooks are unchanged.

## Intended audience and safety

This is a developer experiment, not an install-ready HEN package.
**Do not install or rename the generated DEV PRX/XML on a normal device.**
The existing upstream extension has its own loader, firmware dependencies,
and hooks. This project does not supply HEN, a loader, kernel patches or
automatic deployment. The developer artifact contains the upstream MIT-
licensed module with our narrowly scoped menu addition, not a new
jailbreak. No hardware approval has been obtained for any firmware or
GoldHEN revision. GoldHEN's different plugin management is not assumed
compatible with this Scene-Collective menu.

## Reproducible source transformation

Run from the ARCADIA repository with a separate clean checkout of the
public upstream repository at the exact pinned revision:

    python3 console/ps4-shell-menu/tools/apply_menu.py /path/to/separate/upstream-checkout

The script verifies the upstream revision, clean state, exact anchor
positions and XML placement before editing the development checkout.
It refuses wrong/ambiguous layout or repeated patch application. It
copies the existing native launch adapter sources and adds the user
service link dependency; it does not touch any PS4. The CI workflow compiles
only the menu extension, not the exploit or HEN payload. The developer
artifact is intentionally named differently from the installed upstream
module and includes the license and hashes.

## Testing status

- Portable tests validate a single menu button, exact HEN page and event
  guard, preservation of original handling, failure on unexpected anchors,
  and duplicate refusal.
- The upstream-source transformation is checked at the pinned revision.
- The real launch utility remains unverified on physical PS4 hardware.
- Before any device-specific deployment, verify the precise loader/firmware,
  confirm the existing menu works, confirm standalone Shell Link launches
  ARCADIA, and establish a reversible recovery procedure. Preserve the
  original menu extension and data. Only qualified testers with a compatible
  disposable development environment should test system extensions.
- A separate GoldHEN adapter requires a documented/verified extension point;
  a successful cross-compile is not evidence that one PRX works on all
  firmware releases.

Upstream: https://github.com/Scene-Collective/ps4-hen-plugins (MIT);
see the generated UPSTREAM-LICENSE.txt. No Sony assets are included by
the ARCADIA changes.
