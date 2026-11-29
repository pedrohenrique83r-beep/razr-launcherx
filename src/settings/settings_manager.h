/**
 * RAZR Launcher - Settings Manager
 */

#ifndef RAZR_SETTINGS_MANAGER_H
#define RAZR_SETTINGS_MANAGER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SETTING_LANGUAGE = 0,
    SETTING_THEME,
    SETTING_ANIMATION_SPEED,
    SETTING_AUTO_UPDATE_LIBRARY,
    SETTING_SHOW_CLOCK,
    SETTING_CONTROLLER_VIBRATION,
    SETTING_SOUND_ENABLED,
    SETTING_GRID_VIEW,
    SETTING_MAX
} SettingType;

typedef struct {
    char language[16];
    char theme_name[64];
    float animation_speed;
    bool auto_update_library;
    bool show_clock;
    bool controller_vibration;
    bool sound_enabled;
    bool grid_view;
} Settings;

bool settings_manager_init(void);
void settings_manager_shutdown(void);
bool settings_manager_load(void);
bool settings_manager_save(void);
void settings_manager_get_defaults(Settings* settings);
const Settings* settings_manager_get(void);
bool settings_manager_set_string(SettingType type, const char* value);
bool settings_manager_set_float(SettingType type, float value);
bool settings_manager_set_bool(SettingType type, bool value);

#ifdef __cplusplus
}
#endif

#endif // RAZR_SETTINGS_MANAGER_H