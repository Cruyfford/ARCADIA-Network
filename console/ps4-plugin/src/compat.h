#ifndef ARCADIA_COMPAT_H
#define ARCADIA_COMPAT_H
#include <stdint.h>

typedef enum {
    ARCADIA_FW_UNKNOWN = 0,
    ARCADIA_FW_UNLISTED = 1,
    ARCADIA_FW_GOLDHEN_REFERENCE = 2,
    ARCADIA_FW_GOLDHEN_EXTENDED = 3,
    ARCADIA_FW_GOLDHEN_B19 = 4,
    ARCADIA_FW_LEGACY_REFERENCE = 5
} ArcadiaFirmwareGroup;

typedef struct {
    uint32_t raw;
    unsigned major, minor;
    ArcadiaFirmwareGroup group;
    /* No system adapter is approved yet. Never infer it from a firmware number. */
    int system_integration_enabled;
} ArcadiaCompatibility;

/* PS4 application-reported version, BCD major/minor in high 16 bits.
 * This can be spoofed and is NOT sufficient for enabling a system adapter. */
ArcadiaCompatibility arcadia_classify_firmware(uint32_t raw, int query_success);
const char *arcadia_firmware_group_name(ArcadiaFirmwareGroup group);
#endif
