# ARCADIA Network for PS4 — v0.3.0 experimental LAN client

A native C/SDL2 homebrew companion designed for a TV and DualShock 4, using the original ARCADIA artwork. It uses only the independent ARCADIA API, not PlayStation Network. This is not a commercial-game matchmaking plugin, jailbreaking utility or replacement for a game's networking stack.

## Features in source
- Enter the PC's private IPv4 address using the D-pad.
- Pair a console with an existing ARCADIA account using a short-lived six-digit code (without typing an account password on the console).
- List live demo rooms, join/create rooms, find a demo match, leave, refresh, display friends count, and sign out.
- Background network worker and periodic presence/room refresh.
- Original 1280×720 controller-oriented layout adapted from the web design.

Portable C networking and pairing logic is automatically tested against the real HTTP server on Linux. The PS4-specific SDK build, installation, controller mapping, rendering and network transport must be verified separately. **No commercial game is supported by this client.**

## Build package
The GitHub Actions workflow **ARCADIA PS4 experimental package** downloads the pinned OpenOrbis v0.5.4 SDK, tests the API and native client, cross-compiles the application, and attempts to package it. On a successful build, download its artifact named ARCADIA-Network-PS4-v0.3.0, extract and use the PKG. A workflow being queued does not mean it has produced a usable PKG.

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
