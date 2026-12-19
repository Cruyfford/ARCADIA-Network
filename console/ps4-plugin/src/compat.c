#include "compat.h"
#include <stddef.h>

static int bcd_byte(unsigned n, unsigned *out) {
    unsigned hi = (n >> 4) & 15u, lo = n & 15u;
    if (hi > 9u || lo > 9u) return 0;
    *out = hi * 10u + lo;
    return 1;
}

ArcadiaCompatibility arcadia_classify_firmware(uint32_t raw, int query_success) {
    ArcadiaCompatibility result = {0};
    static const struct { unsigned version; ArcadiaFirmwareGroup group; } targets[] = {
#define ARCADIA_TARGET(version, group) {version, group},
#include "firmware_targets.inc"
#undef ARCADIA_TARGET
    };
    if (!query_success) return result;
    result.raw = raw;
    if (!bcd_byte((raw >> 24) & 255u, &result.major) ||
        !bcd_byte((raw >> 16) & 255u, &result.minor) ||
        result.major == 0) {
        result.major = result.minor = 0;
        return result;
    }
    result.group = ARCADIA_FW_UNLISTED;
    unsigned version = result.major * 100u + result.minor;
    for (size_t i = 0; i < sizeof(targets)/sizeof(targets[0]); ++i) {
        if (version == targets[i].version) {
            result.group = targets[i].group;
            break;
        }
    }
    return result;
}

const char *arcadia_firmware_group_name(ArcadiaFirmwareGroup group) {
    switch (group) {
        case ARCADIA_FW_GOLDHEN_REFERENCE: return "GoldHEN reference target (device test pending)";
        case ARCADIA_FW_GOLDHEN_EXTENDED: return "GoldHEN later reference (test pending)";
        case ARCADIA_FW_GOLDHEN_B19: return "GoldHEN b19 reference (test pending)";
        case ARCADIA_FW_LEGACY_REFERENCE: return "Historical HEN/Mira (test pending)";
        case ARCADIA_FW_UNLISTED: return "unlisted target (loader/device test pending)";
        default: return "version unknown";
    }
}
