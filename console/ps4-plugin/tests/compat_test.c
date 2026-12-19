#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "compat.h"

typedef struct { size_t Size; char VersionString[28]; uint32_t Version; } MockVersion;
static uint32_t fake_version;
static int fake_rc;

int32_t sceKernelGetSystemSwVersion(MockVersion *v) {
    assert(v->Size == sizeof(*v));
    v->Version = fake_version;
    return fake_rc;
}
extern int32_t plugin_load(int32_t, const char *[]);
extern int32_t plugin_unload(int32_t, const char *[]);
extern uint32_t arcadia_reported_firmware(void);
extern int arcadia_firmware_group(void);
extern int arcadia_system_integration_enabled(void);

static void check(uint32_t raw, unsigned major, unsigned minor, ArcadiaFirmwareGroup group) {
    ArcadiaCompatibility result = arcadia_classify_firmware(raw, 1);
    assert(result.major == major && result.minor == minor);
    assert(result.group == group);
    assert(!result.system_integration_enabled);
    fake_version = raw; fake_rc = 0;
    assert(plugin_load(0, NULL) == 0);
    assert(arcadia_reported_firmware() == raw);
    assert(arcadia_firmware_group() == (int)group);
    assert(!arcadia_system_integration_enabled());
    assert(plugin_unload(0, NULL) == 0);
    assert(arcadia_reported_firmware() == 0);
}
int main(void) {
    /* Each explicit reference is validated through the real parser and plugin
       lifecycle, including raw BCD encoding and disabled system integration. */
    static const struct { unsigned version; ArcadiaFirmwareGroup group; } reference[] = {
#define ARCADIA_TARGET(version, group) {version, group},
#include "firmware_targets.inc"
#undef ARCADIA_TARGET
    };
    assert(sizeof(reference)/sizeof(reference[0])==56);
    for(size_t i=0;i<sizeof(reference)/sizeof(reference[0]);i++){
        unsigned v=reference[i].version, major=v/100, minor=v%100;
        uint32_t raw=(uint32_t)((major/10)<<28)|((major%10)<<24)|((minor/10)<<20)|((minor%10)<<16)|1u;
        check(raw,major,minor,reference[i].group);
    }
    /* Known regressions across source tiers, independent of catalog loop. */
    check(0x05050001,5,5,ARCADIA_FW_GOLDHEN_REFERENCE);
    check(0x05070001,5,7,ARCADIA_FW_GOLDHEN_EXTENDED);
    check(0x06000001,6,0,ARCADIA_FW_GOLDHEN_B19);
    check(0x14040001,14,4,ARCADIA_FW_GOLDHEN_B19);
    check(0x04050001,4,5,ARCADIA_FW_LEGACY_REFERENCE);
    check(0x12000001,12,0,ARCADIA_FW_GOLDHEN_EXTENDED);
    check(0x13520001,13,52,ARCADIA_FW_GOLDHEN_EXTENDED);
    check(0x14050001,14,5,ARCADIA_FW_UNLISTED);
    check(0x03000001,3,0,ARCADIA_FW_UNLISTED);
    check(0x14990001,14,99,ARCADIA_FW_UNLISTED);
    check(0x00ff0001,0,0,ARCADIA_FW_UNKNOWN);
    check(0x010a0001,0,0,ARCADIA_FW_UNKNOWN);
    check(0,0,0,ARCADIA_FW_UNKNOWN);
    fake_version = 0x09000001; fake_rc = -1;
    assert(plugin_load(0,NULL) == 0);
    assert(arcadia_reported_firmware() == 0);
    assert(arcadia_firmware_group() == ARCADIA_FW_UNKNOWN);
    assert(!arcadia_system_integration_enabled());
    plugin_unload(0,NULL);
    return 0;
}
