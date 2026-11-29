/**
 * RAZR Launcher - Window Management
 * 
 * Abstract window interface for PS4 and native platforms.
 */

#ifndef RAZR_WINDOW_H
#define RAZR_WINDOW_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// =============================================================================
// RESULT CODES
// =============================================================================

typedef enum {
    WINDOW_OK = 0,
    WINDOW_ERROR = -1,
    WINDOW_ERROR_CREATE = -2,
    WINDOW_ERROR_CONTEXT = -3,
    WINDOW_ERROR_NOT_INITIALIZED = -4,
} WindowResult;

// =============================================================================
// WINDOW TYPES
// =============================================================================

typedef struct Window Window;

typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t refresh_rate;
    bool fullscreen;
    bool vsync;
    bool hdr;
    const char* title;
} WindowConfig;

// =============================================================================
// FUNCTION DECLARATIONS
// =============================================================================

WindowResult window_create(Window** window, const char* title, uint32_t width, uint32_t height);
WindowResult window_create_ex(Window** window, const WindowConfig* config);
void window_destroy(Window* window);

void window_present(Window* window);
void window_set_title(Window* window, const char* title);
void window_get_size(Window* window, uint32_t* width, uint32_t* height);
void window_set_size(Window* window, uint32_t width, uint32_t height);
void window_set_fullscreen(Window* window, bool fullscreen);
bool window_is_fullscreen(Window* window);
void window_set_vsync(Window* window, bool vsync);
bool window_get_vsync(Window* window);

void* window_get_native_handle(Window* window); // For platform-specific use

// PS4-specific
#if defined(__PS4__) || defined(__ORBIS__)
int window_get_video_handle(Window* window);
#endif

#ifdef __cplusplus
}
#endif

#endif // RAZR_WINDOW_H