/**
 * RAZR Launcher - Application Core
 * 
 * Main application state machine and core types.
 */

#ifndef RAZR_APPLICATION_H
#define RAZR_APPLICATION_H

#include <stdint.h>
#include <stdbool.h>
#include "window.h"
#include "input/input_manager.h"

// =============================================================================
// APPLICATION STATES
// =============================================================================

typedef enum {
    APP_STATE_BOOT = 0,
    APP_STATE_MAIN_MENU,
    APP_STATE_LIBRARY,
    APP_STATE_LIBRARY_GAMES,
    APP_STATE_LIBRARY_APPS,
    APP_STATE_LIBRARY_HOMEBREW,
    APP_STATE_LIBRARY_TOOLS,
    APP_STATE_LIBRARY_FAVORITES,
    APP_STATE_LIBRARY_MANUAL,
    APP_STATE_SETTINGS,
    APP_STATE_SETTINGS_APPEARANCE,
    APP_STATE_SETTINGS_LIBRARY,
    APP_STATE_SETTINGS_THEMES,
    APP_STATE_SETTINGS_CONTROLS,
    APP_STATE_SETTINGS_LANGUAGE,
    APP_STATE_SETTINGS_PERFORMANCE,
    APP_STATE_SETTINGS_STORAGE,
    APP_STATE_SETTINGS_UPDATES,
    APP_STATE_SETTINGS_ABOUT,
    APP_STATE_THEMES,
    APP_STATE_THEME_EDITOR,
    APP_STATE_THEME_CREATOR,
    APP_STATE_SEARCH,
    APP_STATE_GAME_DETAILS,
    APP_STATE_MANUAL_ADD,
    APP_STATE_MANUAL_EDIT,
    APP_STATE_COLLECTIONS,
    APP_STATE_ERROR,
    APP_STATE_EXITING
} AppState;

// =============================================================================
// APPLICATION STRUCTURE
// =============================================================================

typedef struct {
    AppState state;
    AppState previous_state;
    bool running;
    Window* window;
    uint32_t width;
    uint32_t height;
    float scale_factor;
} Application;

// =============================================================================
// FUNCTION DECLARATIONS
// =============================================================================

void application_update(Application* app, float delta_time, const InputState* input);
void application_render(const Application* app);
void application_change_state(Application* app, AppState new_state);
void application_push_state(Application* app, AppState new_state);
void application_pop_state(Application* app);

#endif // RAZR_APPLICATION_H