/**
 * RAZR Launcher - Time Utilities Implementation
 */

#include "razr_time.h"
#include <time.h>
#include <unistd.h>
#include <stdint.h>

#if defined(__PS4__) || defined(__ORBIS__)
#include <kernel.h>
#include <sys/time.h>
#endif

uint64_t time_get_milliseconds(void)
{
#if defined(__PS4__) || defined(__ORBIS__)
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
#endif
}

uint64_t time_get_microseconds(void)
{
#if defined(__PS4__) || defined(__ORBIS__)
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
#endif
}

double time_get_seconds(void)
{
#if defined(__PS4__) || defined(__ORBIS__)
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1000000000.0;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1000000000.0;
#endif
}

void time_sleep(uint32_t milliseconds)
{
#if defined(__PS4__) || defined(__ORBIS__)
    // PS4 sleep implementation
    usleep(milliseconds * 1000);
#else
    usleep(milliseconds * 1000);
#endif
}

void time_busy_wait(uint32_t microseconds)
{
#if defined(__PS4__) || defined(__ORBIS__)
    // PS4 busy wait implementation
    struct timespec req;
    req.tv_sec = microseconds / 1000000;
    req.tv_nsec = (microseconds % 1000000) * 1000;
    nanosleep(&req, NULL);
#else
    struct timespec req;
    req.tv_sec = microseconds / 1000000;
    req.tv_nsec = (microseconds % 1000000) * 1000;
    nanosleep(&req, NULL);
#endif
}