/**
 * RAZR Launcher - Renderer Interface
 * 
 * Abstract 2D renderer for UI rendering. Supports PS4 GNM and native backends.
 */

#ifndef RAZR_RENDERER_H
#define RAZR_RENDERER_H

#include <stdint.h>
#include <stdbool.h>
#include "window.h"

#ifdef __cplusplus
extern "C" {
#endif

// =============================================================================
// RESULT CODES
// =============================================================================

typedef enum {
    RENDERER_OK = 0,
    RENDERER_ERROR = -1,
    RENDERER_ERROR_INIT = -2,
    RENDERER_ERROR_SHADER = -3,
    RENDERER_ERROR_TEXTURE = -4,
    RENDERER_ERROR_FONT = -5,
    RENDERER_ERROR_NOT_INITIALIZED = -6,
} RendererResult;

// =============================================================================
// COLOR
// =============================================================================

typedef uint32_t Color; // ARGB format: 0xAARRGGBB

#define COLOR_RGBA(r, g, b, a) (((a) << 24) | ((r) << 16) | ((g) << 8) | (b))
#define COLOR_RGB(r, g, b) COLOR_RGBA(r, g, b, 255)
#define COLOR_HEX(hex) (0xFF000000 | (hex))

// Color extraction
#define COLOR_A(c) (((c) >> 24) & 0xFF)
#define COLOR_R(c) (((c) >> 16) & 0xFF)
#define COLOR_G(c) (((c) >> 8) & 0xFF)
#define COLOR_B(c) ((c) & 0xFF)

// Common colors
#define COLOR_BLACK       0xFF000000
#define COLOR_WHITE       0xFFFFFFFF
#define COLOR_RED         0xFFFF0000
#define COLOR_GREEN       0xFF00FF00
#define COLOR_BLUE        0xFF0000FF
#define COLOR_YELLOW      0xFFFFFF00
#define COLOR_CYAN        0xFF00FFFF
#define COLOR_MAGENTA     0xFFFF00FF
#define COLOR_TRANSPARENT 0x00000000

// RAZR theme colors
#define RAZR_BLACK        0xFF0A0A0A
#define RAZR_DARK_GRAY    0xFF1A1A1A
#define RAZR_GRAY         0xFF2A2A2A
#define RAZR_LIGHT_GRAY   0xFF3A3A3A
#define RAZR_BLUE         0xFF0078D4
#define RAZR_BLUE_LIGHT   0xFF0099FF
#define RAZR_RED          0xFFD40000
#define RAZR_RED_LIGHT    0xFFFF3333
#define RAZR_WHITE        0xFFFFFFFF
#define RAZR_SILVER       0xFFC0C0C0

// =============================================================================
// RECTANGLE AND VECTOR
// =============================================================================

typedef struct {
    float x, y;
} Vec2;

typedef struct {
    float x, y, z;
} Vec3;

typedef struct {
    float x, y, width, height;
} Rect;

typedef struct {
    float left, top, right, bottom;
} Margin;

// =============================================================================
// TEXTURE
// =============================================================================

typedef struct Texture Texture;

typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t format;
    bool has_mipmaps;
} TextureInfo;

// =============================================================================
// FONT
// =============================================================================

typedef struct Font Font;

typedef struct {
    const char* path;
    float size;
    bool bold;
    bool italic;
} FontDesc;

// =============================================================================
// RENDERER STATE
// =============================================================================

typedef struct {
    Window* window;
    uint32_t width;
    uint32_t height;
    bool initialized;
} RendererConfig;

// =============================================================================
// FUNCTION DECLARATIONS
// =============================================================================

// Initialization
RendererResult renderer_init(void);
RendererResult renderer_init_ex(const RendererConfig* config);
void renderer_shutdown(void);

// Frame control
void renderer_begin_frame(void);
void renderer_end_frame(void);
void renderer_clear(Color color);
void renderer_set_viewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height);

// 2D Primitives
void renderer_draw_rect(float x, float y, float width, float height, Color color);
void renderer_draw_rect_rounded(float x, float y, float width, float height, float radius, Color color);
void renderer_draw_rect_bordered(float x, float y, float width, float height, float border_width, Color color, Color border_color);
void renderer_draw_line(float x1, float y1, float x2, float y2, float thickness, Color color);
void renderer_draw_circle(float x, float y, float radius, Color color);
void renderer_draw_triangle(float x1, float y1, float x2, float y2, float x3, float y3, Color color);

// Textures
Texture* renderer_create_texture(const void* data, uint32_t width, uint32_t height, uint32_t format);
Texture* renderer_load_texture(const char* path);
void renderer_destroy_texture(Texture* texture);
void renderer_draw_texture(Texture* texture, float x, float y, float width, float height);
void renderer_draw_texture_ex(Texture* texture, float x, float y, float width, float height, 
                              float src_x, float src_y, float src_w, float src_h,
                              float rotation, Color tint);
void renderer_get_texture_info(Texture* texture, TextureInfo* info);

// Text rendering
Font* renderer_load_font(const FontDesc* desc);
void renderer_destroy_font(Font* font);
void renderer_draw_text(float x, float y, float scale, Color color, const char* fmt, ...);
void renderer_draw_text_font(Font* font, float x, float y, float scale, Color color, const char* text);
void renderer_measure_text(const char* text, float scale, float* width, float* height);
void renderer_measure_text_font(Font* font, const char* text, float scale, float* width, float* height);

// Scissor/Clipping
void renderer_set_scissor(float x, float y, float width, float height);
void renderer_clear_scissor(void);

// Blend modes
typedef enum {
    BLEND_ALPHA = 0,
    BLEND_ADDITIVE,
    BLEND_MULTIPLY,
    BLEND_NONE
} BlendMode;

void renderer_set_blend_mode(BlendMode mode);
BlendMode renderer_get_blend_mode(void);

// Transform
void renderer_push_transform(void);
void renderer_pop_transform(void);
void renderer_translate(float x, float y);
void renderer_scale(float x, float y);
void renderer_rotate(float radians);

// Utility
uint32_t renderer_get_width(void);
uint32_t renderer_get_height(void);
float renderer_get_aspect_ratio(void);

#ifdef __cplusplus
}
#endif

#endif // RAZR_RENDERER_H