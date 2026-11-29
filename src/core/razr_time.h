/**
 * RAZR Launcher - Time Utilities
 */

#ifndef RAZR_TIME_H
#define RAZR_TIME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint64_t time_get_milliseconds(void);
uint64_t time_get_microseconds(void);
double time_get_seconds(void);
void time_sleep(uint32_t milliseconds);
void time_busy_wait(uint32_t microseconds);

#ifdef __cplusplus
}
#endif

#endif // RAZR_TIME_H