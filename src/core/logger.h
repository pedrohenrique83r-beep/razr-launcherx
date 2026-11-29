/**
 * RAZR Launcher - Logging System
 * 
 * Unified logging with multiple levels and outputs.
 */

#ifndef RAZR_LOGGER_H
#define RAZR_LOGGER_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

// =============================================================================
// LOG LEVELS
// =============================================================================

typedef enum {
    LOG_LEVEL_NONE = 0,
    LOG_LEVEL_ERROR = 1,
    LOG_LEVEL_WARN = 2,
    LOG_LEVEL_INFO = 3,
    LOG_LEVEL_DEBUG = 4,
    LOG_LEVEL_TRACE = 5
} LogLevel;

// =============================================================================
// LOG CONTEXT
// =============================================================================

typedef struct {
    LogLevel min_level;
    bool use_colors;
    bool show_timestamp;
    bool show_level;
    bool show_module;
    FILE* output;
} LoggerConfig;

// =============================================================================
// FUNCTION DECLARATIONS
// =============================================================================

void logger_init(LoggerConfig* config);
void logger_init_minimal(void);
void logger_shutdown(void);
void logger_set_level(LogLevel level);
LogLevel logger_get_level(void);

// Logging macros
#define LOG_TRACE(module, fmt, ...) logger_log(LOG_LEVEL_TRACE, module, fmt, ##__VA_ARGS__)
#define LOG_DEBUG(module, fmt, ...) logger_log(LOG_LEVEL_DEBUG, module, fmt, ##__VA_ARGS__)
#define LOG_INFO(module, fmt, ...) logger_log(LOG_LEVEL_INFO, module, fmt, ##__VA_ARGS__)
#define LOG_WARN(module, fmt, ...) logger_log(LOG_LEVEL_WARN, module, fmt, ##__VA_ARGS__)
#define LOG_ERROR(module, fmt, ...) logger_log(LOG_LEVEL_ERROR, module, fmt, ##__VA_ARGS__)

// Internal function
void logger_log(LogLevel level, const char* module, const char* fmt, ...);

#endif // RAZR_LOGGER_H