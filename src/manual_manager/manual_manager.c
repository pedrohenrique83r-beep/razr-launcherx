/**
 * RAZR Launcher - Manual Manager Implementation
 */

#include "manual_manager.h"
#include "core/logger.h"
#include "core/memory.h"
#include "storage/storage_manager.h"
#include <string.h>

#define MANUAL_FILE "manual_entries.json"
#define MAX_MANUAL_ENTRIES 1024

static ManualEntry g_manual_entries[MAX_MANUAL_ENTRIES];
static size_t g_manual_count = 0;
static bool g_initialized = false;

bool manual_manager_init(void) {
    if (g_initialized) return true;
    memset(g_manual_entries, 0, sizeof(g_manual_entries));
    g_manual_count = 0;
    g_initialized = true;
    LOG_INFO("ManualManager", "Manual manager initialized");
    return true;
}

void manual_manager_shutdown(void) {
    if (!g_initialized) return;
    g_initialized = false;
    LOG_INFO("ManualManager", "Manual manager shutdown");
}

bool manual_manager_add_entry(const ManualEntry* entry) {
    if (!g_initialized || !entry || g_manual_count >= MAX_MANUAL_ENTRIES) return false;
    g_manual_entries[g_manual_count++] = *entry;
    LOG_INFO("ManualManager", "Added manual entry: %s", entry->name);
    return true;
}

bool manual_manager_remove_entry(uint64_t id) {
    if (!g_initialized || id >= g_manual_count) return false;
    for (size_t i = id; i < g_manual_count - 1; i++) {
        g_manual_entries[i] = g_manual_entries[i + 1];
    }
    g_manual_count--;
    LOG_INFO("ManualManager", "Removed manual entry ID: %llu", id);
    return true;
}

bool manual_manager_update_entry(uint64_t id, const ManualEntry* entry) {
    if (!g_initialized || !entry || id >= g_manual_count) return false;
    g_manual_entries[id] = *entry;
    LOG_INFO("ManualManager", "Updated manual entry ID: %llu", id);
    return true;
}

ManualEntry* manual_manager_get_entry(uint64_t id) {
    if (!g_initialized || id >= g_manual_count) return NULL;
    return &g_manual_entries[id];
}

size_t manual_manager_get_all(ManualEntry** out_entries, size_t max_entries) {
    if (!g_initialized || !out_entries) return 0;
    size_t count = g_manual_count < max_entries ? g_manual_count : max_entries;
    for (size_t i = 0; i < count; i++) {
        out_entries[i] = &g_manual_entries[i];
    }
    return count;
}