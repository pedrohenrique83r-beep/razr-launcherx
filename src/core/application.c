/**
 * RAZR Launcher - Application Core Implementation
 * Minimal implementation for host testing.
 */

#include "application.h"
#include "core/logger.h"
#include "ui/renderer.h"

void application_update(Application* app, float delta_time, const InputState* input)
{
    if (!app) return;
    (void)delta_time;
    (void)input;
}

void application_render(const Application* app)
{
    if (!app) return;

    renderer_begin_frame();
    renderer_draw_text(100, 300, 2.0f, 0xFFFFFFFF, "RAZR Launcher");
    renderer_draw_text(100, 360, 1.5f, 0xFF88CCFF, "Ready");
    renderer_draw_text(100, 400, 1.2f, 0xFFFFFFFF, "Press X to start");
    renderer_draw_text(100, 440, 1.2f, 0xFFFFFFFF, "Library");
    renderer_draw_text(100, 480, 1.2f, 0xFFFFFFFF, "Settings");
    renderer_draw_text(100, 520, 1.2f, 0xFFFFFFFF, "Exit");
    renderer_end_frame();
}

void application_change_state(Application* app, AppState new_state)
{
    if (!app) return;
    (void)new_state;
}

void application_push_state(Application* app, AppState new_state)
{
    if (!app) return;
    (void)new_state;
}

void application_pop_state(Application* app)
{
    if (!app) return;
}