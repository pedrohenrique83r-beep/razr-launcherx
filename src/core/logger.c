/**
 * RAZR Launcher - Logging System Implementation
 */

#include "logger.h"
#include <stdarg.h>
#include <time.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>

// =============================================================================
// GLOBAL STATE
// =============================================================================

static LoggerConfig g_logger = {
    .min_level = LOG_LEVEL_INFO,
    .use_colors = true,
    .show_timestamp = true,
    .show_level = true,
    .show_module = true,
    .output = NULL
};

static const char* LEVEL_NAMES[] = {
    "NONE", "ERROR", "WARN", "INFO", "DEBUG", "TRACE"
};

static const char* RESET_COLOR = "\033[0m";
static const char* COLOR_CODES[] = {
    "\033[0m",       // NONE
    "\033[31m",      // ERROR - Red
    "\033[33m",      // WARN  - Yellow
    "\033[32m",      // INFO  - Green
    "\033[36m",      // DEBUG - Cyan
    "\033[37m"       // TRACE - White
};

// =============================================================================
// HELPER FUNCTIONS
// =============================================================================

static void get_timestamp(char* buffer, size_t size)
{
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    strftime(buffer, size, "%H:%M:%S", tm_info);
}

static FILE* get_output(void)
{
    return g_logger.output ? g_logger.output : stdout;
}

// =============================================================================
// PUBLIC FUNCTIONS
// =============================================================================

void logger_init(LoggerConfig* config)
{
    if (config) {
        g_logger = *config;
    }
    
    if (!g_logger.output) {
        g_logger.output = stdout;
    }
    
    // Check if output supports colors (TTY)
    // In a real PS4 environment, this would be different
    g_logger.use_colors = g_logger.use_colors && isatty(fileno(get_output()));
}

void logger_init_minimal(void)
{
    g_logger.min_level = LOG_LEVEL_INFO;
    g_logger.use_colors = false;
    g_logger.show_timestamp = true;
    g_logger.show_level = true;
    g_logger.show_module = true;
    g_logger.output = stdout;
}

void logger_shutdown(void)
{
    if (g_logger.output && g_logger.output != stdout && g_logger.output != stderr) {
        fclose(g_logger.output);
        g_logger.output = NULL;
    }
}

void logger_set_level(LogLevel level)
{
    if (level <= LOG_LEVEL_TRACE) {
        g_logger.min_level = level;
    }
}

LogLevel logger_get_level(void)
{
    return g_logger.min_level;
}

void logger_log(LogLevel level, const char* module, const char* fmt, ...)
{
    if (level > g_logger.min_level || level == LOG_LEVEL_NONE) {
        return;
    }

    FILE* out = get_output();
    char timestamp[32] = {0};
    va_list args;

    // Timestamp
    if (g_logger.show_timestamp) {
        get_timestamp(timestamp, sizeof(timestamp));
        fprintf(out, "[%s] ", timestamp);
    }

    // Level
    if (g_logger.show_level) {
        if (g_logger.use_colors) {
            fprintf(out, "%s[%s]%s ", COLOR_CODES[level], LEVEL_NAMES[level], RESET_COLOR);
        } else {
            fprintf(out, "[%s] ", LEVEL_NAMES[level]);
        }
    }

    // Module
    if (g_logger.show_module && module) {
        fprintf(out, "[%s] ", module);
    }

    // Message
    va_start(args, fmt);
    vfprintf(out, fmt, args);
    va_end(args);

    fprintf(out, "\n");
    fflush(out);
}