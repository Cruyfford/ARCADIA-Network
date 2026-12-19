# ARCADIA Network

Independent multiplayer-network prototype inspired by community game-revival services. ARCADIA is not affiliated with Sony, Microsoft, or any game publisher. It uses its own API, users, sessions, and demo protocol. No official PSN/Xbox credentials, servers, games, proprietary libraries or assets are included.

## Version 0.6.3 — development preview

- Original 2026-inspired responsive ARCADIA web portal, with locally hosted artwork, account forms, room discovery/chat, friends, cloud saves and role-gated administration.
- Python 3.12+ standard-library HTTP API with SQLite; no third-party dependencies.
- Account registration/login, expiring bearer sessions, scrypt password hashes, logout.
- Presence heartbeat, friend requests and acceptance.
- Game lobbies, join/leave, capacity enforcement, automatic demo matchmaking.
- Room messages.
- Versioned, account-isolated demo cloud save slots (512 KiB maximum).
- Local administrator creation, user listing, banning/unbanning and session revocation.
- Native PS4 companion source and experimental build workflow: trusted-LAN pairing, room discovery, matchmaking and controller navigation. Portable networking tested locally; actual PS4 build/install/hardware operation must be verified separately. No commercial game handshake, commercial game transport/relay, voice, trophies, or live cloud deployment.

## Run locally (Windows, macOS, Linux)

Install Python 3.12+ and open a terminal in this folder:

```sh
python server.py
```

Open **http://127.0.0.1:8765/** in a modern desktop or mobile browser to view the local ARCADIA portal. The server listens on loopback by default and creates a local SQLite database. For a demonstration in another terminal:

```sh
python demo.py
```

Run automated tests:

```sh
python -m unittest discover -s tests -v
```

Create an admin interactively (password is prompted, not stored in command history):

```sh
python server.py --create-admin CRUYFFORD
```

## Arabic — طريقة التشغيل

شغّل server.py باستخدام Python 3.12 أو أحدث. افتح http://127.0.0.1:8765/ في المتصفح للوصول إلى الواجهة. ثم شغّل demo.py في نافذة أخرى لتجربة عميلين على شبكة ARCADIA. هذه نسخة تطوير محلية، وليست بديلاً جاهزاً لخدمة PSN، ولا تشغّل ألعاب PlayStation التجارية حالياً.

## API and next steps

See [API reference](docs/API.md) and [roadmap](docs/ROADMAP.md). The protocol is independent from commercial console protocols. Future support for a game needs a separately tested lawful adapter, with owned games and permission where necessary.

**Do not expose this prototype directly to the internet.** Before production, add HTTPS, rate limits and abuse protection, database backups, audit logging, privacy/account deletion tools, monitoring, moderation, stale-room cleanup, and load tests. Text chat is not end-to-end encrypted. Demo accounts and rooms persist until removed; a room closes when its owner leaves. The in-game transport is not implemented.

## Visual direction
The new interface uses generated original sci-fi artwork in web/assets, not game artwork or proprietary UI. Demo room names, counts, friends and state are retrieved from the service. A PS4-native application will need a separate television/gamepad UI and a tested homebrew toolchain; this web portal does not constitute a PKG.

## PS4 development client
See [PS4 companion build and local test instructions](console/ps4/README.md). Until the build and physical device tests succeed, do not claim PS4 hardware compatibility.

## PS4 multi-firmware integration groundwork
See the [ARCADIA diagnostic PRX compatibility probe](console/ps4-plugin/README.md). It is a separate read-only compatibility stage with runtime firmware classification, host lifecycle tests, and a dedicated cross-build workflow. No system integration or game networking is enabled until a physical-device compatibility profile has been verified.


## Original multiplayer demo network plugin
The experimental `arcadia_network.prx` exports an opt-in network API for an authorized homebrew host (pairing, profile, matchmaking, room membership, and bounded original-demo player snapshots). A two-client integration test exercises the same portable C API against the actual Python HTTP server. The PS4 build still needs hardware and loader verification. The plugin does not hook PSN, system menus, or commercial games; see [network SDK](console/ps4-plugin/README.md).


## Native PRX test host (v0.5)
The PS4 companion now explicitly loads the bundled ARCADIA network PRX into its own process, checks ABI 3 and resolves the required functions. It fails closed if the module does not load. An original interactive demo arena uses plugin calls over the trusted LAN: D-pad movement, live peer snapshots and an Options session panel. Linux integration tests use dynamic loading of a real shared module, including incompatible ABI rejection; PS4 hardware execution is still unverified. This is **not** PSN substitution, a system-wide overlay, or a supported commercial-game adapter.


## PS4 Diamond 2026 visual refresh (v0.6)
Original diamond-inspired artwork, a proportional antialiased Manrope atlas (SIL OFL, license included), native rounded glass cards, high-contrast controller focus, refreshed pairing, live room list and session panel. Only the original ARCADIA UI is changed; network PRX and demo protocol remain compatible with v0.5. Requires physical PS4 testing. The graphics use native SDL2 rendering; no Sony interface or assets are included.


## Clear-glass layer (v0.6.1)
The literal diamond photograph was removed from the active console UI. The UI draws a separately composited alpha layer: translucent card fills and independent silver outlines, with no full-screen opaque background or dimmer. The standalone test host uses the original ARCADIA scene beneath that layer. The session panel suppresses underlying network text to avoid collisions; the scene itself remains visible. This is native SDL composition within our own host; it does not create a transparent PS4 system-shell window or overlay other applications. The PRX ABI and network behavior are unchanged.

## Quick panel and reusable overlay SDK (v0.6.2)
The session's Options panel is a compact independent UI layer with Resume, five levels of transparency (including zero interior fill), and Return to lobby. A small portable overlay component emits bounded render commands into an explicitly cooperating host's frame and consumes only controls explicitly forwarded while open; it never clears or presents the host scene, installs system hooks, or accesses network credentials. The SDL2 test host uses this same component. Tests verify hidden no-op rendering, bounded commands, opacity, input and navigation. The panel is not yet a PS4 shell overlay: device-specific integration and firmware certification remain pending.

## Shell Link (separate v0.2.0 experiment)
See [ARCADIA Shell Link](console/ps4-link/README.md). This standalone package
uses the PS4 system-service launch API to request opening the installed
ARCADIA Network title with the active local user, only on explicit selection.
It reports the actual return code and stays separate from Network v0.6.3.
No PSN or ShellUI changes are made; hardware testing and a compatible
shell-extension adapter are still needed before a menu entry can be added.


## Multi-firmware development target (v0.6.3)
The shared firmware catalog now includes 48 GoldHEN reference targets
through 14.04 and eight historical HEN/Mira research targets. Shell Link
v0.2.0 optionally queries the reported firmware from an already loaded
libkernel module and lets the user probe the foreground-user, launch module
and export without launching. Unknown versions are not blocked from the
explicit homebrew launch test but are not claimed compatible. System-shell
integration remains disabled across all targets. See [compatibility matrix](docs/PS4-FIRMWARE-MATRIX.md).

## Branded HEN settings menu adapter (developer experiment)
See [ARCADIA Shell Menu](console/ps4-shell-menu/README.md). A source-only
transform adds one explicitly branded launcher item to a pinned
Scene-Collective HEN menu source checkout; the same native Shell Link
launch controller handles the click. Other settings and PSN are not
redirected. The developer build is separate from the normal PKG and is
not hardware-qualified. GoldHEN and the different firmware loaders
require separate integration verification.
