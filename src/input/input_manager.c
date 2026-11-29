/**
 * RAZR Launcher - Input Manager Implementation
 * 
 * DualShock 4 support via libScePad on PS4, SDL2 on native platforms.
 */

#include "input_manager.h"
#include "core/logger.h"
#include "core/memory.h"
#include "core/razr_time.h"
#include "ui/renderer.h"
#include <string.h>
#include <math.h>

#if defined(__PS4__) || defined(__ORBIS__)
#include <pad.h>
#else
// Native stub
#endif

// =============================================================================
// INTERNAL STATE
// =============================================================================

#define MAX_CONTROLLERS 4

typedef struct {
    InputState states[MAX_CONTROLLERS];
    InputState prev_states[MAX_CONTROLLERS];
    InputConfig config;
    bool initialized;
    uint32_t connected_count;
    InputCallback button_callback;
    void* callback_user_data;
} InputManager;

static InputManager g_input = {0};

// =============================================================================
// HELPER FUNCTIONS
// =============================================================================

static void apply_deadzone(float* value, float deadzone)
{
    if (fabsf(*value) < deadzone) {
        *value = 0.0f;
    } else if (*value > 0.0f) {
        *value = (*value - deadzone) / (1.0f - deadzone);
    } else {
        *value = (*value + deadzone) / (1.0f - deadzone);
    }
}

static void update_button_state(InputState* state, InputState* prev_state)
{
    state->buttons_pressed = state->buttons & ~prev_state->buttons;
    state->buttons_released = ~state->buttons & prev_state->buttons;
    
    // Copy axes for delta calculation
    memcpy(state->axes_prev, prev_state->axes, sizeof(state->axes));
}

static NavigationAction buttons_to_navigation(uint32_t buttons_pressed, uint32_t buttons_held, const float* axes)
{
    // Check pressed buttons first (discrete actions)
    if (buttons_pressed & INPUT_BUTTON_DPAD_UP) return NAV_UP;
    if (buttons_pressed & INPUT_BUTTON_DPAD_DOWN) return NAV_DOWN;
    if (buttons_pressed & INPUT_BUTTON_DPAD_LEFT) return NAV_LEFT;
    if (buttons_pressed & INPUT_BUTTON_DPAD_RIGHT) return NAV_RIGHT;
    if (buttons_pressed & INPUT_BUTTON_CROSS) return NAV_CONFIRM;
    if (buttons_pressed & INPUT_BUTTON_CIRCLE) return NAV_CANCEL;
    if (buttons_pressed & INPUT_BUTTON_TRIANGLE) return NAV_MENU;
    if (buttons_pressed & INPUT_BUTTON_L1) return NAV_PREV_TAB;
    if (buttons_pressed & INPUT_BUTTON_R1) return NAV_NEXT_TAB;
    if (buttons_pressed & INPUT_BUTTON_L2) return NAV_SPECIAL_1;
    if (buttons_pressed & INPUT_BUTTON_R2) return NAV_SPECIAL_2;
    
    // Check held analog sticks for repeat navigation
    static float repeat_timer = 0.0f;
    static NavigationAction last_repeat = NAV_NONE;
    
    float ly = axes[INPUT_AXIS_LY];
    float lx = axes[INPUT_AXIS_LX];
    
    if (fabsf(ly) > 0.5f || fabsf(lx) > 0.5f) {
        repeat_timer += 0.016f; // Approximate frame time
        if (repeat_timer > 0.3f) { // Initial delay
            if (ly < -0.5f) return NAV_UP;
            if (ly > 0.5f) return NAV_DOWN;
            if (lx < -0.5f) return NAV_LEFT;
            if (lx > 0.5f) return NAV_RIGHT;
        }
    } else {
        repeat_timer = 0.0f;
        last_repeat = NAV_NONE;
    }
    
    return NAV_NONE;
}

// =============================================================================
// PS4 IMPLEMENTATION
// =============================================================================

#if defined(__PS4__) || defined(__ORBIS__)

static void update_controller_ps4(uint32_t index)
{
    ScePadData pad_data = {0};
    int ret = scePadReadState(index, &pad_data);
    
    InputState* state = &g_input.states[index];
    InputState* prev_state = &g_input.prev_states[index];
    
    if (ret == SCE_PAD_ERROR_NONE) {
        state->connected = true;
        state->device_id = index;
        snprintf(state->device_name, sizeof(state->device_name), "DualShock 4 #%d", index + 1);
        
        // Buttons
        state->buttons = 0;
        if (pad_data.buttons & SCE_PAD_BUTTON_CROSS) state->buttons |= INPUT_BUTTON_CROSS;
        if (pad_data.buttons & SCE_PAD_BUTTON_CIRCLE) state->buttons |= INPUT_BUTTON_CIRCLE;
        if (pad_data.buttons & SCE_PAD_BUTTON_TRIANGLE) state->buttons |= INPUT_BUTTON_TRIANGLE;
        if (pad_data.buttons & SCE_PAD_BUTTON_SQUARE) state->buttons |= INPUT_BUTTON_SQUARE;
        if (pad_data.buttons & SCE_PAD_BUTTON_UP) state->buttons |= INPUT_BUTTON_DPAD_UP;
        if (pad_data.buttons & SCE_PAD_BUTTON_DOWN) state->buttons |= INPUT_BUTTON_DPAD_DOWN;
        if (pad_data.buttons & SCE_PAD_BUTTON_LEFT) state->buttons |= INPUT_BUTTON_DPAD_LEFT;
        if (pad_data.buttons & SCE_PAD_BUTTON_RIGHT) state->buttons |= INPUT_BUTTON_DPAD_RIGHT;
        if (pad_data.buttons & SCE_PAD_BUTTON_L1) state->buttons |= INPUT_BUTTON_L1;
        if (pad_data.buttons & SCE_PAD_BUTTON_R1) state->buttons |= INPUT_BUTTON_R1;
        if (pad_data.buttons & SCE_PAD_BUTTON_L2) state->buttons |= INPUT_BUTTON_L2;
        if (pad_data.buttons & SCE_PAD_BUTTON_R2) state->buttons |= INPUT_BUTTON_R2;
        if (pad_data.buttons & SCE_PAD_BUTTON_L3) state->buttons |= INPUT_BUTTON_L3;
        if (pad_data.buttons & SCE_PAD_BUTTON_R3) state->buttons |= INPUT_BUTTON_R3;
        if (pad_data.buttons & SCE_PAD_BUTTON_OPTIONS) state->buttons |= INPUT_BUTTON_OPTIONS;
        if (pad_data.buttons & SCE_PAD_BUTTON_SHARE) state->buttons |= INPUT_BUTTON_SHARE;
        if (pad_data.buttons & SCE_PAD_BUTTON_PS) state->buttons |= INPUT_BUTTON_PS;
        if (pad_data.buttons & SCE_PAD_BUTTON_TOUCHPAD) state->buttons |= INPUT_BUTTON_TOUCHPAD;
        
        // Analog sticks (convert from 0-255 to -1.0 to 1.0)
        state->axes[INPUT_AXIS_LX] = (pad_data.lx - 128) / 128.0f;
        state->axes[INPUT_AXIS_LY] = (pad_data.ly - 128) / 128.0f;
        state->axes[INPUT_AXIS_RX] = (pad_data.rx - 128) / 128.0f;
        state->axes[INPUT_AXIS_RY] = (pad_data.ry - 128) / 128.0f;
        
        // Triggers (0-255 to 0.0-1.0)
        state->axes[INPUT_AXIS_L2] = pad_data.l2 / 255.0f;
        state->axes[INPUT_AXIS_R2] = pad_data.r2 / 255.0f;
        
        // Apply deadzones
        apply_deadzone(&state->axes[INPUT_AXIS_LX], g_input.config.deadzone_left);
        apply_deadzone(&state->axes[INPUT_AXIS_LY], g_input.config.deadzone_left);
        apply_deadzone(&state->axes[INPUT_AXIS_RX], g_input.config.deadzone_right);
        apply_deadzone(&state->axes[INPUT_AXIS_RY], g_input.config.deadzone_right);
        apply_deadzone(&state->axes[INPUT_AXIS_L2], g_input.config.deadzone_triggers);
        apply_deadzone(&state->axes[INPUT_AXIS_R2], g_input.config.deadzone_triggers);
        
        // Touchpad
        state->touch_active = (pad_data.touch[0].id >= 0);
        if (state->touch_active) {
            state->touch_x = pad_data.touch[0].x / 1920.0f;
            state->touch_y = pad_data.touch[0].y / 1080.0f;
        }
        
        // Motion
        state->gyro_x = pad_data.gyro.x;
        state->gyro_y = pad_data.gyro.y;
        state->gyro_z = pad_data.gyro.z;
        state->accel_x = pad_data.accel.x;
        state->accel_y = pad_data.accel.y;
        state->accel_z = pad_data.accel.z;
        
        // Battery
        state->battery_level = pad_data.battery_level;
        state->charging = pad_data.is_charging;
        
    } else {
        state->connected = false;
        memset(&state->buttons, 0, sizeof(uint32_t));
        memset(state->axes, 0, sizeof(state->axes));
    }
    
    update_button_state(state, prev_state);
    *prev_state = *state;
}

#else

// =============================================================================
// NATIVE STUB (for development)
// =============================================================================

static void update_controller_native(uint32_t index)
{
    InputState* state = &g_input.states[index];
    InputState* prev_state = &g_input.prev_states[index];
    
    // Stub: simulate a connected controller for testing
    if (index == 0) {
        state->connected = true;
        state->device_id = 0;
        strcpy(state->device_name, "Virtual Controller");
        state->battery_level = 100;
        state->charging = false;
    } else {
        state->connected = false;
    }
    
    update_button_state(state, prev_state);
    *prev_state = *state;
}

#endif

// =============================================================================
// PUBLIC FUNCTIONS
// =============================================================================

InputResult input_init(void)
{
    InputConfig config = {0};
    config.deadzone_left = 0.15f;
    config.deadzone_right = 0.15f;
    config.deadzone_triggers = 0.1f;
    config.repeat_delay = 0.3f;
    config.repeat_rate = 0.1f;
    config.enable_gyro = true;
    config.enable_touchpad = true;
    config.max_controllers = MAX_CONTROLLERS;
    return input_init_ex(&config);
}

InputResult input_init_ex(const InputConfig* config)
{
    if (g_input.initialized) {
        return INPUT_OK;
    }
    
    memset(&g_input, 0, sizeof(InputManager));
    
    if (config) {
        g_input.config = *config;
    } else {
        g_input.config.deadzone_left = 0.15f;
        g_input.config.deadzone_right = 0.15f;
        g_input.config.deadzone_triggers = 0.1f;
        g_input.config.repeat_delay = 0.3f;
        g_input.config.repeat_rate = 0.1f;
        g_input.config.enable_gyro = true;
        g_input.config.enable_touchpad = true;
        g_input.config.max_controllers = MAX_CONTROLLERS;
    }
    
#if defined(__PS4__) || defined(__ORBIS__)
    int ret = scePadInit();
    if (ret < 0) {
        LOG_ERROR("Input", "Failed to initialize pad: 0x%08X", ret);
        return INPUT_ERROR_INIT;
    }
#endif
    
    g_input.initialized = true;
    LOG_INFO("Input", "Input manager initialized");
    return INPUT_OK;
}

void input_shutdown(void)
{
    if (!g_input.initialized) return;
    
#if defined(__PS4__) || defined(__ORBIS__)
    scePadTerm();
#endif
    
    g_input.initialized = false;
    LOG_INFO("Input", "Input manager shut down");
}

void input_poll(void)
{
    if (!g_input.initialized) return;
    
    g_input.connected_count = 0;
    
    for (uint32_t i = 0; i < g_input.config.max_controllers; i++) {
#if defined(__PS4__) || defined(__ORBIS__)
        update_controller_ps4(i);
#else
        update_controller_native(i);
#endif
        
        if (g_input.states[i].connected) {
            g_input.connected_count++;
        }
    }
}

const InputState* input_get_state(uint32_t controller_index)
{
    if (!g_input.initialized || controller_index >= MAX_CONTROLLERS) {
        return NULL;
    }
    return &g_input.states[controller_index];
}

const InputState* input_get_state_default(void)
{
    return input_get_state(0);
}

bool input_is_pressed(uint32_t controller_index, uint32_t button)
{
    const InputState* state = input_get_state(controller_index);
    return state && (state->buttons & button);
}

bool input_is_released(uint32_t controller_index, uint32_t button)
{
    const InputState* state = input_get_state(controller_index);
    return state && !(state->buttons & button);
}

bool input_is_held(uint32_t controller_index, uint32_t button)
{
    return input_is_pressed(controller_index, button);
}

bool input_was_pressed(uint32_t controller_index, uint32_t button)
{
    const InputState* state = input_get_state(controller_index);
    return state && (state->buttons_pressed & button);
}

bool input_was_released(uint32_t controller_index, uint32_t button)
{
    const InputState* state = input_get_state(controller_index);
    return state && (state->buttons_released & button);
}

float input_get_axis(uint32_t controller_index, uint32_t axis)
{
    const InputState* state = input_get_state(controller_index);
    if (!state || axis >= 6) return 0.0f;
    return state->axes[axis];
}

float input_get_axis_raw(uint32_t controller_index, uint32_t axis)
{
    const InputState* state = input_get_state(controller_index);
    if (!state || axis >= 6) return 0.0f;
    // Return raw without deadzone (would need to store raw separately)
    return state->axes[axis];
}

Vec2 input_get_left_stick(uint32_t controller_index)
{
    Vec2 v = {0, 0};
    const InputState* state = input_get_state(controller_index);
    if (state) {
        v.x = state->axes[INPUT_AXIS_LX];
        v.y = state->axes[INPUT_AXIS_LY];
    }
    return v;
}

Vec2 input_get_right_stick(uint32_t controller_index)
{
    Vec2 v = {0, 0};
    const InputState* state = input_get_state(controller_index);
    if (state) {
        v.x = state->axes[INPUT_AXIS_RX];
        v.y = state->axes[INPUT_AXIS_RY];
    }
    return v;
}

NavigationAction input_get_navigation_action(uint32_t controller_index)
{
    const InputState* state = input_get_state(controller_index);
    const InputState* prev_state = (controller_index < MAX_CONTROLLERS) ? &g_input.prev_states[controller_index] : NULL;
    
    if (!state) return NAV_NONE;
    
    uint32_t pressed = state->buttons_pressed;
    uint32_t held = state->buttons;
    const float* axes = state->axes;
    
    return buttons_to_navigation(pressed, held, axes);
}

bool input_consume_navigation_action(uint32_t controller_index, NavigationAction action)
{
    // In a real implementation, this would mark the action as consumed
    // so it doesn't trigger again
    (void)controller_index;
    (void)action;
    return true;
}

void input_set_vibration(uint32_t controller_index, float low_freq, float high_freq, uint32_t duration_ms)
{
    if (!g_input.initialized || controller_index >= MAX_CONTROLLERS) return;
    
#if defined(__PS4__) || defined(__ORBIS__)
    ScePadActuator actuator = {0};
    actuator.large_motor = (uint8_t)(low_freq * 255);
    actuator.small_motor = (uint8_t)(high_freq * 255);
    scePadSetActuator(controller_index, &actuator);
    
    // Would need a timer to stop after duration_ms
    (void)duration_ms;
#else
    (void)low_freq; (void)high_freq; (void)duration_ms;
#endif
}

void input_stop_vibration(uint32_t controller_index)
{
    input_set_vibration(controller_index, 0.0f, 0.0f, 0);
}

void input_set_led_color(uint32_t controller_index, uint8_t r, uint8_t g, uint8_t b)
{
    if (!g_input.initialized || controller_index >= MAX_CONTROLLERS) return;
    
#if defined(__PS4__) || defined(__ORBIS__)
    ScePadLedColor color = {r, g, b};
    scePadSetLedColor(controller_index, &color);
#else
    (void)r; (void)g; (void)b;
#endif
}

uint32_t input_get_connected_count(void)
{
    return g_input.connected_count;
}

bool input_is_connected(uint32_t controller_index)
{
    const InputState* state = input_get_state(controller_index);
    return state && state->connected;
}

const char* input_get_device_name(uint32_t controller_index)
{
    const InputState* state = input_get_state(controller_index);
    return state ? state->device_name : "Unknown";
}

void input_set_button_callback(InputCallback callback, void* user_data)
{
    g_input.button_callback = callback;
    g_input.callback_user_data = user_data;
}