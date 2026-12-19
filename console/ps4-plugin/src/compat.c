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
    static const unsigned goldhen_reference[] = {
        505, 671, 672, 900, 960, 1000, 1001, 1050, 1070, 1071, 1100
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
    for (size_t i = 0; i < sizeof(goldhen_reference)/sizeof(goldhen_reference[0]); ++i) {
        if (version == goldhen_reference[i]) {
            result.group = ARCADIA_FW_GOLDHEN_REFERENCE;
            break;
        }
    }
    return result;
}

const char *arcadia_firmware_group_name(ArcadiaFirmwareGroup group) {
    switch (group) {
        case ARCADIA_FW_GOLDHEN_REFERENCE: return "GoldHEN reference target (device test pending)";
        case ARCADIA_FW_UNLISTED: return "unlisted target (loader/device test pending)";
        default: return "version unknown";
    }
}
