/**
 * RAZR Launcher - Firmware Compatibility Layer Implementation
 */

#include "firmware.h"
#include "core/logger.h"
#include "core/memory.h"
#include <string.h>
#include <stdio.h>

#if defined(__PS4__) || defined(__ORBIS__)
#include <kernel.h>
#include <systemservice.h>
#include <userservice.h>
#endif

// =============================================================================
// GLOBAL STATE
// =============================================================================

static FirmwareInfo g_firmware_info = {0};
static FirmwareFeatures g_firmware_features = {0};
static bool g_firmware_initialized = false;

// =============================================================================
// VERSION STRING TABLE
// =============================================================================

static const struct {
    uint32_t version;
    const char* string;
} VERSION_STRINGS[] = {
    {0x01000000, "1.00"},
    {0x01500000, "1.50"},
    {0x01700000, "1.70"},
    {0x02000000, "2.00"},
    {0x02500000, "2.50"},
    {0x03000000, "3.00"},
    {0x03500000, "3.50"},
    {0x04000000, "4.00"},
    {0x04500000, "4.50"},
    {0x05000000, "5.00"},
    {0x05500000, "5.50"},
    {0x06000000, "6.00"},
    {0x06500000, "6.50"},
    {0x07000000, "7.00"},
    {0x07500000, "7.50"},
    {0x08000000, "8.00"},
    {0x08500000, "8.50"},
    {0x09000000, "9.00"},
    {0x09500000, "9.50"},
    {0x10000000, "10.00"},
    {0x11000000, "11.00"},
    {0, NULL}
};

// =============================================================================
// HELPER FUNCTIONS
// =============================================================================

static const char* version_to_string(uint32_t version)
{
    for (size_t i = 0; VERSION_STRINGS[i].string; i++) {
        if (VERSION_STRINGS[i].version == version) {
            return VERSION_STRINGS[i].string;
        }
    }
    static char buffer[32];
    snprintf(buffer, sizeof(buffer), "%d.%02d",
             (version >> 24) & 0xFF, (version >> 16) & 0xFF);
    return buffer;
}

static FirmwareVersion version_to_enum(uint32_t version)
{
    for (size_t i = 0; VERSION_STRINGS[i].string; i++) {
        if (VERSION_STRINGS[i].version == version) {
            return (FirmwareVersion)VERSION_STRINGS[i].version;
        }
    }
    return FW_UNKNOWN;
}

static const char* model_to_string(ConsoleModel model)
{
    switch (model) {
        case CONSOLE_PS4_FAT: return "PS4 Fat";
        case CONSOLE_PS4_SLIM: return "PS4 Slim";
        case CONSOLE_PS4_PRO: return "PS4 Pro";
        default: return "Unknown";
    }
}

// =============================================================================
// PS4-SPECIFIC DETECTION
// =============================================================================

#if defined(__PS4__) || defined(__ORBIS__)

static uint32_t get_firmware_version_ps4(void)
{
    // On PS4, we can get the firmware version from system service
    uint32_t version = 0;
    int result = sceSystemServiceGetFirmwareVersion(&version);
    if (result == 0) {
        return version;
    }
    return 0;
}

static ConsoleModel detect_console_model_ps4(void)
{
    // Detect console model from hardware info
    // This is a simplified version - real detection uses syscon or other methods
    return CONSOLE_UNKNOWN;
}

static void detect_features_ps4(FirmwareFeatures* features)
{
    // On PS4 with HEN, most APIs are available
    // We check what's actually accessible
    memset(features, 1, sizeof(FirmwareFeatures));
    
    // Some features might not be available on older firmware
    uint32_t version = get_firmware_version_ps4();
    if (version < 0x04000000) { // Before 4.00
        features->share_available = false;
        features->notification_available = false;
    }
    if (version < 0x05000000) { // Before 5.00
        features->web_browser_available = false;
    }
}

#else

// Non-PS4 environment (development/testing)
static uint32_t get_firmware_version_ps4(void)
{
    // Return a test version for development
    return 0x09000000; // 9.00
}

static ConsoleModel detect_console_model_ps4(void)
{
    return CONSOLE_PS4_PRO; // Assume Pro for testing
}

static void detect_features_ps4(FirmwareFeatures* features)
{
    // All features available in development
    memset(features, 1, sizeof(FirmwareFeatures));
}

#endif

// =============================================================================
// PUBLIC FUNCTIONS
// =============================================================================

FirmwareResult firmware_init(void)
{
    if (g_firmware_initialized) {
        return FIRMWARE_OK;
    }

    LOG_INFO("Firmware", "Initializing firmware compatibility layer...");

    FirmwareResult result = firmware_detect(&g_firmware_info);
    if (result != FIRMWARE_OK) {
        LOG_WARN("Firmware", "Firmware detection had issues: %d", result);
    }

    firmware_get_features(&g_firmware_features);

    g_firmware_initialized = true;
    LOG_INFO("Firmware", "Firmware compatibility layer initialized");
    return FIRMWARE_OK;
}

void firmware_shutdown(void)
{
    if (!g_firmware_initialized) return;
    g_firmware_initialized = false;
    LOG_INFO("Firmware", "Firmware compatibility layer shut down");
}

FirmwareResult firmware_detect(FirmwareInfo* info)
{
    if (!info) return FIRMWARE_ERROR;

    memset(info, 0, sizeof(FirmwareInfo));

    uint32_t version = get_firmware_version_ps4();
    if (version == 0) {
        return FIRMWARE_ERROR_DETECTION_FAILED;
    }

    info->version = version;
    strncpy(info->version_string, version_to_string(version), sizeof(info->version_string) - 1);
    info->fw_enum = version_to_enum(version);
    info->console_model = detect_console_model_ps4();
    strncpy(info->console_model_string, model_to_string(info->console_model), sizeof(info->console_model_string) - 1);

    // Exploit detection would go here
    info->has_webkit_exploit = false;
    info->has_kernel_exploit = false;
    info->has_hen = true; // Assume HEN is active for homebrew
    info->is_debug = false;
    info->sdk_version = 0;

    LOG_INFO("Firmware", "Detected: %s on %s", info->version_string, info->console_model_string);
    return FIRMWARE_OK;
}

FirmwareResult firmware_get_features(FirmwareFeatures* features)
{
    if (!features) return FIRMWARE_ERROR;
    
    detect_features_ps4(features);
    features->launch_titles_available = true; // Assume launch titles available
    return FIRMWARE_OK;
}

FirmwareResult firmware_check_api(const char* api_name)
{
    if (!api_name) return FIRMWARE_ERROR;
    
    // Check if specific API is available
    // This would check function pointers or try to load modules
    (void)api_name;
    return FIRMWARE_OK;
}

bool firmware_is_version_supported(uint32_t min_version)
{
    return g_firmware_info.version >= min_version;
}

bool firmware_is_feature_available(const char* feature_name)
{
    (void)feature_name;
    // Would check g_firmware_features
    return true;
}

bool firmware_check_feature(uint32_t feature_flag)
{
    FirmwareFeatures features;
    firmware_get_features(&features);
    switch (feature_flag) {
        case 0x00010000: // FIRMWARE_FEATURE_LAUNCH_TITLES
            return features.launch_titles_available;
        default:
            return false;
    }
}

const char* firmware_get_version_string(uint32_t version)
{
    return version_to_string(version);
}

const char* firmware_get_model_string(ConsoleModel model)
{
    return model_to_string(model);
}

ConsoleModel firmware_detect_console_model(void)
{
    return detect_console_model_ps4();
}

uint32_t firmware_get_version(void)
{
    return g_firmware_info.version;
}