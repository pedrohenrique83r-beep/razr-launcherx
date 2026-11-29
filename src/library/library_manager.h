/**
 * RAZR Launcher - Library Manager
 * 
 * Manages the game/application library: identification, categorization,
 * manual entries, favorites, collections, and persistence.
 */

#ifndef RAZR_LIBRARY_H
#define RAZR_LIBRARY_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// =============================================================================
// LIBRARY MANAGER API
// =============================================================================

bool library_manager_init(void);
void library_manager_shutdown(void);

// =============================================================================
// RESULT CODES
// =============================================================================

typedef enum {
    LIBRARY_OK = 0,
    LIBRARY_ERROR = -1,
    LIBRARY_ERROR_INIT = -2,
    LIBRARY_ERROR_NOT_FOUND = -3,
    LIBRARY_ERROR_DUPLICATE = -4,
    LIBRARY_ERROR_INVALID_DATA = -5,
    LIBRARY_ERROR_STORAGE = -6,
    LIBRARY_ERROR_NOT_INITIALIZED = -7,
} LibraryResult;

// =============================================================================
// ENTRY TYPES AND CATEGORIES
// =============================================================================

typedef enum {
    ENTRY_TYPE_UNKNOWN = 0,
    ENTRY_TYPE_GAME = 1,
    ENTRY_TYPE_APPLICATION = 2,
    ENTRY_TYPE_HOMEBREW = 3,
    ENTRY_TYPE_TOOL = 4,
    ENTRY_TYPE_SYSTEM = 5,
} EntryType;

typedef enum {
    CATEGORY_ALL = 0,
    CATEGORY_GAMES = 1,
    CATEGORY_APPS = 2,
    CATEGORY_HOMEBREW = 3,
    CATEGORY_TOOLS = 4,
    CATEGORY_FAVORITES = 5,
    CATEGORY_MANUAL = 6,
    CATEGORY_RECENT = 7,
} LibraryCategory;

// =============================================================================
// LIBRARY ENTRY
// =============================================================================

#define MAX_TITLE_ID_LEN 16
#define MAX_NAME_LEN 128
#define MAX_DESCRIPTION_LEN 1024
#define MAX_PATH_LEN 512
#define MAX_URL_LEN 512

typedef struct {
    // Unique identifier
    char id[64];                    // Internal unique ID (UUID)
    char title_id[MAX_TITLE_ID_LEN]; // PS4 Title ID (e.g., CUSA00001)
    
    // Basic info
    char name[MAX_NAME_LEN];
    char description[MAX_DESCRIPTION_LEN];
    EntryType type;
    LibraryCategory category;
    
    // Visual assets
    char icon_path[MAX_PATH_LEN];    // Path to icon (128x128 or 256x256)
    char cover_path[MAX_PATH_LEN];   // Path to cover art (banner)
    char background_path[MAX_PATH_LEN]; // Path to background
    
    // Execution
    char executable_path[MAX_PATH_LEN]; // Path to eboot.bin/self
    char launch_params[MAX_PATH_LEN];   // Launch parameters
    char working_dir[MAX_PATH_LEN];     // Working directory
    
    // Metadata
    char version[32];
    char developer[128];
    char publisher[128];
    char release_date[32];
    char genre[64];
    uint32_t content_id;           // Content ID if available
    uint64_t size_bytes;           // Installed size
    
    // User data
    bool favorite;
    bool hidden;
    uint32_t play_count;
    uint64_t last_played;          // Timestamp
    uint64_t added_date;           // Timestamp
    int user_rating;               // 0-5 stars
    char user_notes[512];
    
    // Manual entry flag
    bool is_manual;                // True if added manually
    bool verified;                 // True if launch verified
    
    // Collection membership (bitmask for up to 32 collections)
    uint32_t collections;
} LibraryEntry;

// =============================================================================
// COLLECTION
// =============================================================================

#define MAX_COLLECTION_NAME 64
#define MAX_COLLECTIONS 32

typedef struct {
    char id[64];
    char name[MAX_COLLECTION_NAME];
    char description[256];
    uint32_t color;                // ARGB color for UI
    uint32_t entry_count;
    bool system;                   // System collection (non-deletable)
    uint64_t created_date;
    uint64_t modified_date;
} Collection;

// =============================================================================
// LIBRARY STATISTICS
// =============================================================================

typedef struct {
    uint32_t total_entries;
    uint32_t games_count;
    uint32_t apps_count;
    uint32_t homebrew_count;
    uint32_t tools_count;
    uint32_t manual_count;
    uint32_t favorites_count;
    uint32_t hidden_count;
    uint64_t total_size_bytes;
} LibraryStats;

// =============================================================================
// SCAN OPTIONS
// =============================================================================

typedef struct {
    bool scan_games;
    bool scan_apps;
    bool scan_homebrew;
    bool scan_tools;
    bool update_metadata;
    bool preserve_manual;
    bool remove_missing;
    const char* custom_paths[8];
    uint32_t custom_path_count;
} ScanOptions;

// =============================================================================
// FUNCTION DECLARATIONS
// =============================================================================

LibraryResult library_init(void);
void library_shutdown(void);

// Database operations
LibraryResult library_load_database(void);
LibraryResult library_save_database(void);
LibraryResult library_backup_database(const char* path);
LibraryResult library_restore_database(const char* path);

// Entry management
LibraryResult library_add_entry(const LibraryEntry* entry, char* out_id);
LibraryResult library_update_entry(const LibraryEntry* entry);
LibraryResult library_remove_entry(const char* id);
LibraryResult library_get_entry(const char* id, LibraryEntry* out_entry);
LibraryResult library_get_entry_by_title_id(const char* title_id, LibraryEntry* out_entry);

// Queries
uint32_t library_get_entry_count(LibraryCategory category);
LibraryResult library_get_entries(LibraryCategory category, LibraryEntry** entries, uint32_t* count);
LibraryResult library_search_entries(const char* query, LibraryEntry** entries, uint32_t* count);
LibraryResult library_get_favorites(LibraryEntry** entries, uint32_t* count);
LibraryResult library_get_recent(uint32_t limit, LibraryEntry** entries, uint32_t* count);

// Favorites
LibraryResult library_set_favorite(const char* id, bool favorite);
LibraryResult library_toggle_favorite(const char* id);

// Manual entries
LibraryResult library_add_manual_entry(const LibraryEntry* entry, char* out_id);
LibraryResult library_update_manual_entry(const char* id, const LibraryEntry* entry);

// Collections
LibraryResult library_create_collection(const Collection* collection, char* out_id);
LibraryResult library_update_collection(const Collection* collection);
LibraryResult library_delete_collection(const char* id);
LibraryResult library_get_collection(const char* id, Collection* out_collection);
LibraryResult library_get_all_collections(Collection** collections, uint32_t* count);
LibraryResult library_add_to_collection(const char* entry_id, const char* collection_id);
LibraryResult library_remove_from_collection(const char* entry_id, const char* collection_id);
LibraryResult library_get_collection_entries(const char* collection_id, LibraryEntry** entries, uint32_t* count);

// Scanning/Identification
LibraryResult library_scan(const ScanOptions* options, uint32_t* found_count);
LibraryResult library_identify_entry(LibraryEntry* entry); // Auto-fill metadata

// Statistics
LibraryResult library_get_stats(LibraryStats* stats);

// Play tracking
LibraryResult library_record_play(const char* id);
LibraryResult library_increment_play_count(const char* id);

// Verification
LibraryResult library_verify_entry(const char* id, bool* can_launch);
LibraryResult library_verify_all(void);

// Import/Export
LibraryResult library_export_entries(const char* path, LibraryCategory category);
LibraryResult library_import_entries(const char* path);

#ifdef __cplusplus
}
#endif

#endif // RAZR_LIBRARY_H