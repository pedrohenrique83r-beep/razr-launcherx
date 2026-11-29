/**
 * RAZR Launcher - Settings Manager Implementation
 */

#include "settings_manager.h"
#include "core/logger.h"
#include "core/memory.h"
#include "storage/storage_manager.h"
#include <string.h>
#include <stdlib.h>

#define SETTINGS_FILE "settings.json"

static Settings g_settings = {0};
static bool g_initialized = false;

void settings_manager_get_defaults(Settings* settings) {
    if (!settings) return;
    strcpy(settings->language, "pt-BR");
    strcpy(settings->theme_name, "Black Minimal");
    settings->animation_speed = 1.0f;
    settings->auto_update_library = true;
    settings->show_clock = true;
    settings->controller_vibration = true;
    settings->sound_enabled = true;
    settings->grid_view = true;
}

bool settings_manager_init(void) {
    if (g_initialized) return true;
    
    settings_manager_get_defaults(&g_settings);
    
    if (!settings_manager_load()) {
        LOG_INFO("Settings", "Using default settings");
    }
    
    g_initialized = true;
    LOG_INFO("Settings", "Settings manager initialized");
    return true;
}

void settings_manager_shutdown(void) {
    if (!g_initialized) return;
    settings_manager_save();
    g_initialized = false;
    LOG_INFO("Settings", "Settings manager shutdown");
}

bool settings_manager_load(void) {
    if (!g_initialized) return false;
    
    void* json_data = NULL;
    uint64_t json_size = 0;
    StorageResult result = storage_read_file(SETTINGS_FILE, &json_data, &json_size);
    if (result != STORAGE_OK || !json_data) {
        return false;
    }
    
    // Simplified - would parse JSON here
    memory_free(json_data, MEMORY_TAG_STORAGE);
    return true;
}

bool settings_manager_save(void) {
    if (!g_initialized) return false;
    
    // Simplified - would serialize to JSON here
    LOG_INFO("Settings", "Settings saved (stub)");
    return true;
}

const Settings* settings_manager_get(void) {
    return g_initialized ? &g_settings : NULL;
}

bool settings_manager_set_string(SettingType type, const char* value) {
    if (!g_initialized || !value) return false;
    
    switch (type) {
        case SETTING_LANGUAGE:
            strncpy(g_settings.language, value, sizeof(g_settings.language) - 1);
            break;
        case SETTING_THEME:
            strncpy(g_settings.theme_name, value, sizeof(g_settings.theme_name) - 1);
            break;
        default:
            return false;
    }
    return settings_manager_save();
}

bool settings_manager_set_float(SettingType type, float value) {
    if (!g_initialized) return false;
    
    switch (type) {
        case SETTING_ANIMATION_SPEED:
            g_settings.animation_speed = value;
            break;
        default:
            return false;
    }
    return settings_manager_save();
}

bool settings_manager_set_bool(SettingType type, bool value) {
    if (!g_initialized) return false;
    
    switch (type) {
        case SETTING_AUTO_UPDATE_LIBRARY:
            g_settings.auto_update_library = value;
            break;
        case SETTING_SHOW_CLOCK:
            g_settings.show_clock = value;
            break;
        case SETTING_CONTROLLER_VIBRATION:
            g_settings.controller_vibration = value;
            break;
        case SETTING_SOUND_ENABLED:
            g_settings.sound_enabled = value;
            break;
        case SETTING_GRID_VIEW:
            g_settings.grid_view = value;
            break;
        default:
            return false;
    }
    return settings_manager_save();
}