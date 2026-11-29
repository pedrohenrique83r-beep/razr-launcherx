/**
 * RAZR Launcher - Theme Manager
 */

#ifndef RAZR_THEME_MANAGER_H
#define RAZR_THEME_MANAGER_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t primary_color;
    uint32_t secondary_color;
    uint32_t accent_color;
    uint32_t background_color;
    uint32_t text_color;
    uint32_t panel_color;
    uint32_t border_color;
    uint32_t highlight_color;
    float panel_opacity;
    float corner_radius;
    char wallpaper_path[512];
    char name[64];
} Theme;

typedef enum {
    THEME_CAT_AUTOMOTIVE = 0,
    THEME_CAT_GAMES,
    THEME_CAT_MINIMAL,
    THEME_CAT_FUTURISTIC,
    THEME_CAT_CUSTOM
} ThemeCategory;

bool theme_manager_init(void);
void theme_manager_shutdown(void);
bool theme_manager_load_theme(const char* path);
bool theme_manager_save_theme(const char* path, const Theme* theme);
void theme_manager_apply_theme(const Theme* theme);
const Theme* theme_manager_get_current(void);
size_t theme_manager_get_builtin_themes(Theme** out_themes, size_t max_themes);

#ifdef __cplusplus
}
#endif

#endif // RAZR_THEME_MANAGER_H