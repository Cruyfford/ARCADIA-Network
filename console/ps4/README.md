# ARCADIA Network for PS4 — v0.6.3 experimental PRX test host

A native C/SDL2 homebrew companion designed for a TV and DualShock 4, using the original ARCADIA artwork. It uses only the independent ARCADIA API, not PlayStation Network. This is not a commercial-game matchmaking plugin, jailbreaking utility or replacement for a game's networking stack.

## Features in source
- Enter the PC's private IPv4 address using the D-pad.
- Pair a console with an existing ARCADIA account using a short-lived six-digit code (without typing an account password on the console).
- List live demo rooms, join/create rooms, find a demo match, leave, refresh, display friends count, and sign out.
- Background network worker and periodic presence/room refresh.
- Original 1280×720 controller-oriented layout adapted from the web design.

Portable C networking and pairing logic is automatically tested against the real HTTP server on Linux. The PS4-specific SDK build, installation, controller mapping, rendering and network transport must be verified separately. **No commercial game is supported by this client.**

## Build package
The GitHub Actions workflow **ARCADIA PS4 experimental package** downloads the pinned OpenOrbis v0.5.4 SDK, tests the API and native client, cross-compiles the application, and attempts to package it. On a successful build, download its artifact named ARCADIA-Network-PS4-v0.6.3, extract and use the PKG. A workflow being queued does not mean it has produced a usable PKG.

The build uses Linux, clang/lld 18, Python Pillow and DejaVu fonts. The older OpenSSL 1.1 dependency is isolated to the packaging tool in CI only; it is not used for the service or console HTTP. Set OO_PS4_TOOLCHAIN and run make in this folder with the required tools. The SDK sample runtime support files are copied only by the package build and are not checked into our repository.

## Local test — after a successful package build
1. On your own PC on a trusted home LAN, install Python 3.12+ and find the PC's private IPv4 address with ipconfig (Windows) or network settings. Do not use a public IP or forward ports.
2. Run from the repository root (replace the sample address with the PC's actual LAN IP):
   ```sh
   python server.py --host 192.168.1.100 --enable-dev-pairing
   ```
3. Open http://192.168.1.100:8765/ in the PC browser; sign in or register a development account with a unique test password.
4. On your own compatible homebrew-enabled PS4, install the successfully built PKG using your supported homebrew package installation method. Launch ARCADIA Network.
5. Enter the PC LAN IP using Left/Right and Up/Down. Press X to connect. The port is 8765.
6. In the portal, click your username > Link PS4 console. Enter only the pairing code displayed on your own PS4. The console checks approval automatically.
7. Create a demo room or choose Find a match; use the web portal on a second test account to join the same room. This tests the ARCADIA lobby service, not gameplay.
8. O leaves a room, Options refreshes the list, X selects. Sign out when finished and stop the server.

**Security:** plain HTTP is intentionally limited to trusted LAN prototype testing. Do not expose the server publicly or use actual PSN passwords. PS4 transport restricts destinations to loopback/RFC1918 addresses. Production needs HTTPS with proper certificate validation, rate limiting, session and abuse hardening, and a fully tested native client. 


## Module integration and live arena (v0.5)
The PKG embeds the independent `arcadia_network.prx` built from this repository and its dependency license. The native test host initializes networking, loads that local module using OpenOrbis module APIs, checks ABI 3, and calls the exported ARCADIA functions only within its own process. It does not load into the PS4 shell or another title. If the PRX cannot be loaded, the setup shows a failure rather than pretending the integration works.

After pairing, create or find a demo room; the original arena opens. Use the D-pad to move your marker, Options to toggle the session information panel, Circle to return to the lobby, and Triangle to reopen the current arena. Circle in the lobby leaves the current room (the owner closes it). A second device on the same trusted LAN and server must use another ARCADIA account and join the same room. This tests real low-rate movement snapshots over the independent API. These are not native PSN friends, official trophies, commercial matchmaking, or a system overlay.

A repeatable Linux integration test dynamically loads the real portable network library, checks its ABI and rejects a deliberately incompatible library, pairs two accounts, creates and joins a room, exchanges movement, checks the lobby view and unloads. The PS4 PRX/PKG still require physical-device testing. For a local cross-build set `GOLDHEN_CRT` to the pinned SDK CRT source and `GOLDHEN_LICENSE` to its MIT license, in addition to `OO_PS4_TOOLCHAIN`.


## Diamond 2026
All native screens now use original dark diamond artwork, true-alpha antialiased proportional Manrope typography, rounded cards and an icy cyan selection highlight. Artwork and OFL font files are bundled in resources; the build generates a BMP atlas and glyph metrics on demand. Connection, pairing, lobby and session panel are redrawn without changing the existing PRX ABI. Native renderer layouts have been reviewed on Linux with illustrative room and player data; the package still requires physical PS4 verification.


## Clear-glass refresh (v0.6.1)
The renderer separates scene drawing from `draw_ui_layers`. Cards and frames use a single low-alpha interior and a separate outline; the header, footer and full-screen UI do not paint opaque backgrounds. The original ARCADIA scene in the test host is simply an illustrative backing scene; it is not Sony's shell. An alpha-channel screenshot of the layer and a composited screenshot can be produced during desktop review. A true system-wide transparent overlay still requires a separately tested system integration.

## Quick panel (v0.6.2)
While in the original ARCADIA arena, press Options to open/close the compact right-side panel. Up/Down selects Resume, Glass transparency, or Return to lobby. On the transparency row Left/Right adjusts the five levels (Clear, Light, Glass, Tinted, Darker); X cycles them. Clear uses zero fill in the panel and its cards, retaining only the outlines/text. X on Resume or Circle closes the panel; X on Return to lobby returns to the lobby without leaving the room. Network snapshots continue while the panel is open. The setting lasts for the current application session.

For an explicitly cooperating homebrew host, compile `src/overlay.c` and include `src/overlay.h`. Initialize an `ArcadiaOverlay`, implement the three drawing callbacks of `ArcadiaOverlayPainter`, submit a copied `ArcadiaView` snapshot, then call `arcadia_overlay_draw` after painting the host scene (before presentation). The callbacks blend straight-alpha colors in a 1280x720 logical frame. Forward the listed input only when the host intentionally opens the panel; use returned actions to resume or open the host's lobby. The host owns input, render state and network lifecycle. When hidden, no draw callback fires. No automatic process injection, PSN replacement, global input hook, or PS4 shell adapter is supplied. Run `python -m unittest discover -s tests -p test_overlay.py -v` from the repo root to test this host-independent API.

## Multi-firmware catalog (v0.6.3)
The bundled network PRX shares the updated 56-target firmware classification catalog, without changing ABI 3. See the [matrix](../../docs/PS4-FIRMWARE-MATRIX.md). No system hook or firmware-specific offsets have been introduced. Shell Link v0.2.0 is a separate diagnostic PKG.
