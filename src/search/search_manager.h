/**
 * RAZR Launcher - Search Manager
 */

#ifndef RAZR_SEARCH_MANAGER_H
#define RAZR_SEARCH_MANAGER_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char query[256];
    uint64_t* result_ids;
    size_t result_count;
    size_t max_results;
} SearchQuery;

bool search_manager_init(void);
void search_manager_shutdown(void);
size_t search_execute(const char* query, uint64_t* out_ids, size_t max_results);
void search_add_to_index(uint64_t id, const char* name, const char* description);
void search_remove_from_index(uint64_t id);
void search_clear_index(void);

#ifdef __cplusplus
}
#endif

#endif // RAZR_SEARCH_MANAGER_H