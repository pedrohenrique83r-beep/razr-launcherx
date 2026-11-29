/**
 * RAZR Launcher - Memory Management
 * 
 * Custom allocators, memory tracking, and pool allocation for PS4.
 */

#ifndef RAZR_MEMORY_H
#define RAZR_MEMORY_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// =============================================================================
// RESULT CODES
// =============================================================================

typedef enum {
    MEMORY_OK = 0,
    MEMORY_ERROR = -1,
    MEMORY_ERROR_OOM = -2,
    MEMORY_ERROR_INVALID_PTR = -3,
    MEMORY_ERROR_ALIGNMENT = -4,
    MEMORY_ERROR_NOT_INITIALIZED = -5
} MemoryResult;

// =============================================================================
// ALLOCATOR INTERFACE
// =============================================================================

typedef struct Allocator Allocator;

typedef void* (*AllocatorAllocFn)(Allocator* allocator, size_t size, size_t alignment);
typedef void (*AllocatorFreeFn)(Allocator* allocator, void* ptr);
typedef void* (*AllocatorReallocFn)(Allocator* allocator, void* ptr, size_t new_size, size_t alignment);
typedef size_t (*AllocatorGetSizeFn)(Allocator* allocator, const void* ptr);

struct Allocator {
    AllocatorAllocFn alloc;
    AllocatorFreeFn free;
    AllocatorReallocFn realloc;
    AllocatorGetSizeFn get_size;
    void* user_data;
    const char* name;
    size_t total_allocated;
    size_t peak_allocated;
    size_t allocation_count;
};

// =============================================================================
// MEMORY POOLS
// =============================================================================

typedef struct {
    void* memory;
    size_t block_size;
    size_t block_count;
    size_t free_count;
    uint8_t* free_list;
    bool initialized;
} MemoryPool;

// =============================================================================
// FUNCTION DECLARATIONS
// =============================================================================

// Global allocator management
MemoryResult memory_init(void);
void memory_shutdown(void);
Allocator* memory_get_default(void);
Allocator* memory_get_system(void);
Allocator* memory_get_frame(void);  // Reset each frame
void memory_set_default(Allocator* allocator);

// Standard allocation functions (use default allocator)
void* mem_alloc(size_t size);
void* mem_alloc_aligned(size_t size, size_t alignment);
void* mem_calloc(size_t count, size_t size);
void* mem_realloc(void* ptr, size_t new_size);
void mem_free(void* ptr);
char* mem_strdup(const char* str);
char* mem_strndup(const char* str, size_t n);

// Tagged allocation for memory tracking
typedef enum {
    MEMORY_TAG_SYSTEM = 0,
    MEMORY_TAG_CORE,
    MEMORY_TAG_UI,
    MEMORY_TAG_LIBRARY,
    MEMORY_TAG_STORAGE,
    MEMORY_TAG_INPUT,
    MEMORY_TAG_RENDERER,
    MEMORY_TAG_UTILS,
    MEMORY_TAG_MAX
} MemoryTag;

void* memory_alloc(size_t size, MemoryTag tag);
void* memory_calloc(size_t count, size_t size, MemoryTag tag);
void* memory_realloc(void* ptr, size_t new_size, MemoryTag tag);
void memory_free(void* ptr, MemoryTag tag);
char* memory_strdup(const char* str, MemoryTag tag);

// Allocator creation
Allocator* allocator_create_linear(size_t size, const char* name);
Allocator* allocator_create_pool(size_t block_size, size_t block_count, const char* name);
Allocator* allocator_create_stack(size_t size, const char* name);
void allocator_destroy(Allocator* allocator);

// Pool allocator
MemoryResult pool_init(MemoryPool* pool, void* memory, size_t block_size, size_t block_count);
void pool_shutdown(MemoryPool* pool);
void* pool_alloc(MemoryPool* pool);
void pool_free(MemoryPool* pool, void* ptr);

// Memory tracking
size_t memory_get_total_allocated(void);
size_t memory_get_peak_allocated(void);
void memory_print_stats(void);
void memory_check_leaks(void);

// PS4-specific: aligned allocation for GPU buffers
void* mem_alloc_gpu(size_t size, size_t alignment);
void mem_free_gpu(void* ptr);

#endif // RAZR_MEMORY_H