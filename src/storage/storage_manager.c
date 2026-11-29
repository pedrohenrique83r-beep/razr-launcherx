/**
 * RAZR Launcher - Storage Manager Implementation
 */

#include "storage_manager.h"
#include "core/logger.h"
#include "core/memory.h"
#include "core/razr_time.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <dirent.h>
#include <unistd.h>
#include <errno.h>

// =============================================================================
// INTERNAL STATE
// =============================================================================

#define MAX_BACKENDS 8

typedef struct {
    StorageBackend* backends[MAX_BACKENDS];
    uint32_t backend_count;
    char app_data_path[512];
    char user_data_path[512];
    char cache_path[512];
    char temp_path[512];
    bool initialized;
} StorageManager;

static StorageManager g_storage = {0};

// =============================================================================
// FILE SYSTEM BACKEND (Native/Host)
// =============================================================================

static StorageResult fs_init(StorageBackend* backend)
{
    // Create root directory if it doesn't exist
    struct stat st = {0};
    if (stat(backend->root_path, &st) == -1) {
        mkdir(backend->root_path, 0755);
    }
    LOG_INFO("Storage", "Filesystem backend initialized at %s", backend->root_path);
    return STORAGE_OK;
}

static void fs_shutdown(StorageBackend* backend)
{
    (void)backend;
    LOG_INFO("Storage", "Filesystem backend shut down");
}

static StorageResult fs_read(StorageBackend* backend, const char* path, void** data, uint64_t* size)
{
    char full_path[1024];
    snprintf(full_path, sizeof(full_path), "%s/%s", backend->root_path, path);
    
    FILE* file = fopen(full_path, "rb");
    if (!file) {
        return STORAGE_ERROR_NOT_FOUND;
    }
    
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    if (file_size < 0) {
        fclose(file);
        return STORAGE_ERROR;
    }
    
    *data = mem_alloc(file_size + 1);
    if (!*data) {
        fclose(file);
        return STORAGE_ERROR_SPACE;
    }
    
    size_t read = fread(*data, 1, file_size, file);
    fclose(file);
    
    if (read != (size_t)file_size) {
        mem_free(*data);
        return STORAGE_ERROR;
    }
    
    ((char*)*data)[file_size] = '\0';
    *size = file_size;
    return STORAGE_OK;
}

static StorageResult fs_write(StorageBackend* backend, const char* path, const void* data, uint64_t size)
{
    char full_path[1024];
    snprintf(full_path, sizeof(full_path), "%s/%s", backend->root_path, path);
    
    // Create parent directories
    char* dir_path = mem_strdup(full_path);
    char* last_slash = strrchr(dir_path, '/');
    if (last_slash) {
        *last_slash = '\0';
        struct stat st = {0};
        if (stat(dir_path, &st) == -1) {
            // Create directories recursively
            char* p = dir_path;
            while ((p = strchr(p + 1, '/')) != NULL) {
                *p = '\0';
                mkdir(dir_path, 0755);
                *p = '/';
            }
            mkdir(dir_path, 0755);
        }
    }
    mem_free(dir_path);
    
    FILE* file = fopen(full_path, "wb");
    if (!file) {
        return STORAGE_ERROR_PERMISSION;
    }
    
    size_t written = fwrite(data, 1, size, file);
    fclose(file);
    
    return written == size ? STORAGE_OK : STORAGE_ERROR;
}

static StorageResult fs_delete(StorageBackend* backend, const char* path)
{
    char full_path[1024];
    snprintf(full_path, sizeof(full_path), "%s/%s", backend->root_path, path);
    
    if (remove(full_path) == 0) {
        return STORAGE_OK;
    }
    return STORAGE_ERROR_NOT_FOUND;
}

static StorageResult fs_exists(StorageBackend* backend, const char* path)
{
    char full_path[1024];
    snprintf(full_path, sizeof(full_path), "%s/%s", backend->root_path, path);
    
    struct stat st;
    return stat(full_path, &st) == 0 ? STORAGE_OK : STORAGE_ERROR_NOT_FOUND;
}

static StorageResult fs_list(StorageBackend* backend, const char* path, FileInfo** files, uint32_t* count)
{
    char full_path[1024];
    snprintf(full_path, sizeof(full_path), "%s/%s", backend->root_path, path);
    
    DIR* dir = opendir(full_path);
    if (!dir) {
        return STORAGE_ERROR_NOT_FOUND;
    }
    
    // Count entries first
    uint32_t entry_count = 0;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
            entry_count++;
        }
    }
    rewinddir(dir);
    
    *files = mem_alloc(entry_count * sizeof(FileInfo));
    if (!*files) {
        closedir(dir);
        return STORAGE_ERROR_SPACE;
    }
    
    uint32_t index = 0;
    while ((entry = readdir(dir)) != NULL && index < entry_count) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        FileInfo* info = &(*files)[index];
        strncpy(info->name, entry->d_name, sizeof(info->name) - 1);
        snprintf(info->path, sizeof(info->path), "%s/%s", path, entry->d_name);
        info->type = backend->type;
        
        char entry_full_path[1024];
        snprintf(entry_full_path, sizeof(entry_full_path), "%s/%s", full_path, entry->d_name);
        
        struct stat st;
        if (stat(entry_full_path, &st) == 0) {
            info->size = st.st_size;
            info->modified_time = st.st_mtime;
            info->is_directory = S_ISDIR(st.st_mode);
        }
        
        index++;
    }
    
    *count = index;
    closedir(dir);
    return STORAGE_OK;
}

static StorageResult fs_mkdir(StorageBackend* backend, const char* path)
{
    char full_path[1024];
    snprintf(full_path, sizeof(full_path), "%s/%s", backend->root_path, path);
    
    if (mkdir(full_path, 0755) == 0 || errno == EEXIST) {
        return STORAGE_OK;
    }
    return STORAGE_ERROR_PERMISSION;
}

static uint64_t fs_get_free_space(StorageBackend* backend)
{
    struct statvfs st;
    if (statvfs(backend->root_path, &st) == 0) {
        return (uint64_t)st.f_bavail * st.f_frsize;
    }
    return 0;
}

static uint64_t fs_get_total_space(StorageBackend* backend)
{
    struct statvfs st;
    if (statvfs(backend->root_path, &st) == 0) {
        return (uint64_t)st.f_blocks * st.f_frsize;
    }
    return 0;
}

// =============================================================================
// MEMORY BACKEND (Temporary)
// =============================================================================

typedef struct {
    char** keys;
    void** data;
    uint64_t* sizes;
    uint32_t count;
    uint32_t capacity;
} MemoryStorage;

static StorageResult mem_init(StorageBackend* backend)
{
    MemoryStorage* mem = mem_alloc(sizeof(MemoryStorage));
    mem->keys = NULL;
    mem->data = NULL;
    mem->sizes = NULL;
    mem->count = 0;
    mem->capacity = 0;
    backend->user_data = mem;
    return STORAGE_OK;
}

static void mem_shutdown(StorageBackend* backend)
{
    MemoryStorage* mem = (MemoryStorage*)backend->user_data;
    if (mem) {
        for (uint32_t i = 0; i < mem->count; i++) {
            mem_free(mem->keys[i]);
            mem_free(mem->data[i]);
        }
        mem_free(mem->keys);
        mem_free(mem->data);
        mem_free(mem->sizes);
        mem_free(mem);
    }
}

static int mem_find_index(MemoryStorage* mem, const char* path)
{
    for (uint32_t i = 0; i < mem->count; i++) {
        if (strcmp(mem->keys[i], path) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static StorageResult mem_read(StorageBackend* backend, const char* path, void** data, uint64_t* size)
{
    MemoryStorage* mem = (MemoryStorage*)backend->user_data;
    int idx = mem_find_index(mem, path);
    if (idx < 0) return STORAGE_ERROR_NOT_FOUND;
    
    *data = mem_alloc(mem->sizes[idx] + 1);
    if (!*data) return STORAGE_ERROR_SPACE;
    
    memcpy(*data, mem->data[idx], mem->sizes[idx]);
    ((char*)*data)[mem->sizes[idx]] = '\0';
    *size = mem->sizes[idx];
    return STORAGE_OK;
}

static StorageResult mem_write(StorageBackend* backend, const char* path, const void* data, uint64_t size)
{
    MemoryStorage* mem = (MemoryStorage*)backend->user_data;
    int idx = mem_find_index(mem, path);
    
    if (idx >= 0) {
        // Update existing
        mem_free(mem->data[idx]);
        mem->data[idx] = mem_alloc(size);
        if (!mem->data[idx]) return STORAGE_ERROR_SPACE;
        memcpy(mem->data[idx], data, size);
        mem->sizes[idx] = size;
    } else {
        // Add new
        if (mem->count >= mem->capacity) {
            uint32_t new_cap = mem->capacity == 0 ? 16 : mem->capacity * 2;
            mem->keys = mem_realloc(mem->keys, new_cap * sizeof(char*));
            mem->data = mem_realloc(mem->data, new_cap * sizeof(void*));
            mem->sizes = mem_realloc(mem->sizes, new_cap * sizeof(uint64_t));
            if (!mem->keys || !mem->data || !mem->sizes) return STORAGE_ERROR_SPACE;
            mem->capacity = new_cap;
        }
        mem->keys[mem->count] = mem_strdup(path);
        mem->data[mem->count] = mem_alloc(size);
        if (!mem->data[mem->count]) return STORAGE_ERROR_SPACE;
        memcpy(mem->data[mem->count], data, size);
        mem->sizes[mem->count] = size;
        mem->count++;
    }
    return STORAGE_OK;
}

static StorageResult mem_delete(StorageBackend* backend, const char* path)
{
    MemoryStorage* mem = (MemoryStorage*)backend->user_data;
    int idx = mem_find_index(mem, path);
    if (idx < 0) return STORAGE_ERROR_NOT_FOUND;
    
    mem_free(mem->keys[idx]);
    mem_free(mem->data[idx]);
    
    // Shift remaining
    for (uint32_t i = idx; i < mem->count - 1; i++) {
        mem->keys[i] = mem->keys[i + 1];
        mem->data[i] = mem->data[i + 1];
        mem->sizes[i] = mem->sizes[i + 1];
    }
    mem->count--;
    return STORAGE_OK;
}

static StorageResult mem_exists(StorageBackend* backend, const char* path)
{
    MemoryStorage* mem = (MemoryStorage*)backend->user_data;
    return mem_find_index(mem, path) >= 0 ? STORAGE_OK : STORAGE_ERROR_NOT_FOUND;
}

static StorageResult mem_list(StorageBackend* backend, const char* path, FileInfo** files, uint32_t* count)
{
    MemoryStorage* mem = (MemoryStorage*)backend->user_data;
    (void)path; // Memory storage is flat
    
    *files = mem_alloc(mem->count * sizeof(FileInfo));
    if (!*files) return STORAGE_ERROR_SPACE;
    
    for (uint32_t i = 0; i < mem->count; i++) {
        FileInfo* info = &(*files)[i];
        strncpy(info->name, mem->keys[i], sizeof(info->name) - 1);
        strncpy(info->path, mem->keys[i], sizeof(info->path) - 1);
        info->size = mem->sizes[i];
        info->modified_time = time_get_milliseconds() / 1000;
        info->is_directory = false;
        info->type = STORAGE_TYPE_MEMORY;
    }
    *count = mem->count;
    return STORAGE_OK;
}

static StorageResult mem_mkdir(StorageBackend* backend, const char* path)
{
    (void)backend; (void)path;
    return STORAGE_OK; // No-op for memory storage
}

static uint64_t mem_get_free_space(StorageBackend* backend)
{
    (void)backend;
    return UINT64_MAX;
}

static uint64_t mem_get_total_space(StorageBackend* backend)
{
    (void)backend;
    return UINT64_MAX;
}

// =============================================================================
// PUBLIC FUNCTIONS
// =============================================================================

StorageResult storage_init(void)
{
    if (g_storage.initialized) return STORAGE_OK;
    
    memset(&g_storage, 0, sizeof(StorageManager));
    
    // Set up default paths
    const char* home = getenv("HOME");
    if (home) {
        snprintf(g_storage.app_data_path, sizeof(g_storage.app_data_path), "%s/.razr-launcher", home);
        snprintf(g_storage.user_data_path, sizeof(g_storage.user_data_path), "%s/.razr-launcher/user", home);
        snprintf(g_storage.cache_path, sizeof(g_storage.cache_path), "%s/.razr-launcher/cache", home);
        snprintf(g_storage.temp_path, sizeof(g_storage.temp_path), "%s/.razr-launcher/tmp", home);
    } else {
        strcpy(g_storage.app_data_path, "/tmp/razr-launcher");
        strcpy(g_storage.user_data_path, "/tmp/razr-launcher/user");
        strcpy(g_storage.cache_path, "/tmp/razr-launcher/cache");
        strcpy(g_storage.temp_path, "/tmp/razr-launcher/tmp");
    }
    
    // Create directories
    mkdir(g_storage.app_data_path, 0755);
    mkdir(g_storage.user_data_path, 0755);
    mkdir(g_storage.cache_path, 0755);
    mkdir(g_storage.temp_path, 0755);
    
    // Register filesystem backend
    StorageBackend* fs_backend = mem_alloc(sizeof(StorageBackend));
    memset(fs_backend, 0, sizeof(StorageBackend));
    fs_backend->type = STORAGE_TYPE_INTERNAL;
    strcpy(fs_backend->name, "Filesystem");
    strcpy(fs_backend->root_path, g_storage.app_data_path);
    fs_backend->init = fs_init;
    fs_backend->shutdown = fs_shutdown;
    fs_backend->read = fs_read;
    fs_backend->write = fs_write;
    fs_backend->delete_file = fs_delete;
    fs_backend->exists = fs_exists;
    fs_backend->list = fs_list;
    fs_backend->mkdir = fs_mkdir;
    fs_backend->get_free_space = fs_get_free_space;
    fs_backend->get_total_space = fs_get_total_space;
    storage_register_backend(fs_backend);
    
    // Register memory backend
    StorageBackend* mem_backend = mem_alloc(sizeof(StorageBackend));
    memset(mem_backend, 0, sizeof(StorageBackend));
    mem_backend->type = STORAGE_TYPE_MEMORY;
    strcpy(mem_backend->name, "Memory");
    mem_backend->init = mem_init;
    mem_backend->shutdown = mem_shutdown;
    mem_backend->read = mem_read;
    mem_backend->write = mem_write;
    mem_backend->delete_file = mem_delete;
    mem_backend->exists = mem_exists;
    mem_backend->list = mem_list;
    mem_backend->mkdir = mem_mkdir;
    mem_backend->get_free_space = mem_get_free_space;
    mem_backend->get_total_space = mem_get_total_space;
    storage_register_backend(mem_backend);
    
    // Initialize all backends
    for (uint32_t i = 0; i < g_storage.backend_count; i++) {
        g_storage.backends[i]->init(g_storage.backends[i]);
    }
    
    g_storage.initialized = true;
    LOG_INFO("Storage", "Storage manager initialized");
    return STORAGE_OK;
}

void storage_shutdown(void)
{
    if (!g_storage.initialized) return;
    
    for (uint32_t i = 0; i < g_storage.backend_count; i++) {
        g_storage.backends[i]->shutdown(g_storage.backends[i]);
        mem_free(g_storage.backends[i]);
    }
    g_storage.backend_count = 0;
    g_storage.initialized = false;
    LOG_INFO("Storage", "Storage manager shut down");
}

void storage_register_backend(StorageBackend* backend)
{
    if (g_storage.backend_count < MAX_BACKENDS) {
        g_storage.backends[g_storage.backend_count++] = backend;
    }
}

StorageBackend* storage_get_backend(StorageType type)
{
    for (uint32_t i = 0; i < g_storage.backend_count; i++) {
        if (g_storage.backends[i]->type == type) {
            return g_storage.backends[i];
        }
    }
    return NULL;
}

StorageResult storage_read_file(const char* path, void** data, uint64_t* size)
{
    if (!g_storage.initialized) return STORAGE_ERROR_NOT_INITIALIZED;
    StorageBackend* backend = storage_get_backend(STORAGE_TYPE_INTERNAL);
    return backend ? backend->read(backend, path, data, size) : STORAGE_ERROR;
}

StorageResult storage_write_file(const char* path, const void* data, uint64_t size)
{
    if (!g_storage.initialized) return STORAGE_ERROR_NOT_INITIALIZED;
    StorageBackend* backend = storage_get_backend(STORAGE_TYPE_INTERNAL);
    return backend ? backend->write(backend, path, data, size) : STORAGE_ERROR;
}

StorageResult storage_delete_file(const char* path)
{
    if (!g_storage.initialized) return STORAGE_ERROR_NOT_INITIALIZED;
    StorageBackend* backend = storage_get_backend(STORAGE_TYPE_INTERNAL);
    return backend ? backend->delete_file(backend, path) : STORAGE_ERROR;
}

StorageResult storage_file_exists(const char* path)
{
    if (!g_storage.initialized) return STORAGE_ERROR_NOT_INITIALIZED;
    StorageBackend* backend = storage_get_backend(STORAGE_TYPE_INTERNAL);
    return backend ? backend->exists(backend, path) : STORAGE_ERROR;
}

StorageResult storage_list_directory(const char* path, FileInfo** files, uint32_t* count)
{
    if (!g_storage.initialized) return STORAGE_ERROR_NOT_INITIALIZED;
    StorageBackend* backend = storage_get_backend(STORAGE_TYPE_INTERNAL);
    return backend ? backend->list(backend, path, files, count) : STORAGE_ERROR;
}

StorageResult storage_create_directory(const char* path)
{
    if (!g_storage.initialized) return STORAGE_ERROR_NOT_INITIALIZED;
    StorageBackend* backend = storage_get_backend(STORAGE_TYPE_INTERNAL);
    return backend ? backend->mkdir(backend, path) : STORAGE_ERROR;
}

StorageResult storage_read_json(const char* path, void** json_root)
{
    (void)json_root;
    // Would use jansson or cJSON to parse
    void* data;
    uint64_t size;
    StorageResult result = storage_read_file(path, &data, &size);
    if (result == STORAGE_OK) {
        // Parse JSON here
        mem_free(data);
    }
    return result;
}

StorageResult storage_write_json(const char* path, const void* json_root)
{
    (void)json_root;
    // Would serialize JSON here
    return STORAGE_OK;
}

StorageResult storage_backup(const char* source_path, const char* backup_path)
{
    void* data;
    uint64_t size;
    StorageResult result = storage_read_file(source_path, &data, &size);
    if (result == STORAGE_OK) {
        result = storage_write_file(backup_path, data, size);
        mem_free(data);
    }
    return result;
}

StorageResult storage_restore(const char* backup_path, const char* target_path)
{
    return storage_backup(backup_path, target_path);
}

uint64_t storage_get_free_space(StorageType type)
{
    StorageBackend* backend = storage_get_backend(type);
    return backend ? backend->get_free_space(backend) : 0;
}

uint64_t storage_get_total_space(StorageType type)
{
    StorageBackend* backend = storage_get_backend(type);
    return backend ? backend->get_total_space(backend) : 0;
}

const char* storage_get_app_data_path(void)
{
    return g_storage.app_data_path;
}

const char* storage_get_user_data_path(void)
{
    return g_storage.user_data_path;
}

const char* storage_get_cache_path(void)
{
    return g_storage.cache_path;
}

const char* storage_get_temp_path(void)
{
    return g_storage.temp_path;
}

char* storage_resolve_path(const char* relative_path)
{
    char* full = mem_alloc(strlen(g_storage.app_data_path) + strlen(relative_path) + 2);
    sprintf(full, "%s/%s", g_storage.app_data_path, relative_path);
    return full;
}