/**
 * RAZR Launcher - Firmware Compatibility Layer
 * 
 * Detects PS4 firmware version and provides compatibility shims
 * for different firmware versions and console models.
 */

#ifndef RAZR_FIRMWARE_H
#define RAZR_FIRMWARE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// =============================================================================
// FIRMWARE VERSIONS
// =============================================================================

typedef enum {
    FW_UNKNOWN = 0,
    FW_1_00 = 0x01000000,
    FW_1_50 = 0x01500000,
    FW_1_70 = 0x01700000,
    FW_2_00 = 0x02000000,
    FW_2_50 = 0x02500000,
    FW_3_00 = 0x03000000,
    FW_3_50 = 0x03500000,
    FW_4_00 = 0x04000000,
    FW_4_50 = 0x04500000,
    FW_5_00 = 0x05000000,
    FW_5_50 = 0x05500000,
    FW_6_00 = 0x06000000,
    FW_6_50 = 0x06500000,
    FW_7_00 = 0x07000000,
    FW_7_50 = 0x07500000,
    FW_8_00 = 0x08000000,
    FW_8_50 = 0x08500000,
    FW_9_00 = 0x09000000,
    FW_9_50 = 0x09500000,
    FW_10_00 = 0x10000000,
    FW_11_00 = 0x11000000,
} FirmwareVersion;

// =============================================================================
// CONSOLE MODELS
// =============================================================================

typedef enum {
    CONSOLE_UNKNOWN = 0,
    CONSOLE_PS4_FAT = 1,      // CUH-10xx, CUH-11xx, CUH-12xx
    CONSOLE_PS4_SLIM = 2,     // CUH-20xx, CUH-21xx, CUH-22xx
    CONSOLE_PS4_PRO = 3,      // CUH-70xx, CUH-71xx, CUH-72xx
} ConsoleModel;

// =============================================================================
// RESULT CODES
// =============================================================================

typedef enum {
    FIRMWARE_OK = 0,
    FIRMWARE_ERROR = -1,
    FIRMWARE_ERROR_UNSUPPORTED = -2,
    FIRMWARE_ERROR_DETECTION_FAILED = -3,
    FIRMWARE_ERROR_API_UNAVAILABLE = -4,
} FirmwareResult;

// =============================================================================
// FIRMWARE INFO
// =============================================================================

typedef struct {
    uint32_t version;              // Raw version number
    char version_string[32];       // Human-readable version
    FirmwareVersion fw_enum;       // Enum value
    ConsoleModel console_model;    // Detected console model
    char console_model_string[32]; // Human-readable model
    bool has_webkit_exploit;       // WebKit exploit available
    bool has_kernel_exploit;       // Kernel exploit available
    bool has_hen;                  // HEN (Homebrew Enabler) active
    bool is_debug;                 // Debug console
    uint32_t sdk_version;          // SDK version used
} FirmwareInfo;

// =============================================================================
// FEATURE FLAGS
// =============================================================================

typedef struct {
    bool gnm_available;           // GNM graphics API
    bool gnmx_available;          // GNMX helper library
    bool pad_available;           // DualShock 4 input
    bool audio_available;         // Audio output
    bool video_out_available;     // Video output
    bool keyboard_available;      // Keyboard support
    bool mouse_available;         // Mouse support
    bool ime_available;           // Input Method Editor
    bool common_dialog_available; // Common dialogs
    bool system_service_available;// System service
    bool user_service_available;  // User service
    bool save_data_available;     // Save data
    bool notification_available;  // Notifications
    bool share_available;         // Share functionality
    bool web_browser_available;   // Web browser
    bool http_available;          // HTTP client
    bool ssl_available;           // SSL/TLS
    bool net_available;           // Network
    bool netctl_available;        // Network control
    bool udcd_available;          // USB device class driver
    bool usb_available;           // USB
    bool hid_available;           // HID
    bool power_available;         // Power management
    bool rtc_available;           // Real-time clock
    bool cdlg_available;          // Common dialog
    bool app_util_available;      // App utility
    bool launch_titles_available; // Launch titles feature
} FirmwareFeatures;

// =============================================================================
// FUNCTION DECLARATIONS
// =============================================================================

FirmwareResult firmware_init(void);
void firmware_shutdown(void);
FirmwareResult firmware_detect(FirmwareInfo* info);
FirmwareResult firmware_get_features(FirmwareFeatures* features);
FirmwareResult firmware_check_api(const char* api_name);
bool firmware_is_version_supported(uint32_t min_version);
bool firmware_is_feature_available(const char* feature_name);
bool firmware_check_feature(uint32_t feature_flag);
const char* firmware_get_version_string(uint32_t version);
const char* firmware_get_model_string(ConsoleModel model);
ConsoleModel firmware_detect_console_model(void);
uint32_t firmware_get_version(void);

// Compatibility helpers
#define FIRMWARE_AT_LEAST(major, minor) (firmware_get_version() >= ((major) * 0x1000000 + (minor) * 0x10000))
#define FIRMWARE_AT_MOST(major, minor)  (firmware_get_version() <= ((major) * 0x1000000 + (minor) * 0x10000))
#define FIRMWARE_FEATURE_LAUNCH_TITLES (0x00010000)

#ifdef __cplusplus
}
#endif

#endif // RAZR_FIRMWARE_H