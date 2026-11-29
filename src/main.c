/**
 * RAZR Launcher - Main Entry Point
 * 
 * Professional homebrew launcher for PlayStation 4.
 * Developed by RAZR Software.
 * 
 * This is the main entry point for the application.
 * It initializes all subsystems and runs the main loop.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "core/logger.h"
#include "core/application.h"
#include "core/memory.h"
#include "core/razr_time.h"
#include "compatibility/firmware.h"
#include "ui/renderer.h"
#include "ui/window.h"
#include "input/input_manager.h"
#include "storage/storage_manager.h"
#include "library/library_manager.h"
#include "themes/theme_manager.h"
#include "settings/settings_manager.h"

// =============================================================================
// GLOBAL STATE
// =============================================================================

static Application g_app = {0};
static bool g_running = false;

// =============================================================================
// FORWARD DECLARATIONS
// =============================================================================

static int initialize_application(void);
static void run_main_loop(void);
static void shutdown_application(void);
static void handle_error(const char* message, int error_code);

// =============================================================================
// MAIN ENTRY POINT
// =============================================================================

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    // Initialize logger first (minimal setup for early logging)
    logger_init_minimal();
    LOG_INFO("APP", "RAZR Launcher v1.0.0 starting...");
    LOG_INFO("APP", "Developed by RAZR Software");

    // Initialize application
    int result = initialize_application();
    if (result != 0) {
        LOG_INFO("APP", "Failed to initialize application");
        return EXIT_FAILURE;
    }

    LOG_INFO("APP", "Application initialized successfully");

    // Run main loop
    run_main_loop();

    // Shutdown
    shutdown_application();

    LOG_INFO("APP", "RAZR Launcher shutdown complete");
    logger_shutdown();

    return EXIT_SUCCESS;
}

// =============================================================================
// INITIALIZATION
// =============================================================================

static int initialize_application(void)
{
    // Initialize memory system
    if (memory_init() != MEMORY_OK) {
        return -1;
    }

    // Initialize firmware compatibility layer
    if (firmware_init() != FIRMWARE_OK) {
        LOG_WARN("APP", "Firmware compatibility layer initialization had issues");
    }

    // Initialize storage
    if (storage_init() != STORAGE_OK) {
        return -2;
    }

    // Initialize settings
    if (!settings_manager_init()) {
        return -3;
    }

    // Initialize theme manager
    if (!theme_manager_init()) {
        return -4;
    }

    // Initialize input manager
    if (input_init() != INPUT_OK) {
        return -5;
    }

    // Initialize UI renderer
    if (renderer_init() != RENDERER_OK) {
        return -6;
    }

    // Create main window
    if (window_create(&g_app.window, "RAZR Launcher", 1920, 1080) != WINDOW_OK) {
        return -7;
    }

    // Initialize library manager
    if (!library_manager_init()) {
        return -8;
    }

    // Load library database
    if (library_load_database() != LIBRARY_OK) {
        LOG_WARN("APP", "Could not load library database, starting fresh");
    }

    // Initialize application state
    g_app.state = APP_STATE_MAIN_MENU;
    g_app.running = true;

    return 0;
}

// =============================================================================
// MAIN LOOP
// =============================================================================

static void run_main_loop(void)
{
    g_running = true;
    uint64_t last_frame_time = 0;
    uint64_t current_time = 0;
    float delta_time = 0.0f;

    LOG_INFO("APP", "Entering main loop");

    while (g_running && g_app.running) {
        current_time = time_get_milliseconds();
        delta_time = (last_frame_time > 0) ? (current_time - last_frame_time) / 1000.0f : 0.016f;
        last_frame_time = current_time;

        // Process input
        input_poll();
        InputState input_state = *input_get_state(0);

        // Handle system events
        if (input_state.buttons & INPUT_BUTTON_PS) {
            // PS button pressed - could show system overlay
            LOG_DEBUG("APP", "PS button pressed");
        }

        // Update application state
        application_update(&g_app, delta_time, &input_state);

        // Render frame
        renderer_begin_frame();
        application_render(&g_app);
        renderer_end_frame();

        // Present
        window_present(g_app.window);

        // Cap frame rate (60 FPS = ~16.67ms)
        uint64_t frame_time = time_get_milliseconds() - current_time;
        if (frame_time < 16) {
            time_sleep(16 - frame_time);
        }
    }

    LOG_INFO("APP", "Exiting main loop");
}

// =============================================================================
// SHUTDOWN
// =============================================================================

static void shutdown_application(void)
{
    LOG_INFO("APP", "Shutting down application...");

    // Save library database
    library_save_database();

    // Shutdown in reverse order
    library_manager_shutdown();
    window_destroy(g_app.window);
    renderer_shutdown();
    input_shutdown();
    theme_manager_shutdown();
    settings_manager_shutdown();
    storage_shutdown();
    firmware_shutdown();
    memory_shutdown();

    LOG_INFO("APP", "All systems shut down");
}

// =============================================================================
// ERROR HANDLING
// =============================================================================

static void handle_error(const char* message, int error_code)
{
    LOG_ERROR("APP", "%s (code: %d)", message, error_code);
    
    // Try to show error on screen if renderer is available
    if (g_app.window) {
        renderer_begin_frame();
        renderer_draw_text(100, 100, 1.0f, 0xFFFF0000, "ERROR: %s", message);
        renderer_draw_text(100, 140, 1.0f, 0xFFFFFFFF, "Code: %d", error_code);
        renderer_draw_text(100, 180, 1.0f, 0xFFFFFFFF, "Check logs for details");
        renderer_end_frame();
        window_present(g_app.window);
        time_sleep(5000); // Show error for 5 seconds
    }
}