/**
 * RAZR Launcher - Theme Manager Implementation
 */

#include "theme_manager.h"
#include "core/logger.h"
#include "core/memory.h"
#include "storage/storage_manager.h"
#include <string.h>

#define THEMES_FILE "themes.json"
#define CURRENT_THEME_FILE "current_theme.json"
#define MAX_BUILTIN_THEMES 32

static Theme g_current_theme = {0};
static Theme g_builtin_themes[MAX_BUILTIN_THEMES];
static size_t g_builtin_count = 0;
static bool g_initialized = false;

static void theme_create_builtin(void) {
    // Black Minimal
    Theme t = {0};
    strcpy(t.name, "Black Minimal");
    t.primary_color = 0xFF000000;
    t.secondary_color = 0xFF1A1A1A;
    t.accent_color = 0xFF007AFF;
    t.background_color = 0xFF000000;
    t.text_color = 0xFFFFFFFF;
    t.panel_color = 0xFF1A1A1A;
    t.border_color = 0xFF333333;
    t.highlight_color = 0xFF007AFF;
    t.panel_opacity = 0.95f;
    t.corner_radius = 8.0f;
    g_builtin_themes[g_builtin_count++] = t;

    // Pure Black
    t = (Theme){0};
    strcpy(t.name, "Pure Black");
    t.primary_color = 0xFF000000;
    t.secondary_color = 0xFF000000;
    t.accent_color = 0xFFFFFFFF;
    t.background_color = 0xFF000000;
    t.text_color = 0xFFFFFFFF;
    t.panel_color = 0xFF0D0D0D;
    t.border_color = 0xFF1A1A1A;
    t.highlight_color = 0xFFFFFFFF;
    t.panel_opacity = 1.0f;
    t.corner_radius = 0.0f;
    g_builtin_themes[g_builtin_count++] = t;

    // Dark Gray
    t = (Theme){0};
    strcpy(t.name, "Dark Gray");
    t.primary_color = 0xFF1A1A1A;
    t.secondary_color = 0xFF2A2A2A;
    t.accent_color = 0xFF00D4AA;
    t.background_color = 0xFF121212;
    t.text_color = 0xFFE0E0E0;
    t.panel_color = 0xFF2A2A2A;
    t.border_color = 0xFF3A3A3A;
    t.highlight_color = 0xFF00D4AA;
    t.panel_opacity = 0.95f;
    t.corner_radius = 8.0f;
    g_builtin_themes[g_builtin_count++] = t;

    // Midnight Blue
    t = (Theme){0};
    strcpy(t.name, "Midnight Blue");
    t.primary_color = 0xFF0A1628;
    t.secondary_color = 0xFF142848;
    t.accent_color = 0xFF00B4D8;
    t.background_color = 0xFF051020;
    t.text_color = 0xFFE8F4FD;
    t.panel_color = 0xFF142848;
    t.border_color = 0xFF1E3A5F;
    t.highlight_color = 0xFF00B4D8;
    t.panel_opacity = 0.95f;
    t.corner_radius = 10.0f;
    g_builtin_themes[g_builtin_count++] = t;

    // BMW M Motorsport
    t = (Theme){0};
    strcpy(t.name, "BMW M Motorsport");
    t.primary_color = 0xFF000000;
    t.secondary_color = 0xFF1A1A1A;
    t.accent_color = 0xFF00D4FF;
    t.background_color = 0xFF000000;
    t.text_color = 0xFFFFFFFF;
    t.panel_color = 0xFF1A1A1A;
    t.border_color = 0xFF0066CC;
    t.highlight_color = 0xFF00D4FF;
    t.panel_opacity = 0.95f;
    t.corner_radius = 6.0f;
    g_builtin_themes[g_builtin_count++] = t;

    // Ferrari Racing
    t = (Theme){0};
    strcpy(t.name, "Ferrari Racing");
    t.primary_color = 0xFF1A0000;
    t.secondary_color = 0xFF2A0A0A;
    t.accent_color = 0xFFFF2800;
    t.background_color = 0xFF0D0000;
    t.text_color = 0xFFFFFFFF;
    t.panel_color = 0xFF2A0A0A;
    t.border_color = 0xFF661A1A;
    t.highlight_color = 0xFFFF2800;
    t.panel_opacity = 0.95f;
    t.corner_radius = 8.0f;
    g_builtin_themes[g_builtin_count++] = t;

    // Cyber Neon
    t = (Theme){0};
    strcpy(t.name, "Cyber Neon");
    t.primary_color = 0xFF0A0A1A;
    t.secondary_color = 0xFF1A1A3A;
    t.accent_color = 0xFF00FFFF;
    t.background_color = 0xFF050510;
    t.text_color = 0xFF00FFFF;
    t.panel_color = 0xFF1A1A3A;
    t.border_color = 0xFF00FFFF;
    t.highlight_color = 0xFFFF00FF;
    t.panel_opacity = 0.9f;
    t.corner_radius = 4.0f;
    g_builtin_themes[g_builtin_count++] = t;

    // Synthwave
    t = (Theme){0};
    strcpy(t.name, "Synthwave");
    t.primary_color = 0xFF2A0A3A;
    t.secondary_color = 0xFF3A1A4A;
    t.accent_color = 0xFFFF00AA;
    t.background_color = 0xFF1A0520;
    t.text_color = 0xFFFFCCFF;
    t.panel_color = 0xFF3A1A4A;
    t.border_color = 0xFFFF00AA;
    t.highlight_color = 0xFF00FFAA;
    t.panel_opacity = 0.9f;
    t.corner_radius = 12.0f;
    g_builtin_themes[g_builtin_count++] = t;
}

bool theme_manager_init(void) {
    if (g_initialized) return true;
    
    theme_create_builtin();
    
    // Try to load saved theme
    void* json_data = NULL;
    uint64_t json_size = 0;
    StorageResult result = storage_read_file(CURRENT_THEME_FILE, &json_data, &json_size);
    if (result == STORAGE_OK && json_data) {
        // Parse and apply saved theme (simplified)
        memory_free(json_data, MEMORY_TAG_STORAGE);
    } else {
        // Apply default theme
        theme_manager_apply_theme(&g_builtin_themes[0]);
    }
    
    g_initialized = true;
    LOG_INFO("ThemeManager", "Theme manager initialized with %zu builtin themes", g_builtin_count);
    return true;
}

void theme_manager_shutdown(void) {
    if (!g_initialized) return;

    // Save current theme
    // (simplified - would serialize to JSON)

    g_initialized = false;
    LOG_INFO("ThemeManager", "Theme manager shutdown");
}

bool theme_manager_load_theme(const char* path) {
    if (!g_initialized || !path) return false;
    LOG_INFO("ThemeManager", "Loading theme from: %s (stub)", path);
    return false;
}

bool theme_manager_save_theme(const char* path, const Theme* theme) {
    if (!g_initialized || !path || !theme) return false;
    LOG_INFO("ThemeManager", "Saving theme to: %s (stub)", path);
    return false;
}

void theme_manager_apply_theme(const Theme* theme) {
    if (!g_initialized || !theme) return;
    g_current_theme = *theme;
    LOG_INFO("ThemeManager", "Applied theme: %s", theme->name);
}

const Theme* theme_manager_get_current(void) {
    return g_initialized ? &g_current_theme : NULL;
}

size_t theme_manager_get_builtin_themes(Theme** out_themes, size_t max_themes) {
    if (!g_initialized || !out_themes) return 0;
    size_t count = g_builtin_count < max_themes ? g_builtin_count : max_themes;
    for (size_t i = 0; i < count; i++) {
        out_themes[i] = &g_builtin_themes[i];
    }
    return count;
}