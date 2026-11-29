/**
 * RAZR Launcher - Utility Functions
 */

#ifndef RAZR_UTILS_H
#define RAZR_UTILS_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <cjson/cJSON.h>

#ifdef __cplusplus
extern "C" {
#endif

// String utilities
char* utils_strdup(const char* str);
char* utils_strndup(const char* str, size_t n);
bool utils_starts_with(const char* str, const char* prefix);
bool utils_ends_with(const char* str, const char* suffix);
void utils_to_lower(char* str);
void utils_to_upper(char* str);
char* utils_trim(char* str);

// Path utilities
char* utils_get_filename(const char* path);
char* utils_get_extension(const char* path);
char* utils_get_directory(const char* path);
bool utils_path_exists(const char* path);
bool utils_is_directory(const char* path);
int64_t utils_get_file_size(const char* path);

// JSON utilities (using cJSON)
bool utils_json_get_string(cJSON* obj, const char* key, char* out, size_t max_len);
bool utils_json_get_int(cJSON* obj, const char* key, int* out);
bool utils_json_get_bool(cJSON* obj, const char* key, bool* out);
bool utils_json_get_float(cJSON* obj, const char* key, float* out);

// Time utilities
uint64_t utils_get_timestamp(void);
char* utils_format_time(uint64_t timestamp, char* buffer, size_t size);
char* utils_format_duration(uint64_t milliseconds, char* buffer, size_t size);

// Color utilities
uint32_t utils_color_from_hex(const char* hex);
void utils_color_to_hex(uint32_t color, char* buffer, size_t size);
uint32_t utils_color_blend(uint32_t color1, uint32_t color2, float factor);
uint32_t utils_color_darken(uint32_t color, float factor);
uint32_t utils_color_lighten(uint32_t color, float factor);

// Math utilities
float utils_clamp(float value, float min, float max);
float utils_lerp(float a, float b, float t);
float utils_smoothstep(float a, float b, float t);

// File utilities
bool utils_copy_file(const char* src, const char* dst);
bool utils_delete_file(const char* path);
bool utils_create_directory(const char* path);
size_t utils_list_files(const char* path, char*** out_files);

#ifdef __cplusplus
}
#endif

#endif // RAZR_UTILS_H