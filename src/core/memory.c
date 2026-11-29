/**
 * RAZR Launcher - Memory Management Implementation
 */

#include "memory.h"
#include "logger.h"
#include <stdlib.h>
#include <string.h>
#include <stdalign.h>

// =============================================================================
// GLOBAL STATE
// =============================================================================

static Allocator g_system_allocator = {0};
static Allocator g_frame_allocator = {0};
static Allocator* g_default_allocator = NULL;
static bool g_memory_initialized = false;

// =============================================================================
// SYSTEM ALLOCATOR (malloc/free)
// =============================================================================

static void* system_alloc(Allocator* a, size_t size, size_t alignment)
{
    (void)a;
    if (alignment <= alignof(max_align_t)) {
        void* ptr = malloc(size);
        if (ptr) {
            g_system_allocator.total_allocated += size;
            g_system_allocator.allocation_count++;
            if (g_system_allocator.total_allocated > g_system_allocator.peak_allocated) {
                g_system_allocator.peak_allocated = g_system_allocator.total_allocated;
            }
        }
        return ptr;
    }
    // Aligned allocation
    void* ptr = aligned_alloc(alignment, (size + alignment - 1) & ~(alignment - 1));
    if (ptr) {
        g_system_allocator.total_allocated += size;
        g_system_allocator.allocation_count++;
        if (g_system_allocator.total_allocated > g_system_allocator.peak_allocated) {
            g_system_allocator.peak_allocated = g_system_allocator.total_allocated;
        }
    }
    return ptr;
}

static void system_free(Allocator* a, void* ptr)
{
    (void)a;
    if (ptr) {
        free(ptr);
        g_system_allocator.allocation_count--;
    }
}

static void* system_realloc(Allocator* a, void* ptr, size_t new_size, size_t alignment)
{
    (void)a;
    (void)alignment;
    void* new_ptr = realloc(ptr, new_size);
    return new_ptr;
}

static size_t system_get_size(Allocator* a, const void* ptr)
{
    (void)a;
    (void)ptr;
    // Not tracked in standard malloc
    return 0;
}

// =============================================================================
// FRAME ALLOCATOR (Linear, reset each frame)
// =============================================================================

#define FRAME_BUFFER_SIZE (1024 * 1024) // 1MB per frame

static uint8_t g_frame_buffer[FRAME_BUFFER_SIZE];
static size_t g_frame_offset = 0;

static void* frame_alloc(Allocator* a, size_t size, size_t alignment)
{
    (void)a;
    size_t aligned_offset = (g_frame_offset + alignment - 1) & ~(alignment - 1);
    if (aligned_offset + size > FRAME_BUFFER_SIZE) {
        return NULL; // Frame buffer exhausted
    }
    void* ptr = &g_frame_buffer[aligned_offset];
    g_frame_offset = aligned_offset + size;
    g_frame_allocator.total_allocated += size;
    g_frame_allocator.allocation_count++;
    return ptr;
}

static void frame_free(Allocator* a, void* ptr)
{
    (void)a;
    (void)ptr;
    // Frame allocator doesn't support individual frees
}

static void* frame_realloc(Allocator* a, void* ptr, size_t new_size, size_t alignment)
{
    (void)a;
    (void)ptr;
    (void)new_size;
    (void)alignment;
    return NULL; // Not supported
}

static size_t frame_get_size(Allocator* a, const void* ptr)
{
    (void)a;
    (void)ptr;
    return 0;
}

void frame_allocator_reset(void)
{
    g_frame_offset = 0;
    g_frame_allocator.total_allocated = 0;
    g_frame_allocator.allocation_count = 0;
}

// =============================================================================
// POOL ALLOCATOR
// =============================================================================

static void* pool_allocator_alloc(Allocator* a, size_t size, size_t alignment)
{
    (void)alignment;
    MemoryPool* pool = (MemoryPool*)a->user_data;
    if (size > pool->block_size || pool->free_count == 0) {
        return NULL;
    }
    uint8_t* block = pool->memory + (pool->free_list[--pool->free_count] * pool->block_size);
    a->total_allocated += pool->block_size;
    a->allocation_count++;
    return block;
}

static void pool_allocator_free(Allocator* a, void* ptr)
{
    MemoryPool* pool = (MemoryPool*)a->user_data;
    uintptr_t offset = (uintptr_t)ptr - (uintptr_t)pool->memory;
    size_t index = offset / pool->block_size;
    if (index < pool->block_count) {
        pool->free_list[pool->free_count++] = (uint8_t)index;
        a->total_allocated -= pool->block_size;
        a->allocation_count--;
    }
}

static void* pool_allocator_realloc(Allocator* a, void* ptr, size_t new_size, size_t alignment)
{
    (void)a; (void)ptr; (void)new_size; (void)alignment;
    return NULL; // Not supported for pool
}

static size_t pool_allocator_get_size(Allocator* a, const void* ptr)
{
    (void)a; (void)ptr;
    MemoryPool* pool = (MemoryPool*)a->user_data;
    return pool->block_size;
}

// =============================================================================
// PUBLIC FUNCTIONS
// =============================================================================

MemoryResult memory_init(void)
{
    if (g_memory_initialized) {
        return MEMORY_OK;
    }

    // Initialize system allocator
    g_system_allocator.alloc = system_alloc;
    g_system_allocator.free = system_free;
    g_system_allocator.realloc = system_realloc;
    g_system_allocator.get_size = system_get_size;
    g_system_allocator.name = "System";
    g_system_allocator.user_data = NULL;

    // Initialize frame allocator
    g_frame_allocator.alloc = frame_alloc;
    g_frame_allocator.free = frame_free;
    g_frame_allocator.realloc = frame_realloc;
    g_frame_allocator.get_size = frame_get_size;
    g_frame_allocator.name = "Frame";
    g_frame_allocator.user_data = NULL;

    g_default_allocator = &g_system_allocator;
    g_memory_initialized = true;

    LOG_INFO("Memory", "Memory system initialized");
    return MEMORY_OK;
}

void memory_shutdown(void)
{
    if (!g_memory_initialized) return;

    memory_check_leaks();
    memory_print_stats();

    g_default_allocator = NULL;
    g_memory_initialized = false;

    LOG_INFO("Memory", "Memory system shut down");
}

Allocator* memory_get_default(void)
{
    return g_default_allocator;
}

Allocator* memory_get_system(void)
{
    return &g_system_allocator;
}

Allocator* memory_get_frame(void)
{
    return &g_frame_allocator;
}

void memory_set_default(Allocator* allocator)
{
    if (allocator) {
        g_default_allocator = allocator;
    }
}

void* mem_alloc(size_t size)
{
    if (!g_default_allocator || size == 0) return NULL;
    return g_default_allocator->alloc(g_default_allocator, size, alignof(max_align_t));
}

void* mem_alloc_aligned(size_t size, size_t alignment)
{
    if (!g_default_allocator || size == 0) return NULL;
    return g_default_allocator->alloc(g_default_allocator, size, alignment);
}

void* mem_calloc(size_t count, size_t size)
{
    size_t total = count * size;
    void* ptr = mem_alloc(total);
    if (ptr) {
        memset(ptr, 0, total);
    }
    return ptr;
}

void* mem_realloc(void* ptr, size_t new_size)
{
    if (!g_default_allocator) return NULL;
    return g_default_allocator->realloc(g_default_allocator, ptr, new_size, alignof(max_align_t));
}

void mem_free(void* ptr)
{
    if (!g_default_allocator || !ptr) return;
    g_default_allocator->free(g_default_allocator, ptr);
}

char* mem_strdup(const char* str)
{
    if (!str) return NULL;
    size_t len = strlen(str) + 1;
    char* copy = mem_alloc(len);
    if (copy) {
        memcpy(copy, str, len);
    }
    return copy;
}

char* mem_strndup(const char* str, size_t n)
{
    if (!str) return NULL;
    size_t len = strnlen(str, n);
    char* copy = mem_alloc(len + 1);
    if (copy) {
        memcpy(copy, str, len);
        copy[len] = '\0';
    }
    return copy;
}

Allocator* allocator_create_linear(size_t size, const char* name)
{
    (void)size; (void)name;
    // Linear allocator would need a backing buffer
    // Simplified for now
    return NULL;
}

Allocator* allocator_create_pool(size_t block_size, size_t block_count, const char* name)
{
    Allocator* alloc = mem_alloc(sizeof(Allocator));
    MemoryPool* pool = mem_alloc(sizeof(MemoryPool));
    void* memory = mem_alloc_aligned(block_size * block_count, 16);

    if (!alloc || !pool || !memory) {
        mem_free(alloc);
        mem_free(pool);
        mem_free(memory);
        return NULL;
    }

    pool_init(pool, memory, block_size, block_count);

    alloc->alloc = pool_allocator_alloc;
    alloc->free = pool_allocator_free;
    alloc->realloc = pool_allocator_realloc;
    alloc->get_size = pool_allocator_get_size;
    alloc->user_data = pool;
    alloc->name = name ? mem_strdup(name) : "Pool";
    alloc->total_allocated = 0;
    alloc->peak_allocated = 0;
    alloc->allocation_count = 0;

    return alloc;
}

Allocator* allocator_create_stack(size_t size, const char* name)
{
    (void)size; (void)name;
    return NULL; // Not implemented yet
}

void allocator_destroy(Allocator* allocator)
{
    if (!allocator) return;

    MemoryPool* pool = (MemoryPool*)allocator->user_data;
    if (pool) {
        pool_shutdown(pool);
        mem_free(pool->memory);
        mem_free(pool);
    }
    mem_free((void*)allocator->name);
    mem_free(allocator);
}

MemoryResult pool_init(MemoryPool* pool, void* memory, size_t block_size, size_t block_count)
{
    if (!pool || !memory || block_size == 0 || block_count == 0 || block_count > 255) {
        return MEMORY_ERROR;
    }

    pool->memory = memory;
    pool->block_size = block_size;
    pool->block_count = block_count;
    pool->free_count = block_count;
    pool->free_list = mem_alloc(block_count);
    pool->initialized = true;

    if (!pool->free_list) {
        return MEMORY_ERROR_OOM;
    }

    for (size_t i = 0; i < block_count; i++) {
        pool->free_list[i] = (uint8_t)i;
    }

    return MEMORY_OK;
}

void pool_shutdown(MemoryPool* pool)
{
    if (!pool || !pool->initialized) return;
    mem_free(pool->free_list);
    pool->initialized = false;
}

void* pool_alloc(MemoryPool* pool)
{
    if (!pool || !pool->initialized || pool->free_count == 0) {
        return NULL;
    }
    uint8_t index = pool->free_list[--pool->free_count];
    return (uint8_t*)pool->memory + (index * pool->block_size);
}

void pool_free(MemoryPool* pool, void* ptr)
{
    if (!pool || !pool->initialized || !ptr) return;
    uintptr_t offset = (uintptr_t)ptr - (uintptr_t)pool->memory;
    size_t index = offset / pool->block_size;
    if (index < pool->block_count) {
        pool->free_list[pool->free_count++] = (uint8_t)index;
    }
}

size_t memory_get_total_allocated(void)
{
    return g_system_allocator.total_allocated + g_frame_allocator.total_allocated;
}

size_t memory_get_peak_allocated(void)
{
    return g_system_allocator.peak_allocated;
}

void memory_print_stats(void)
{
    LOG_INFO("Memory", "=== Memory Statistics ===");
    LOG_INFO("Memory", "System: %zu bytes allocated, %zu peak, %zu allocations",
             g_system_allocator.total_allocated, g_system_allocator.peak_allocated, g_system_allocator.allocation_count);
    LOG_INFO("Memory", "Frame:  %zu bytes allocated, %zu allocations",
             g_frame_allocator.total_allocated, g_frame_allocator.allocation_count);
    LOG_INFO("Memory", "Total:  %zu bytes", memory_get_total_allocated());
}

void memory_check_leaks(void)
{
    if (g_system_allocator.allocation_count > 0) {
        LOG_WARN("Memory", "Potential memory leaks: %zu allocations not freed", g_system_allocator.allocation_count);
    }
}

// PS4 GPU allocation stubs
void* mem_alloc_gpu(size_t size, size_t alignment)
{
    (void)alignment;
    return mem_alloc_aligned(size, 256); // 256-byte alignment for GPU
}

void mem_free_gpu(void* ptr)
{
    mem_free(ptr);
}

// =============================================================================
// TAGGED ALLOCATION (for memory tracking by subsystem)
// =============================================================================

static size_t g_tag_allocated[MEMORY_TAG_MAX] = {0};

void* memory_alloc(size_t size, MemoryTag tag)
{
    if (tag >= MEMORY_TAG_MAX) tag = MEMORY_TAG_SYSTEM;
    void* ptr = mem_alloc(size);
    if (ptr) {
        g_tag_allocated[tag] += size;
    }
    return ptr;
}

void* memory_calloc(size_t count, size_t size, MemoryTag tag)
{
    if (tag >= MEMORY_TAG_MAX) tag = MEMORY_TAG_SYSTEM;
    void* ptr = mem_calloc(count, size);
    if (ptr) {
        g_tag_allocated[tag] += count * size;
    }
    return ptr;
}

void* memory_realloc(void* ptr, size_t new_size, MemoryTag tag)
{
    if (tag >= MEMORY_TAG_MAX) tag = MEMORY_TAG_SYSTEM;
    // Note: we don't track the old size for simplicity
    return mem_realloc(ptr, new_size);
}

void memory_free(void* ptr, MemoryTag tag)
{
    (void)tag; // We don't track deallocation per tag for simplicity
    mem_free(ptr);
}

char* memory_strdup(const char* str, MemoryTag tag)
{
    if (tag >= MEMORY_TAG_MAX) tag = MEMORY_TAG_SYSTEM;
    char* copy = mem_strdup(str);
    if (copy) {
        g_tag_allocated[tag] += strlen(copy) + 1;
    }
    return copy;
}