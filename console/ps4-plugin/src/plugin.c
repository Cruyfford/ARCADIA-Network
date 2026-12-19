/* ARCADIA compatibility probe for a homebrew-enabled PS4.
 * It never edits system modules, installs hooks, contacts PSN or a network,
 * handles credentials, or makes changes to game/system memory. */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "compat.h"

#ifdef ARCADIA_HOST_TEST
typedef struct {
    size_t Size;
    char VersionString[28];
    uint32_t Version;
} OrbisKernelSwVersion;
extern int32_t sceKernelGetSystemSwVersion(OrbisKernelSwVersion *version);
#else
#include <orbis/libkernel.h>
#endif

_Static_assert(sizeof(OrbisKernelSwVersion) == 40, "unexpected firmware ABI");

#define EXPORT __attribute__((visibility("default")))
#define HIDDEN __attribute__((visibility("hidden")))

#ifdef ARCADIA_NETWORK_BUILD
EXPORT const char *g_pluginName = "ARCADIA Network";
EXPORT const char *g_pluginDesc = "Opt-in independent LAN demo network API";
#else
EXPORT const char *g_pluginName = "ARCADIA Compatibility";
EXPORT const char *g_pluginDesc = "Read-only PS4 firmware compatibility probe";
#endif
EXPORT const char *g_pluginAuth = "ARCADIA Network";
#ifdef ARCADIA_NETWORK_BUILD
EXPORT uint32_t g_pluginVersion = 0x00000300;
#else
EXPORT uint32_t g_pluginVersion = 0x00000100;
#endif

static ArcadiaCompatibility last_result;

/* For a future in-process adapter or a local test harness only.
 * Reported version is not a verified hardware or loader compatibility claim. */
EXPORT uint32_t arcadia_reported_firmware(void) { return last_result.raw; }
EXPORT int arcadia_firmware_group(void) { return (int)last_result.group; }
EXPORT int arcadia_system_integration_enabled(void) {
    return last_result.system_integration_enabled;
}

EXPORT int32_t plugin_load(int32_t argc, const char *argv[]) {
    (void)argc; (void)argv;
    OrbisKernelSwVersion version = {0};
    version.Size = sizeof(version);
    int32_t rc = sceKernelGetSystemSwVersion(&version);
    last_result = arcadia_classify_firmware(version.Version, rc == 0);
    printf("[ARCADIA] Compatibility probe: %u.%02u (reported 0x%08x); %s; integration OFF\n",
           last_result.major, last_result.minor, (unsigned)last_result.raw,
           arcadia_firmware_group_name(last_result.group));
    return 0;
}

EXPORT int32_t plugin_unload(int32_t argc, const char *argv[]) {
    (void)argc; (void)argv;
    last_result = (ArcadiaCompatibility){0};
    return 0;
}

HIDDEN int module_start(size_t args, const void *argp) {
    (void)args; (void)argp;
    return 0;
}
HIDDEN int module_stop(size_t args, const void *argp) {
    (void)args; (void)argp;
    return 0;
}
