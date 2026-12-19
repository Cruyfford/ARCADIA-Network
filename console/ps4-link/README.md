# ARCADIA Shell Link v0.2.0 — system-service launch experiment

This separate homebrew PKG, title ID ARCA00002, tests a native system launch
request for the already installed ARCADIA Network PKG (ARCA00001). The user
explicitly chooses Open ARCADIA Network. The PS4 adapter obtains the
foreground local user and passes the fixed ARCADIA title ID and normal launch
flags to the OpenOrbis system-service launch API, preserving the actual
return code. A returned nonnegative value means the request was accepted,
not that the target has been observed running. No official PSN credentials,
service redirection, system UI patches, global controller hooks, or arbitrary
title launching are included. No commercial games are modified.

Build: `make -C console/ps4-link` with the pinned OpenOrbis SDK and packaging
dependencies. The dedicated GitHub Actions workflow builds the separate PKG
and tests the portable launch controller. It does not change Network v0.6.3.

## Physical PS4 test
1. Install the successful Network v0.6.3 PKG (ARCA00001) and start it once
   manually, confirming it opens; close it normally.
2. Install the separate Shell Link PKG (ARCA00002) on your own compatible
   homebrew-enabled PS4. It appears as a separate title in the home menu.
3. Open Shell Link and press X once. Note whether ARCADIA Network opens.
4. If it does not, photograph the exact hexadecimal message on Shell Link.
   Report the actual firmware, homebrew enabler/version and whether Network
   opens directly. If accepted, do not assume it ran without observing it.
5. Remove the Shell Link application normally when testing is complete.
   No configuration files or system process state are intentionally patched.

## Shell integration gate
The shared controller in src/link.c is tested on Linux, while link_ps4.c
executes the actual OpenOrbis launch call. Host tests do not certify it on
hardware. After a successful hardware trial, a separately implemented and
tested launcher item in a compatible shell extension can call the same
adapter on explicit selection. Each exact firmware and loader revision
requires independent verification; do not enable untested system hooks or
claim that a firmware is supported simply because it has a jailbreak.

Research references:
- OpenOrbis toolchain v0.5.4: include/orbis/SystemService.h,
  include/orbis/_types/sys_service.h and include/orbis/UserService.h
  (https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/tree/v0.5.4).
- Scene-Collective ps4-hen-plugins (https://github.com/Scene-Collective/ps4-hen-plugins):
  examples of ShellUI extensions, distinct from our current launcher.
- Orbis-Toolbox (https://github.com/OSM-Made/Orbis-Toolbox):
  archived example with a limited firmware support list.

The current package is NOT a transparent overlay of the Sony home menu,
a PSN replacement, or an automatic shell redirection. The independent
ARCADIA design and network service remain the target.

The PS4 launch adapter resolves `sceLncUtilLaunchApp` dynamically from
`libSceLncUtil.sprx` on explicit activation. This avoids an older SDK header
whose system-launch prototype returns void. Unavailable module/symbol
resolution is reported as a launch error. The system user (0xFF) is rejected.
See https://github.com/ItsJokerZz/OOSDK_LibLncUtil for independent evidence of
the typed LncUtil launch interface. This remains an experiment with an
unverified on-console ABI; no direct memory offsets are used.


## Across firmware versions (v0.2.0)
The application automatically attempts an optional reported firmware query
only from an already loaded libkernel module. If unavailable or malformed,
the screen says so and the explicit launch test is still available. A
reported version (which may be spoofed) never authorizes system integration.
Press Triangle to check the local foreground user, LncUtil module and
launch export without issuing a launch request. Press X for one deliberate
launch request; the app does not launch arbitrary titles. A found symbol
does not prove the ABI, permissions, or successful launch. Photograph the
reported version and capability result for each device test.
