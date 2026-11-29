/**
 * RAZR Launcher - Utility Functions Implementation
 */

#include "utils.h"
#include "core/memory.h"
#include "core/logger.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <sys/stat.h>
#include <dirent.h>
#include <time.h>

// String utilities
char* utils_strdup(const char* str) {
    if (!str) return NULL;
    size_t len = strlen(str) + 1;
    char* copy = memory_alloc(len, MEMORY_TAG_UTILS);
    if (copy) memcpy(copy, str, len);
    return copy;
}

char* utils_strndup(const char* str, size_t n) {
    if (!str) return NULL;
    size_t len = strnlen(str, n);
    char* copy = memory_alloc(len + 1, MEMORY_TAG_UTILS);
    if (copy) {
        memcpy(copy, str, len);
        copy[len] = '\0';
    }
    return copy;
}

bool utils_starts_with(const char* str, const char* prefix) {
    if (!str || !prefix) return false;
    return strncmp(str, prefix, strlen(prefix)) == 0;
}

bool utils_ends_with(const char* str, const char* suffix) {
    if (!str || !suffix) return false;
    size_t str_len = strlen(str);
    size_t suffix_len = strlen(suffix);
    if (suffix_len > str_len) return false;
    return strcmp(str + str_len - suffix_len, suffix) == 0;
}

void utils_to_lower(char* str) {
    if (!str) return;
    for (char* c = str; *c; c++) *c = tolower(*c);
}

void utils_to_upper(char* str) {
    if (!str) return;
    for (char* c = str; *c; c++) *c = toupper(*c);
}

char* utils_trim(char* str) {
    if (!str) return NULL;
    
    // Trim leading whitespace
    char* start = str;
    while (*start && isspace(*start)) start++;
    
    // Trim trailing whitespace
    char* end = start + strlen(start) - 1;
    while (end > start && isspace(*end)) end--;
    *(end + 1) = '\0';
    
    // Move to start if needed
    if (start != str) {
        memmove(str, start, end - start + 2);
    }
    
    return str;
}

// Path utilities
char* utils_get_filename(const char* path) {
    if (!path) return NULL;
    const char* filename = strrchr(path, '/');
    return utils_strdup(filename ? filename + 1 : path);
}

char* utils_get_extension(const char* path) {
    if (!path) return NULL;
    const char* dot = strrchr(path, '.');
    const char* slash = strrchr(path, '/');
    if (dot && (!slash || dot > slash)) {
        return utils_strdup(dot + 1);
    }
    return utils_strdup("");
}

char* utils_get_directory(const char* path) {
    if (!path) return NULL;
    const char* slash = strrchr(path, '/');
    if (slash) {
        size_t len = slash - path;
        char* dir = memory_alloc(len + 1, MEMORY_TAG_UTILS);
        if (dir) {
            memcpy(dir, path, len);
            dir[len] = '\0';
        }
        return dir;
    }
    return utils_strdup(".");
}

bool utils_path_exists(const char* path) {
    if (!path) return false;
    struct stat st;
    return stat(path, &st) == 0;
}

bool utils_is_directory(const char* path) {
    if (!path) return false;
    struct stat st;
    if (stat(path, &st) != 0) return false;
    return S_ISDIR(st.st_mode);
}

int64_t utils_get_file_size(const char* path) {
    if (!path) return -1;
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    return st.st_size;
}

// JSON utilities
bool utils_json_get_string(cJSON* obj, const char* key, char* out, size_t max_len) {
    if (!obj || !key || !out) return false;
    cJSON* item = cJSON_GetObjectItem(obj, key);
    if (!item || !cJSON_IsString(item)) return false;
    strncpy(out, item->valuestring, max_len - 1);
    out[max_len - 1] = '\0';
    return true;
}

bool utils_json_get_int(cJSON* obj, const char* key, int* out) {
    if (!obj || !key || !out) return false;
    cJSON* item = cJSON_GetObjectItem(obj, key);
    if (!item || !cJSON_IsNumber(item)) return false;
    *out = item->valueint;
    return true;
}

bool utils_json_get_bool(cJSON* obj, const char* key, bool* out) {
    if (!obj || !key || !out) return false;
    cJSON* item = cJSON_GetObjectItem(obj, key);
    if (!item || !cJSON_IsBool(item)) return false;
    *out = cJSON_IsTrue(item);
    return true;
}

bool utils_json_get_float(cJSON* obj, const char* key, float* out) {
    if (!obj || !key || !out) return false;
    cJSON* item = cJSON_GetObjectItem(obj, key);
    if (!item || !cJSON_IsNumber(item)) return false;
    *out = (float)item->valuedouble;
    return true;
}

// Time utilities
uint64_t utils_get_timestamp(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

char* utils_format_time(uint64_t timestamp, char* buffer, size_t size) {
    if (!buffer || size == 0) return NULL;
    time_t t = timestamp / 1000;
    struct tm* tm = localtime(&t);
    if (!tm) return NULL;
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", tm);
    return buffer;
}

char* utils_format_duration(uint64_t milliseconds, char* buffer, size_t size) {
    if (!buffer || size == 0) return NULL;
    
    uint64_t hours = milliseconds / 3600000;
    uint64_t minutes = (milliseconds % 3600000) / 60000;
    uint64_t seconds = (milliseconds % 60000) / 1000;
    
    if (hours > 0) {
        snprintf(buffer, size, "%luh %lum %lus", hours, minutes, seconds);
    } else if (minutes > 0) {
        snprintf(buffer, size, "%lum %lus", minutes, seconds);
    } else {
        snprintf(buffer, size, "%lus", seconds);
    }
    return buffer;
}

// Color utilities
uint32_t utils_color_from_hex(const char* hex) {
    if (!hex) return 0xFF000000;
    
    char* end;
    uint32_t color = strtoul(hex[0] == '#' ? hex + 1 : hex, &end, 16);
    
    // If only RGB provided, add full alpha
    if (strlen(hex) <= 7) {
        color = (color << 8) | 0xFF;
    }
    
    return color;
}

void utils_color_to_hex(uint32_t color, char* buffer, size_t size) {
    if (!buffer || size < 9) return;
    snprintf(buffer, size, "#%08X", color);
}

uint32_t utils_color_blend(uint32_t color1, uint32_t color2, float factor) {
    factor = utils_clamp(factor, 0.0f, 1.0f);
    
    uint8_t r1 = (color1 >> 24) & 0xFF;
    uint8_t g1 = (color1 >> 16) & 0xFF;
    uint8_t b1 = (color1 >> 8) & 0xFF;
    uint8_t a1 = color1 & 0xFF;
    
    uint8_t r2 = (color2 >> 24) & 0xFF;
    uint8_t g2 = (color2 >> 16) & 0xFF;
    uint8_t b2 = (color2 >> 8) & 0xFF;
    uint8_t a2 = color2 & 0xFF;
    
    uint8_t r = (uint8_t)(r1 + (r2 - r1) * factor);
    uint8_t g = (uint8_t)(g1 + (g2 - g1) * factor);
    uint8_t b = (uint8_t)(b1 + (b2 - b1) * factor);
    uint8_t a = (uint8_t)(a1 + (a2 - a1) * factor);
    
    return (r << 24) | (g << 16) | (b << 8) | a;
}

uint32_t utils_color_darken(uint32_t color, float factor) {
    factor = utils_clamp(factor, 0.0f, 1.0f);
    
    uint8_t r = (color >> 24) & 0xFF;
    uint8_t g = (color >> 16) & 0xFF;
    uint8_t b = (color >> 8) & 0xFF;
    uint8_t a = color & 0xFF;
    
    r = (uint8_t)(r * (1.0f - factor));
    g = (uint8_t)(g * (1.0f - factor));
    b = (uint8_t)(b * (1.0f - factor));
    
    return (r << 24) | (g << 16) | (b << 8) | a;
}

uint32_t utils_color_lighten(uint32_t color, float factor) {
    factor = utils_clamp(factor, 0.0f, 1.0f);
    
    uint8_t r = (color >> 24) & 0xFF;
    uint8_t g = (color >> 16) & 0xFF;
    uint8_t b = (color >> 8) & 0xFF;
    uint8_t a = color & 0xFF;
    
    r = (uint8_t)(r + (255 - r) * factor);
    g = (uint8_t)(g + (255 - g) * factor);
    b = (uint8_t)(b + (255 - b) * factor);
    
    return (r << 24) | (g << 16) | (b << 8) | a;
}

// Math utilities
float utils_clamp(float value, float min, float max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

float utils_lerp(float a, float b, float t) {
    return a + (b - a) * utils_clamp(t, 0.0f, 1.0f);
}

float utils_smoothstep(float a, float b, float t) {
    t = utils_clamp(t, 0.0f, 1.0f);
    return utils_lerp(a, b, t * t * (3.0f - 2.0f * t));
}

// File utilities
bool utils_copy_file(const char* src, const char* dst) {
    if (!src || !dst) return false;
    
    FILE* in = fopen(src, "rb");
    if (!in) return false;
    
    FILE* out = fopen(dst, "wb");
    if (!out) {
        fclose(in);
        return false;
    }
    
    char buffer[8192];
    size_t bytes;
    while ((bytes = fread(buffer, 1, sizeof(buffer), in)) > 0) {
        if (fwrite(buffer, 1, bytes, out) != bytes) {
            fclose(in);
            fclose(out);
            return false;
        }
    }
    
    fclose(in);
    fclose(out);
    return true;
}

bool utils_delete_file(const char* path) {
    if (!path) return false;
    return remove(path) == 0;
}

bool utils_create_directory(const char* path) {
    if (!path) return false;
    return mkdir(path, 0755) == 0;
}

size_t utils_list_files(const char* path, char*** out_files) {
    if (!path || !out_files) return 0;
    
    DIR* dir = opendir(path);
    if (!dir) return 0;
    
    struct dirent* entry;
    size_t count = 0;
    size_t capacity = 16;
    char** files = memory_alloc(capacity * sizeof(char*), MEMORY_TAG_UTILS);
    
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
        
        if (count >= capacity) {
            capacity *= 2;
            files = memory_realloc(files, capacity * sizeof(char*), MEMORY_TAG_UTILS);
        }
        
        files[count++] = utils_strdup(entry->d_name);
    }
    
    closedir(dir);
    *out_files = files;
    return count;
}