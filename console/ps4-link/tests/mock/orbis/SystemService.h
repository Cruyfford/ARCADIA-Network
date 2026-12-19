#ifndef MOCK_ORBIS_SYSTEMSERVICE_H
#define MOCK_ORBIS_SYSTEMSERVICE_H
#include <stdint.h>
enum LaunchApp_Flag {LaunchApp_None=0};
typedef struct {uint32_t size,user_id,app_opt;uint64_t crash_report;enum LaunchApp_Flag LaunchAppCheck_flag;} LncAppParam;
#endif
