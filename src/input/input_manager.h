/**
 * RAZR Launcher - Input Manager
 * 
 * Handles DualShock 4, keyboard, mouse, and other input devices.
 * Provides unified input abstraction for navigation and gameplay.
 */

#ifndef RAZR_INPUT_H
#define RAZR_INPUT_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "ui/renderer.h"

#ifdef __cplusplus
extern "C" {
#endif

// =============================================================================
// RESULT CODES
// =============================================================================

typedef enum {
    INPUT_OK = 0,
    INPUT_ERROR = -1,
    INPUT_ERROR_INIT = -2,
    INPUT_ERROR_DEVICE_NOT_FOUND = -3,
    INPUT_ERROR_NOT_INITIALIZED = -4,
} InputResult;

// =============================================================================
// BUTTON DEFINITIONS (DualShock 4)
// =============================================================================

// Face buttons
#define INPUT_BUTTON_CROSS      (1u << 0)   // X - Confirm
#define INPUT_BUTTON_CIRCLE     (1u << 1)   // O - Cancel/Back
#define INPUT_BUTTON_TRIANGLE   (1u << 2)   // Triangle - Menu/Options
#define INPUT_BUTTON_SQUARE     (1u << 3)   // Square - Context action

// D-Pad
#define INPUT_BUTTON_DPAD_UP    (1u << 4)
#define INPUT_BUTTON_DPAD_DOWN  (1u << 5)
#define INPUT_BUTTON_DPAD_LEFT  (1u << 6)
#define INPUT_BUTTON_DPAD_RIGHT (1u << 7)

// Shoulders
#define INPUT_BUTTON_L1         (1u << 8)
#define INPUT_BUTTON_R1         (1u << 9)
#define INPUT_BUTTON_L2         (1u << 10)
#define INPUT_BUTTON_R2         (1u << 11)

// Sticks (click)
#define INPUT_BUTTON_L3         (1u << 12)
#define INPUT_BUTTON_R3         (1u << 13)

// System
#define INPUT_BUTTON_OPTIONS    (1u << 14)  // Options button
#define INPUT_BUTTON_SHARE      (1u << 15)  // Share button
#define INPUT_BUTTON_PS         (1u << 16)  // PS button
#define INPUT_BUTTON_TOUCHPAD   (1u << 17)  // Touchpad click

// =============================================================================
// AXIS DEFINITIONS
// =============================================================================

#define INPUT_AXIS_LX           0  // Left stick X (-1.0 to 1.0)
#define INPUT_AXIS_LY           1  // Left stick Y (-1.0 to 1.0)
#define INPUT_AXIS_RX           2  // Right stick X (-1.0 to 1.0)
#define INPUT_AXIS_RY           3  // Right stick Y (-1.0 to 1.0)
#define INPUT_AXIS_L2           4  // L2 trigger (0.0 to 1.0)
#define INPUT_AXIS_R2           5  // R2 trigger (0.0 to 1.0)

// =============================================================================
// INPUT STATE
// =============================================================================

typedef struct {
    uint32_t buttons;           // Current button state (bitmask)
    uint32_t buttons_pressed;   // Buttons pressed this frame
    uint32_t buttons_released;  // Buttons released this frame
    float axes[6];              // Analog axis values
    float axes_prev[6];         // Previous frame axis values
    
    // Touchpad
    bool touch_active;
    float touch_x, touch_y;     // Normalized 0.0-1.0
    float touch_prev_x, touch_prev_y;
    
    // Motion (gyro/accel)
    float gyro_x, gyro_y, gyro_z;
    float accel_x, accel_y, accel_z;
    
    // Battery
    uint8_t battery_level;      // 0-100
    bool charging;
    bool connected;
    
    // Device info
    uint32_t device_id;
    char device_name[64];
} InputState;

// =============================================================================
// CONFIGURATION
// =============================================================================

typedef struct {
    float deadzone_left;        // Left stick deadzone (0.0-1.0)
    float deadzone_right;       // Right stick deadzone (0.0-1.0)
    float deadzone_triggers;    // Trigger deadzone (0.0-1.0)
    float repeat_delay;         // Initial repeat delay (seconds)
    float repeat_rate;          // Repeat rate (seconds)
    bool enable_gyro;           // Enable gyro input
    bool enable_touchpad;       // Enable touchpad as mouse
    uint32_t max_controllers;   // Maximum controllers to support
} InputConfig;

// =============================================================================
// FUNCTION DECLARATIONS
// =============================================================================

InputResult input_init(void);
InputResult input_init_ex(const InputConfig* config);
void input_shutdown(void);

void input_poll(void);
const InputState* input_get_state(uint32_t controller_index);
const InputState* input_get_state_default(void);

// Button queries
bool input_is_pressed(uint32_t controller_index, uint32_t button);
bool input_is_released(uint32_t controller_index, uint32_t button);
bool input_is_held(uint32_t controller_index, uint32_t button);
bool input_was_pressed(uint32_t controller_index, uint32_t button); // This frame
bool input_was_released(uint32_t controller_index, uint32_t button); // This frame

// Axis queries
float input_get_axis(uint32_t controller_index, uint32_t axis);
float input_get_axis_raw(uint32_t controller_index, uint32_t axis);
Vec2 input_get_left_stick(uint32_t controller_index);
Vec2 input_get_right_stick(uint32_t controller_index);

// Navigation helpers (for UI)
typedef enum {
    NAV_NONE = 0,
    NAV_UP,
    NAV_DOWN,
    NAV_LEFT,
    NAV_RIGHT,
    NAV_CONFIRM,
    NAV_CANCEL,
    NAV_MENU,
    NAV_PREV_TAB,
    NAV_NEXT_TAB,
    NAV_SPECIAL_1,
    NAV_SPECIAL_2,
} NavigationAction;

NavigationAction input_get_navigation_action(uint32_t controller_index);
bool input_consume_navigation_action(uint32_t controller_index, NavigationAction action);

// Vibration
void input_set_vibration(uint32_t controller_index, float low_freq, float high_freq, uint32_t duration_ms);
void input_stop_vibration(uint32_t controller_index);

// LED
void input_set_led_color(uint32_t controller_index, uint8_t r, uint8_t g, uint8_t b);

// Device management
uint32_t input_get_connected_count(void);
bool input_is_connected(uint32_t controller_index);
const char* input_get_device_name(uint32_t controller_index);

// Callbacks
typedef void (*InputCallback)(uint32_t controller_index, uint32_t button, bool pressed, void* user_data);
void input_set_button_callback(InputCallback callback, void* user_data);

#ifdef __cplusplus
}
#endif

#endif // RAZR_INPUT_H