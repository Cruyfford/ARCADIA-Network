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
    static const struct { uint32_t raw; unsigned major, minor; } reference[] = {
        {0x05050001,5,5}, {0x06710001,6,71}, {0x06720001,6,72},
        {0x09000001,9,0}, {0x09600001,9,60}, {0x10000001,10,0},
        {0x10010001,10,1}, {0x10500001,10,50}, {0x10700001,10,70},
        {0x10710001,10,71}, {0x11000001,11,0}
    };
    for (size_t i = 0; i < sizeof(reference)/sizeof(reference[0]); ++i)
        check(reference[i].raw, reference[i].major, reference[i].minor, ARCADIA_FW_GOLDHEN_REFERENCE);
    check(0x04740001,4,74,ARCADIA_FW_UNLISTED);
    check(0x05070001,5,7,ARCADIA_FW_UNLISTED);
    check(0x07020001,7,2,ARCADIA_FW_UNLISTED);
    check(0x07550001,7,55,ARCADIA_FW_UNLISTED);
    check(0x12000001,12,0,ARCADIA_FW_UNLISTED);
    check(0x13520001,13,52,ARCADIA_FW_UNLISTED);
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
