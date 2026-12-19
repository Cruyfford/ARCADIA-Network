# ARCADIA PS4 firmware research matrix — 2026-12-19

These are **development targets**, not verified ARCADIA device support.
A HEN release does not certify an application, loader, module ABI, or
system overlay. Firmware numbers may be spoofed. The portable classifier
tests all 56 exact catalog entries; it does not use firmware-dependent
memory addresses. Unknown/uncatalogued numbers retain an explicit
unlisted status and are not used to authorize a system hook.

| Evidence tier | Exact target firmware | ARCADIA hardware status |
|---|---|---|
| GoldHEN GitHub v2.4b18 reference | 5.05, 6.71, 6.72, 9.00, 9.60, 10.00, 10.01, 10.50, 10.70, 10.71, 11.00 | Pending |
| Later GoldHEN builds through b18.14 (reported) | 5.07, 7.00, 7.01, 7.02, 7.50, 7.51, 7.55, 8.00, 8.01, 8.03, 8.50, 8.52, 9.03, 9.04, 9.50, 9.51, 11.02, 11.50, 11.52, 12.00, 12.02, 12.50, 12.52, 13.00, 13.02, 13.04, 13.50, 13.52, 14.00, 14.02 | Pending |
| GoldHEN b19 additions | 6.00, 6.02, 6.20, 6.50, 6.51, 6.70, 14.04 | Pending |
| Historical HEN/Mira research | 1.76, 4.05, 4.50, 4.55, 4.74, 5.00, 5.01, 5.03 | Pending |

The GoldHEN tiers include 48 distinct firmware numbers. The older
research tier is not a claim that modern PKGs run on those machines:
1.76 in particular had incomplete historical homebrew support.
Other releases may have different HEN/loader support; no jailbreak is
provided by ARCADIA. 14.05 and future versions are unlisted, not presumed
jailbroken or compatible.

## Source references
- [GoldHEN public GitHub releases](https://github.com/GoldHEN/GoldHEN/releases) (b18).
- [b18.14 published version list](https://www.biteyourconsole.net/2026/11/14/scena-ps4-rilasciato-goldhen-v2-4b18-14-con-supporto-per-il-firmware-14-02/) (secondary source).
- [SiSTRo GoldHEN b19 changelog](https://ko-fi.com/s/cce8393d72) (14.04 and six older 6.xx additions).
- [OpenOrbis Mira](https://github.com/OpenOrbis/mira-project) and [PS4 Developer Wiki HEN history](https://www.psdevwiki.com/ps4/Homebrew_Enabler) (historical research).

## Per-device validation checklist
For each target, record real device model, exact firmware and loader build,
and confirm the title installs and starts. Check Shell Link Triangle probe
(user/module/export), explicit launch into Network, account linking to a
trusted LAN, lobby, controller navigation, exit and rest-mode reliability.
Do not mark the system adapter verified unless a separate implementation
and reversible recovery test pass for that exact firmware/loader.
