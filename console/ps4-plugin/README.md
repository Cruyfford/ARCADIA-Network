# ARCADIA PS4 compatibility probe (experimental PRX, v0.1)

This is the first step toward an independent console network integration; it is **not** a replacement for PSN and does not change the system UI, hook a game, contact servers or enable online gameplay. The existing PKG and LAN service remain separate and unchanged.

## Firmware targets and evidence
The probe imports the user-mode version API via the OpenOrbis SDK, decodes the reported firmware at runtime, and has no firmware-specific memory addresses. A reported firmware number can be spoofed; the complete integration must never be enabled on that basis alone. A compatible homebrew environment and PRX loader are prerequisites.

| Target | Current status |
|---|---|
| 5.05, 6.71, 6.72, 9.00, 9.60, 10.00, 10.01, 10.50, 10.70, 10.71, 11.00 | Reference targets listed by GoldHEN v2.4b18; host parser and lifecycle simulations pass; physical devices untested |
| Other older, newer or future jailbroken firmware | Diagnostic-only when a compatible loader/API is available; not claimed compatible |
| Unknown/malformed/spoofed version or missing API | No system integration; do not install on a device lacking a compatible loader |

Reference: [GoldHEN releases](https://github.com/GoldHEN/GoldHEN/releases), [Plugin SDK (MIT)](https://github.com/GoldHEN/GoldHEN_Plugins_SDK), [plugin template](https://github.com/GoldHEN/GoldHEN_Plugins_Repository/tree/main/plugin_src/plugin_template).

## Build and verify
- Linux simulation: `make -C console/ps4-plugin check`.
- GitHub Actions builds the separate diagnostic PRX using pinned OpenOrbis v0.5.4 and GoldHEN CRT source with the upstream MIT license. A successful workflow artifact is a cross-compiled binary, **not hardware certification**.
- This probe uses the standard GoldHEN plugin lifecycle ABI. It logs the result in the process loader's diagnostic log and exposes read-only status functions; it does not install hooks or write configuration.
- Hardware release gate per firmware and loader: verify successful load/unload in a test homebrew process, reliable reported version, stability over restart/suspend, and that official services and user data remain unchanged. Do not enable globally or install into system processes for this diagnostic stage.
- The next integration adapter must independently verify the loader, exact module/API capabilities and revision, and have a tested reversible fallback. Unknown profiles must remain disabled. Each game requires a separately tested, authorized adapter; online play and system UI integration are not implemented.

## العربية
هذه إضافة فحص توافق فقط، منفصلة عن PKG. تتعرف على إصدار النظام الذي يبلّغ عنه الجهاز دون عناوين ذاكرة ثابتة. لا تغيّر واجهة PS4 أو PSN ولا تتصل بخوادم ARCADIA حتى الآن. لا نعتبر أي إصدار مدعوماً فعلياً قبل تجربته على جهاز حقيقي.
