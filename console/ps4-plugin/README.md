# ARCADIA PS4 compatibility probe (experimental PRX, v0.1)

This is the first step toward an independent console network integration; it is **not** a replacement for PSN and does not change the system UI, hook a game, contact servers or enable online gameplay. The existing PKG and LAN service remain separate and unchanged.

## Firmware targets and evidence
The probe imports the user-mode version API via the OpenOrbis SDK, decodes the reported firmware at runtime, and has no firmware-specific memory addresses. A reported firmware number can be spoofed; the complete integration must never be enabled on that basis alone. A compatible homebrew environment and PRX loader are prerequisites.

| Target | Current status |
|---|---|
| 48 GoldHEN reference versions from 5.05 through 14.04 | classified by the shared catalog; host tests pass, physical device tests pending |
| 8 historical HEN/Mira research targets, including 1.76 experimental | reference only, may require a separate legacy toolchain/loader |
| Other older, newer or future reported firmware | unlisted, never treated as confirmed; app-level capability checks can be attempted only on an already working homebrew host |
| Unknown/malformed/spoofed version or missing API | no system integration |

See the [exact reference matrix with source links](../../docs/PS4-FIRMWARE-MATRIX.md).
Reference: [GoldHEN releases](https://github.com/GoldHEN/GoldHEN/releases), [Plugin SDK (MIT)](https://github.com/GoldHEN/GoldHEN_Plugins_SDK), [plugin template](https://github.com/GoldHEN/GoldHEN_Plugins_Repository/tree/main/plugin_src/plugin_template).

## Build and verify
- Linux simulation: `make -C console/ps4-plugin check`.
- GitHub Actions builds the separate diagnostic PRX using pinned OpenOrbis v0.5.4 and GoldHEN CRT source with the upstream MIT license. A successful workflow artifact is a cross-compiled binary, **not hardware certification**.
- This probe uses the standard GoldHEN plugin lifecycle ABI. It logs the result in the process loader's diagnostic log and exposes read-only status functions; it does not install hooks or write configuration.
- Hardware release gate per firmware and loader: verify successful load/unload in a test homebrew process, reliable reported version, stability over restart/suspend, and that official services and user data remain unchanged. Do not enable globally or install into system processes for this diagnostic stage.
- The next integration adapter must independently verify the loader, exact module/API capabilities and revision, and have a tested reversible fallback. Unknown profiles must remain disabled. Each game requires a separately tested, authorized adapter; online play and system UI integration are not implemented.

## العربية
هذه إضافة فحص توافق فقط، منفصلة عن PKG. تتعرف على إصدار النظام الذي يبلّغ عنه الجهاز دون عناوين ذاكرة ثابتة. لا تغيّر واجهة PS4 أو PSN ولا تتصل بخوادم ARCADIA حتى الآن. لا نعتبر أي إصدار مدعوماً فعلياً قبل تجربته على جهاز حقيقي.


## v0.2 opt-in network API
The separate `arcadia_network.prx` adds explicit calls for original homebrew network integration; it retains the same read-only compatibility probe on load. No network is contacted during load/unload, and no system adapters are enabled. It uses the existing ARCADIA client via `src/network.h`. The authorized host initializes PS4 networking first, uses a worker thread (calls use blocking HTTP), and serializes operations per context. Do not inject into system processes or arbitrary games.

1. Run `python server.py --host <PC private IPv4> --enable-dev-pairing` on a trusted LAN. Never expose the HTTP service publicly or use a PSN password.
2. An authorized homebrew host calls `arcadia_net_open` with the local IP and port, `arcadia_net_pair`, displays `arcadia_net_code`, and polls `arcadia_net_poll` until the user approves in the web portal. Do not poll rapidly.
3. `arcadia_net_refresh` retrieves the linked profile; `arcadia_net_match` finds an original demo room.
4. `arcadia_net_send(ctx,seq,x,y)` publishes bounded movement coordinates; `arcadia_net_read` returns current room snapshots. Call at up to 10 Hz, with a monotonic sequence for the current membership (the host may read its existing sequence before publishing). The server is authoritative for membership but not game simulation.
5. Explicitly leave, logout, and close the context. Closing only wipes local state; the server session otherwise expires automatically. Do not call APIs from plugin unload or after the context is freed.

Return codes: -1 error (see `arcadia_net_error`); 0 success for commands; polling returns 0 pending/1 approved; reading returns the count or -1. Returned strings belong to the context and may change on its next API call. Neither PRX is a verified console release. `tests/test_plugin_network.py` compiles the same C network API as a Linux shared library and exercises two authenticated contexts against a real loopback HTTP server, including authorization, duplicate sequence, rate-limit and cleanup tests. No PlayStation hardware was used for that test.

The diagnostic PRX remains separately buildable. The network PRX is not a drop-in replacement for commercial network APIs, and does not display a console UI by itself.


## v0.3 host ABI
`arcadia_net_abi_version()` returns 3. `arcadia_net_view()` returns a size-checked copy of the profile, room list and connection state without exposing a bearer token or pairing secret. `arcadia_net_create()` creates an original demo room. The package test host uses dynamic in-process loading and explicit symbol lookup; the host must reject a differing ABI and must close network contexts before unloading. The system-integration flag remains off on every firmware.
