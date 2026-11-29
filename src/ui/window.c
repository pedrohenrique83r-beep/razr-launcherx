/**
 * RAZR Launcher - Window Management Implementation
 */

#include "window.h"
#include "core/logger.h"
#include "core/memory.h"
#include "core/razr_time.h"
#include <string.h>

#if defined(__PS4__) || defined(__ORBIS__)
#include <videoout.h>
#include <gnm.h>
#else
// Native platform (SDL2 or similar would be used here)
// For now, we'll create a stub for development
#include <stdio.h>
#endif

// =============================================================================
// WINDOW STRUCTURE
// =============================================================================

struct Window {
    uint32_t width;
    uint32_t height;
    uint32_t refresh_rate;
    bool fullscreen;
    bool vsync;
    bool hdr;
    char title[256];
    bool initialized;
    
#if defined(__PS4__) || defined(__ORBIS__)
    // PS4 Video Out
    SceVideoOutHandle video_handle;
    SceVideoOutBufferAttribute buffer_attr;
    SceVideoOutFlipRate flip_rate;
    uint32_t buffer_count;
    void* buffers[3];
    SceGnmRenderTarget render_targets[3];
    SceGnmDepthStencil depth_stencil;
#else
    // Native platform stub
    void* native_window;
    void* native_context;
#endif
};

// =============================================================================
// PS4 IMPLEMENTATION
// =============================================================================

#if defined(__PS4__) || defined(__ORBIS__)

static WindowResult window_init_ps4(Window* window, const WindowConfig* config)
{
    // Initialize video output
    SceVideoOutConfiguration config_vid = {0};
    config_vid.resolution = SCE_VIDEO_OUT_RESOLUTION_1920x1080;
    config_vid.format = SCE_VIDEO_OUT_PIXEL_FORMAT_8888;
    config_vid.type = SCE_VIDEO_OUT_TYPE_HDMI;
    
    int ret = sceVideoOutOpen(&window->video_handle, &config_vid);
    if (ret < 0) {
        LOG_ERROR("Window", "Failed to open video out: 0x%08X", ret);
        return WINDOW_ERROR_CREATE;
    }

    // Get buffer attributes
    ret = sceVideoOutGetBufferAttribute(window->video_handle, &window->buffer_attr);
    if (ret < 0) {
        LOG_ERROR("Window", "Failed to get buffer attributes: 0x%08X", ret);
        return WINDOW_ERROR_CREATE;
    }

    window->width = config ? config->width : 1920;
    window->height = config ? config->height : 1080;
    window->refresh_rate = config ? config->refresh_rate : 60;
    window->fullscreen = config ? config->fullscreen : true;
    window->vsync = config ? config->vsync : true;
    window->hdr = config ? config->hdr : false;
    
    if (config && config->title) {
        strncpy(window->title, config->title, sizeof(window->title) - 1);
    }

    // Set flip rate
    window->flip_rate = window->vsync ? SCE_VIDEO_OUT_FLIP_RATE_60HZ : SCE_VIDEO_OUT_FLIP_RATE_UNLIMITED;
    sceVideoOutSetFlipRate(window->video_handle, window->flip_rate);

    // Allocate buffers (typically 2-3 for double/triple buffering)
    window->buffer_count = 2;
    for (uint32_t i = 0; i < window->buffer_count; i++) {
        // In real implementation, allocate GNM render targets here
        window->buffers[i] = NULL;
        // sceGnmCreateRenderTarget(...)
    }

    window->initialized = true;
    LOG_INFO("Window", "PS4 window created: %dx%d @ %dHz", window->width, window->height, window->refresh_rate);
    return WINDOW_OK;
}

static void window_shutdown_ps4(Window* window)
{
    if (!window->initialized) return;
    
    // Free render targets
    for (uint32_t i = 0; i < window->buffer_count; i++) {
        if (window->buffers[i]) {
            // sceGnmDestroyRenderTarget(...)
        }
    }

    sceVideoOutClose(window->video_handle);
    window->initialized = false;
    LOG_INFO("Window", "PS4 window destroyed");
}

static void window_present_ps4(Window* window)
{
    if (!window->initialized) return;
    
    // Flip buffers
    sceVideoOutFlip(window->video_handle, 0); // buffer index
}

#else

// =============================================================================
// NATIVE PLATFORM STUB (for development/testing)
// =============================================================================

static WindowResult window_init_native(Window* window, const WindowConfig* config)
{
    window->width = config ? config->width : 1920;
    window->height = config ? config->height : 1080;
    window->refresh_rate = config ? config->refresh_rate : 60;
    window->fullscreen = config ? config->fullscreen : false;
    window->vsync = config ? config->vsync : true;
    window->hdr = config ? config->hdr : false;
    
    if (config && config->title) {
        strncpy(window->title, config->title, sizeof(window->title) - 1);
    } else {
        strcpy(window->title, "RAZR Launcher (Development)");
    }

    window->native_window = NULL; // Would be SDL_Window* in real implementation
    window->native_context = NULL; // Would be OpenGL/Vulkan context
    
    window->initialized = true;
    LOG_INFO("Window", "Native window created: %dx%d @ %dHz", window->width, window->height, window->refresh_rate);
    return WINDOW_OK;
}

static void window_shutdown_native(Window* window)
{
    if (!window->initialized) return;
    window->initialized = false;
    LOG_INFO("Window", "Native window destroyed");
}

static void window_present_native(Window* window)
{
    if (!window->initialized) return;
    // Would call SDL_GL_SwapWindow or similar
}

#endif

// =============================================================================
// PUBLIC FUNCTIONS
// =============================================================================

WindowResult window_create(Window** window, const char* title, uint32_t width, uint32_t height)
{
    WindowConfig config = {0};
    config.width = width;
    config.height = height;
    config.title = title;
    config.fullscreen = true;
    config.vsync = true;
    config.hdr = false;
    config.refresh_rate = 60;
    
    return window_create_ex(window, &config);
}

WindowResult window_create_ex(Window** window, const WindowConfig* config)
{
    if (!window) return WINDOW_ERROR;
    
    Window* w = mem_alloc(sizeof(Window));
    if (!w) return WINDOW_ERROR;
    
    memset(w, 0, sizeof(Window));
    
    WindowResult result;
#if defined(__PS4__) || defined(__ORBIS__)
    result = window_init_ps4(w, config);
#else
    result = window_init_native(w, config);
#endif
    
    if (result != WINDOW_OK) {
        mem_free(w);
        return result;
    }
    
    *window = w;
    return WINDOW_OK;
}

void window_destroy(Window* window)
{
    if (!window) return;
    
#if defined(__PS4__) || defined(__ORBIS__)
    window_shutdown_ps4(window);
#else
    window_shutdown_native(window);
#endif
    
    mem_free(window);
}

void window_present(Window* window)
{
    if (!window || !window->initialized) return;
    
#if defined(__PS4__) || defined(__ORBIS__)
    window_present_ps4(window);
#else
    window_present_native(window);
#endif
}

void window_set_title(Window* window, const char* title)
{
    if (!window || !title) return;
    strncpy(window->title, title, sizeof(window->title) - 1);
    
#if defined(__PS4__) || defined(__ORBIS__)
    // PS4 doesn't have window titles in the same way
#else
    // SDL_SetWindowTitle(window->native_window, title);
#endif
}

void window_get_size(Window* window, uint32_t* width, uint32_t* height)
{
    if (!window) return;
    if (width) *width = window->width;
    if (height) *height = window->height;
}

void window_set_size(Window* window, uint32_t width, uint32_t height)
{
    if (!window) return;
    window->width = width;
    window->height = height;
    // Would resize native window and recreate render targets
}

void window_set_fullscreen(Window* window, bool fullscreen)
{
    if (!window) return;
    window->fullscreen = fullscreen;
    // Would toggle fullscreen on native platform
}

bool window_is_fullscreen(Window* window)
{
    return window ? window->fullscreen : false;
}

void window_set_vsync(Window* window, bool vsync)
{
    if (!window) return;
    window->vsync = vsync;
    
#if defined(__PS4__) || defined(__ORBIS__)
    window->flip_rate = vsync ? SCE_VIDEO_OUT_FLIP_RATE_60HZ : SCE_VIDEO_OUT_FLIP_RATE_UNLIMITED;
    sceVideoOutSetFlipRate(window->video_handle, window->flip_rate);
#endif
}

bool window_get_vsync(Window* window)
{
    return window ? window->vsync : false;
}

void* window_get_native_handle(Window* window)
{
    if (!window) return NULL;
#if defined(__PS4__) || defined(__ORBIS__)
    return (void*)(uintptr_t)window->video_handle;
#else
    return window->native_window;
#endif
}

#if defined(__PS4__) || defined(__ORBIS__)
int window_get_video_handle(Window* window)
{
    return window ? (int)window->video_handle : -1;
}
#endif