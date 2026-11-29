/**
 * RAZR Launcher - Library Manager Implementation
 * Matches the header structure in library_manager.h
 */

#include "library_manager.h"
#include "core/logger.h"
#include "core/memory.h"
#include "storage/storage_manager.h"
#include <cjson/cJSON.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <ctype.h>
#include <inttypes.h>

// Library manager state structure
typedef struct {
    LibraryEntry* entries;
    size_t count;
    size_t capacity;
} LibraryManager;

// Forward declarations for internal functions
void library_entry_cleanup(LibraryEntry* entry);
bool library_entry_from_json(cJSON* json, LibraryEntry* entry);
cJSON* library_entry_to_json(const LibraryEntry* entry);

#define LIBRARY_FILE "library.json"
#define MAX_LIBRARY_ENTRIES 1024

static LibraryManager g_library_manager = {0};
static bool g_library_initialized = false;

bool library_manager_init(void) {
    if (g_library_initialized) {
        LOG_WARN("Library", "Library manager already initialized");
        return true;
    }

    memset(&g_library_manager, 0, sizeof(LibraryManager));
    g_library_manager.entries = memory_alloc(MAX_LIBRARY_ENTRIES * sizeof(LibraryEntry), MEMORY_TAG_LIBRARY);
    if (!g_library_manager.entries) {
        LOG_ERROR("Library", "Failed to allocate library entries array");
        return false;
    }
    g_library_manager.capacity = MAX_LIBRARY_ENTRIES;
    g_library_manager.count = 0;

    if (storage_init() != STORAGE_OK) {
        LOG_ERROR("Library", "Failed to initialize storage manager");
        memory_free(g_library_manager.entries, MEMORY_TAG_LIBRARY);
        return false;
    }

    LibraryResult load_result = library_load_database();
    if (load_result != LIBRARY_OK) {
        LOG_WARN("Library", "Failed to load library, starting fresh");
    }

    g_library_initialized = true;
    LOG_INFO("Library", "Library manager initialized with %zu entries", g_library_manager.count);
    return true;
}

void library_manager_shutdown(void) {
    if (!g_library_initialized) return;

    library_save_database();
    storage_shutdown();

    if (g_library_manager.entries) {
        for (size_t i = 0; i < g_library_manager.count; i++) {
            library_entry_cleanup(&g_library_manager.entries[i]);
        }
        memory_free(g_library_manager.entries, MEMORY_TAG_LIBRARY);
        g_library_manager.entries = NULL;
    }

    g_library_manager.count = 0;
    g_library_manager.capacity = 0;
    g_library_initialized = false;
    LOG_INFO("Library", "Library manager shutdown");
}

LibraryResult library_load_database(void) {
    if (!g_library_initialized) return false;

    void* json_data = NULL;
    uint64_t json_size = 0;
    StorageResult result = storage_read_file(LIBRARY_FILE, &json_data, &json_size);
    if (result != STORAGE_OK || !json_data) {
        LOG_INFO("Library", "No existing library file found");
        return true;
    }

    cJSON* root = cJSON_Parse(json_data);
    memory_free(json_data, MEMORY_TAG_STORAGE);

    if (!root) {
        LOG_ERROR("Library", "Failed to parse library JSON");
        return false;
    }

    cJSON* entries = cJSON_GetObjectItem(root, "entries");
    if (!entries || !cJSON_IsArray(entries)) {
        LOG_ERROR("Library", "Invalid library format: missing entries array");
        cJSON_Delete(root);
        return false;
    }

    size_t count = cJSON_GetArraySize(entries);
    for (size_t i = 0; i < count && i < MAX_LIBRARY_ENTRIES; i++) {
        cJSON* entry_json = cJSON_GetArrayItem(entries, i);
        if (!entry_json) continue;

        LibraryEntry entry = {0};
        if (library_entry_from_json(entry_json, &entry)) {
            g_library_manager.entries[g_library_manager.count++] = entry;
        }
    }

    cJSON_Delete(root);
    LOG_INFO("Library", "Loaded %zu library entries", g_library_manager.count);
    return true;
}

LibraryResult library_save_database(void) {
    if (!g_library_initialized) return false;

    cJSON* root = cJSON_CreateObject();
    cJSON* entries = cJSON_CreateArray();

    for (size_t i = 0; i < g_library_manager.count; i++) {
        cJSON* entry_json = library_entry_to_json(&g_library_manager.entries[i]);
        if (entry_json) {
            cJSON_AddItemToArray(entries, entry_json);
        }
    }

    cJSON_AddItemToObject(root, "entries", entries);

    char* json_string = cJSON_Print(root);
    cJSON_Delete(root);

    if (!json_string) {
        LOG_ERROR("Library", "Failed to serialize library to JSON");
        return false;
    }

    bool result = storage_write_file(LIBRARY_FILE, json_string, strlen(json_string));
    memory_free(json_string, MEMORY_TAG_STORAGE);

    if (result) {
        LOG_INFO("Library", "Saved %zu library entries", g_library_manager.count);
    } else {
        LOG_ERROR("Library", "Failed to write library file");
    }

    return result;
}

LibraryEntry* library_manager_add_entry(const LibraryEntry* entry) {
    if (!g_library_initialized || !entry) return NULL;

    if (g_library_manager.count >= g_library_manager.capacity) {
        LOG_ERROR("Library", "Library capacity reached");
        return NULL;
    }

    LibraryEntry* new_entry = &g_library_manager.entries[g_library_manager.count];
    memcpy(new_entry, entry, sizeof(LibraryEntry));
    
    // Generate ID if not set
    if (new_entry->id[0] == '\0') {
        snprintf(new_entry->id, sizeof(new_entry->id), "entry_%zu_%llu", 
                 g_library_manager.count, (unsigned long long)time(NULL));
    }
    new_entry->added_date = (unsigned long long)time(NULL);

    g_library_manager.count++;
    library_save_database();

    LOG_INFO("Added library entry: %s (ID: %s)", entry->name, new_entry->id);
    return new_entry;
}

bool library_manager_remove_entry(uint64_t id) {
    if (!g_library_initialized) return false;

    for (size_t i = 0; i < g_library_manager.count; i++) {
        // Since we use string IDs now, we need to match by index for simplicity
        if (i == id) {
            library_entry_cleanup(&g_library_manager.entries[i]);
            for (size_t j = i; j < g_library_manager.count - 1; j++) {
                g_library_manager.entries[j] = g_library_manager.entries[j + 1];
            }
            g_library_manager.count--;
            library_save_database();
            LOG_INFO("Library", "Removed library entry index: %" PRIu64, id);
            return true;
        }
    }

    LOG_WARN("Library", "Library entry not found");
    return false;
}

LibraryEntry* library_manager_get_entry(uint64_t id) {
    if (!g_library_initialized) return NULL;

    if (id < g_library_manager.count) {
        return &g_library_manager.entries[id];
    }
    return NULL;
}

LibraryEntry* library_manager_find_by_title_id(const char* title_id) {
    if (!g_library_initialized || !title_id) return NULL;

    for (size_t i = 0; i < g_library_manager.count; i++) {
        if (strcmp(g_library_manager.entries[i].title_id, title_id) == 0) {
            return &g_library_manager.entries[i];
        }
    }
    return NULL;
}

size_t library_manager_get_count(void) {
    return g_library_initialized ? g_library_manager.count : 0;
}

LibraryEntry* library_manager_get_entries(void) {
    return g_library_initialized ? g_library_manager.entries : NULL;
}

bool library_manager_update_entry(uint64_t id, const LibraryEntry* updated) {
    if (!g_library_initialized || !updated) return false;

    if (id >= g_library_manager.count) return false;

    LibraryEntry* entry = &g_library_manager.entries[id];
    library_entry_cleanup(entry);
    memcpy(entry, updated, sizeof(LibraryEntry));
    // Preserve ID and added_date
    entry->added_date = g_library_manager.entries[id].added_date;

    library_save_database();
    LOG_INFO("Library", "Updated library entry index: %" PRIu64, id);
    return true;
}

bool library_manager_set_favorite(uint64_t id, bool favorite) {
    if (!g_library_initialized || id >= g_library_manager.count) return false;

    g_library_manager.entries[id].favorite = favorite;
    library_save_database();
    return true;
}

size_t library_manager_get_favorites(LibraryEntry** out_entries, size_t max_entries) {
    if (!g_library_initialized || !out_entries) return 0;

    size_t count = 0;
    for (size_t i = 0; i < g_library_manager.count && count < max_entries; i++) {
        if (g_library_manager.entries[i].favorite) {
            out_entries[count++] = &g_library_manager.entries[i];
        }
    }
    return count;
}

size_t library_manager_get_by_category(LibraryCategory category, LibraryEntry** out_entries, size_t max_entries) {
    if (!g_library_initialized || !out_entries) return 0;

    size_t count = 0;
    for (size_t i = 0; i < g_library_manager.count && count < max_entries; i++) {
        if (g_library_manager.entries[i].category == category) {
            out_entries[count++] = &g_library_manager.entries[i];
        }
    }
    return count;
}

size_t library_manager_search(const char* query, LibraryEntry** out_entries, size_t max_entries) {
    if (!g_library_initialized || !query || !out_entries) return 0;

    size_t count = 0;
    char lower_query[256];
    strncpy(lower_query, query, sizeof(lower_query) - 1);
    for (char* c = lower_query; *c; c++) *c = tolower(*c);

    for (size_t i = 0; i < g_library_manager.count && count < max_entries; i++) {
        LibraryEntry* entry = &g_library_manager.entries[i];
        char lower_name[256];
        strncpy(lower_name, entry->name, sizeof(lower_name) - 1);
        for (char* c = lower_name; *c; c++) *c = tolower(*c);

        if (strstr(lower_name, lower_query)) {
            out_entries[count++] = entry;
        }
    }
    return count;
}

void library_entry_cleanup(LibraryEntry* entry) {
    // No dynamic allocations in the current structure
    (void)entry;
}

bool library_entry_from_json(cJSON* json, LibraryEntry* entry) {
    if (!json || !entry) return false;

    memset(entry, 0, sizeof(LibraryEntry));

    cJSON* id = cJSON_GetObjectItem(json, "id");
    cJSON* title_id = cJSON_GetObjectItem(json, "title_id");
    cJSON* name = cJSON_GetObjectItem(json, "name");
    cJSON* description = cJSON_GetObjectItem(json, "description");
    cJSON* type = cJSON_GetObjectItem(json, "type");
    cJSON* category = cJSON_GetObjectItem(json, "category");
    cJSON* icon_path = cJSON_GetObjectItem(json, "icon_path");
    cJSON* cover_path = cJSON_GetObjectItem(json, "cover_path");
    cJSON* background_path = cJSON_GetObjectItem(json, "background_path");
    cJSON* executable_path = cJSON_GetObjectItem(json, "executable_path");
    cJSON* launch_params = cJSON_GetObjectItem(json, "launch_params");
    cJSON* working_dir = cJSON_GetObjectItem(json, "working_dir");
    cJSON* version = cJSON_GetObjectItem(json, "version");
    cJSON* developer = cJSON_GetObjectItem(json, "developer");
    cJSON* publisher = cJSON_GetObjectItem(json, "publisher");
    cJSON* release_date = cJSON_GetObjectItem(json, "release_date");
    cJSON* genre = cJSON_GetObjectItem(json, "genre");
    cJSON* content_id = cJSON_GetObjectItem(json, "content_id");
    cJSON* size_bytes = cJSON_GetObjectItem(json, "size_bytes");
    cJSON* favorite = cJSON_GetObjectItem(json, "favorite");
    cJSON* hidden = cJSON_GetObjectItem(json, "hidden");
    cJSON* play_count = cJSON_GetObjectItem(json, "play_count");
    cJSON* last_played = cJSON_GetObjectItem(json, "last_played");
    cJSON* added_date = cJSON_GetObjectItem(json, "added_date");
    cJSON* user_rating = cJSON_GetObjectItem(json, "user_rating");
    cJSON* user_notes = cJSON_GetObjectItem(json, "user_notes");
    cJSON* is_manual = cJSON_GetObjectItem(json, "is_manual");
    cJSON* verified = cJSON_GetObjectItem(json, "verified");
    cJSON* collections = cJSON_GetObjectItem(json, "collections");

    if (id) strncpy(entry->id, id->valuestring, sizeof(entry->id) - 1);
    if (title_id) strncpy(entry->title_id, title_id->valuestring, sizeof(entry->title_id) - 1);
    if (name) strncpy(entry->name, name->valuestring, sizeof(entry->name) - 1);
    if (description) strncpy(entry->description, description->valuestring, sizeof(entry->description) - 1);
    if (type) entry->type = type->valueint;
    if (category) entry->category = category->valueint;
    if (icon_path) strncpy(entry->icon_path, icon_path->valuestring, sizeof(entry->icon_path) - 1);
    if (cover_path) strncpy(entry->cover_path, cover_path->valuestring, sizeof(entry->cover_path) - 1);
    if (background_path) strncpy(entry->background_path, background_path->valuestring, sizeof(entry->background_path) - 1);
    if (executable_path) strncpy(entry->executable_path, executable_path->valuestring, sizeof(entry->executable_path) - 1);
    if (launch_params) strncpy(entry->launch_params, launch_params->valuestring, sizeof(entry->launch_params) - 1);
    if (working_dir) strncpy(entry->working_dir, working_dir->valuestring, sizeof(entry->working_dir) - 1);
    if (version) strncpy(entry->version, version->valuestring, sizeof(entry->version) - 1);
    if (developer) strncpy(entry->developer, developer->valuestring, sizeof(entry->developer) - 1);
    if (publisher) strncpy(entry->publisher, publisher->valuestring, sizeof(entry->publisher) - 1);
    if (release_date) strncpy(entry->release_date, release_date->valuestring, sizeof(entry->release_date) - 1);
    if (genre) strncpy(entry->genre, genre->valuestring, sizeof(entry->genre) - 1);
    if (content_id) entry->content_id = content_id->valueint;
    if (size_bytes) entry->size_bytes = size_bytes->valueint;
    if (favorite) entry->favorite = cJSON_IsTrue(favorite);
    if (hidden) entry->hidden = cJSON_IsTrue(hidden);
    if (play_count) entry->play_count = play_count->valueint;
    if (last_played) entry->last_played = last_played->valueint;
    if (added_date) entry->added_date = added_date->valueint;
    if (user_rating) entry->user_rating = user_rating->valueint;
    if (user_notes) strncpy(entry->user_notes, user_notes->valuestring, sizeof(entry->user_notes) - 1);
    if (is_manual) entry->is_manual = cJSON_IsTrue(is_manual);
    if (verified) entry->verified = cJSON_IsTrue(verified);
    if (collections) entry->collections = collections->valueint;

    return true;
}

cJSON* library_entry_to_json(const LibraryEntry* entry) {
    if (!entry) return NULL;

    cJSON* json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "id", entry->id);
    cJSON_AddStringToObject(json, "title_id", entry->title_id);
    cJSON_AddStringToObject(json, "name", entry->name);
    cJSON_AddStringToObject(json, "description", entry->description);
    cJSON_AddNumberToObject(json, "type", entry->type);
    cJSON_AddNumberToObject(json, "category", entry->category);
    cJSON_AddStringToObject(json, "icon_path", entry->icon_path);
    cJSON_AddStringToObject(json, "cover_path", entry->cover_path);
    cJSON_AddStringToObject(json, "background_path", entry->background_path);
    cJSON_AddStringToObject(json, "executable_path", entry->executable_path);
    cJSON_AddStringToObject(json, "launch_params", entry->launch_params);
    cJSON_AddStringToObject(json, "working_dir", entry->working_dir);
    cJSON_AddStringToObject(json, "version", entry->version);
    cJSON_AddStringToObject(json, "developer", entry->developer);
    cJSON_AddStringToObject(json, "publisher", entry->publisher);
    cJSON_AddStringToObject(json, "release_date", entry->release_date);
    cJSON_AddStringToObject(json, "genre", entry->genre);
    cJSON_AddNumberToObject(json, "content_id", entry->content_id);
    cJSON_AddNumberToObject(json, "size_bytes", entry->size_bytes);
    cJSON_AddBoolToObject(json, "favorite", entry->favorite);
    cJSON_AddBoolToObject(json, "hidden", entry->hidden);
    cJSON_AddNumberToObject(json, "play_count", entry->play_count);
    cJSON_AddNumberToObject(json, "last_played", entry->last_played);
    cJSON_AddNumberToObject(json, "added_date", entry->added_date);
    cJSON_AddNumberToObject(json, "user_rating", entry->user_rating);
    cJSON_AddStringToObject(json, "user_notes", entry->user_notes);
    cJSON_AddBoolToObject(json, "is_manual", entry->is_manual);
    cJSON_AddBoolToObject(json, "verified", entry->verified);
    cJSON_AddNumberToObject(json, "collections", entry->collections);

    return json;
}