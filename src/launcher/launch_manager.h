/**
 * RAZR Launcher - Launch Manager
 */

#ifndef RAZR_LAUNCH_MANAGER_H
#define RAZR_LAUNCH_MANAGER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    LAUNCH_RESULT_SUCCESS = 0,
    LAUNCH_RESULT_NOT_FOUND,
    LAUNCH_RESULT_INCOMPATIBLE,
    LAUNCH_RESULT_PERMISSION_DENIED,
    LAUNCH_RESULT_ERROR
} LaunchResult;

typedef struct {
    char title_id[32];
    char name[256];
    char launch_path[512];
    char launch_params[1024];
} LaunchInfo;

bool launch_manager_init(void);
void launch_manager_shutdown(void);
LaunchResult launch_title(const LaunchInfo* info);
bool launch_manager_can_launch(const char* title_id);

#ifdef __cplusplus
}
#endif

#endif // RAZR_LAUNCH_MANAGER_H