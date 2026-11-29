/**
 * RAZR Launcher - Search Manager Implementation
 */

#include "search_manager.h"
#include "core/logger.h"
#include "core/memory.h"
#include <string.h>
#include <ctype.h>

#define MAX_INDEX_ENTRIES 1024

typedef struct {
    uint64_t id;
    char name[256];
    char description[1024];
    char searchable_text[1280];
} SearchIndexEntry;

static SearchIndexEntry g_search_index[MAX_INDEX_ENTRIES];
static size_t g_index_count = 0;
static bool g_initialized = false;

bool search_manager_init(void) {
    if (g_initialized) return true;
    memset(g_search_index, 0, sizeof(g_search_index));
    g_index_count = 0;
    g_initialized = true;
    LOG_INFO("Search", "Search manager initialized");
    return true;
}

void search_manager_shutdown(void) {
    if (!g_initialized) return;
    g_initialized = false;
    LOG_INFO("Search", "Search manager shutdown");
}

size_t search_execute(const char* query, uint64_t* out_ids, size_t max_results) {
    if (!g_initialized || !query || !out_ids) return 0;
    
    char lower_query[256];
    strncpy(lower_query, query, sizeof(lower_query) - 1);
    for (char* c = lower_query; *c; c++) *c = tolower(*c);
    
    size_t count = 0;
    for (size_t i = 0; i < g_index_count && count < max_results; i++) {
        if (strstr(g_search_index[i].searchable_text, lower_query)) {
            out_ids[count++] = g_search_index[i].id;
        }
    }
    
    LOG_INFO("Search", "Search for '%s' returned %zu results", query, count);
    return count;
}

void search_add_to_index(uint64_t id, const char* name, const char* description) {
    if (!g_initialized || g_index_count >= MAX_INDEX_ENTRIES) return;
    
    SearchIndexEntry* entry = &g_search_index[g_index_count++];
    entry->id = id;
    strncpy(entry->name, name ? name : "", sizeof(entry->name) - 1);
    strncpy(entry->description, description ? description : "", sizeof(entry->description) - 1);
    
    // Build searchable text (lowercase)
    char combined[1280];
    snprintf(combined, sizeof(combined), "%s %s", entry->name, entry->description);
    for (char* c = combined; *c; c++) *c = tolower(*c);
    strncpy(entry->searchable_text, combined, sizeof(entry->searchable_text) - 1);
}

void search_remove_from_index(uint64_t id) {
    if (!g_initialized) return;
    
    for (size_t i = 0; i < g_index_count; i++) {
        if (g_search_index[i].id == id) {
            for (size_t j = i; j < g_index_count - 1; j++) {
                g_search_index[j] = g_search_index[j + 1];
            }
            g_index_count--;
            break;
        }
    }
}

void search_clear_index(void) {
    if (!g_initialized) return;
    g_index_count = 0;
    LOG_INFO("Search", "Search index cleared");
}