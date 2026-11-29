/**
 * RAZR Launcher - Storage Manager
 * 
 * Abstract storage interface for saving/loading data.
 * Supports PS4 save data, host filesystem, and memory storage.
 */

#ifndef RAZR_STORAGE_H
#define RAZR_STORAGE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// =============================================================================
// RESULT CODES
// =============================================================================

typedef enum {
    STORAGE_OK = 0,
    STORAGE_ERROR = -1,
    STORAGE_ERROR_INIT = -2,
    STORAGE_ERROR_NOT_FOUND = -3,
    STORAGE_ERROR_PERMISSION = -4,
    STORAGE_ERROR_SPACE = -5,
    STORAGE_ERROR_CORRUPT = -6,
    STORAGE_ERROR_NOT_INITIALIZED = -7,
} StorageResult;

// =============================================================================
// STORAGE TYPES
// =============================================================================

typedef enum {
    STORAGE_TYPE_INTERNAL = 0,   // PS4 internal storage / host app data
    STORAGE_TYPE_EXTERNAL = 1,   // USB external storage
    STORAGE_TYPE_SAVE_DATA = 2,  // PS4 save data slots
    STORAGE_TYPE_MEMORY = 3,     // In-memory (temporary)
} StorageType;

// =============================================================================
// FILE INFO
// =============================================================================

typedef struct {
    char name[256];
    char path[512];
    uint64_t size;
    uint64_t modified_time;
    bool is_directory;
    StorageType type;
} FileInfo;

// =============================================================================
// STORAGE INTERFACE
// =============================================================================

typedef struct StorageBackend StorageBackend;

typedef StorageResult (*StorageInitFn)(StorageBackend* backend);
typedef void (*StorageShutdownFn)(StorageBackend* backend);
typedef StorageResult (*StorageReadFn)(StorageBackend* backend, const char* path, void** data, uint64_t* size);
typedef StorageResult (*StorageWriteFn)(StorageBackend* backend, const char* path, const void* data, uint64_t size);
typedef StorageResult (*StorageDeleteFn)(StorageBackend* backend, const char* path);
typedef StorageResult (*StorageExistsFn)(StorageBackend* backend, const char* path);
typedef StorageResult (*StorageListFn)(StorageBackend* backend, const char* path, FileInfo** files, uint32_t* count);
typedef StorageResult (*StorageMkdirFn)(StorageBackend* backend, const char* path);
typedef uint64_t (*StorageGetFreeSpaceFn)(StorageBackend* backend);
typedef uint64_t (*StorageGetTotalSpaceFn)(StorageBackend* backend);

struct StorageBackend {
    StorageType type;
    char name[64];
    char root_path[512];
    void* user_data;
    
    StorageInitFn init;
    StorageShutdownFn shutdown;
    StorageReadFn read;
    StorageWriteFn write;
    StorageDeleteFn delete_file;
    StorageExistsFn exists;
    StorageListFn list;
    StorageMkdirFn mkdir;
    StorageGetFreeSpaceFn get_free_space;
    StorageGetTotalSpaceFn get_total_space;
};

// =============================================================================
// HIGH-LEVEL API
// =============================================================================

StorageResult storage_init(void);
void storage_shutdown(void);

// File operations
StorageResult storage_read_file(const char* path, void** data, uint64_t* size);
StorageResult storage_write_file(const char* path, const void* data, uint64_t size);
StorageResult storage_delete_file(const char* path);
StorageResult storage_file_exists(const char* path);
StorageResult storage_list_directory(const char* path, FileInfo** files, uint32_t* count);
StorageResult storage_create_directory(const char* path);

// JSON helpers
StorageResult storage_read_json(const char* path, void** json_root);
StorageResult storage_write_json(const char* path, const void* json_root);

// Backup/Restore
StorageResult storage_backup(const char* source_path, const char* backup_path);
StorageResult storage_restore(const char* backup_path, const char* target_path);

// Space info
uint64_t storage_get_free_space(StorageType type);
uint64_t storage_get_total_space(StorageType type);

// Path utilities
const char* storage_get_app_data_path(void);
const char* storage_get_user_data_path(void);
const char* storage_get_cache_path(void);
const char* storage_get_temp_path(void);
char* storage_resolve_path(const char* relative_path);

// Default backend registration
void storage_register_backend(StorageBackend* backend);
StorageBackend* storage_get_backend(StorageType type);

#ifdef __cplusplus
}
#endif

#endif // RAZR_STORAGE_H