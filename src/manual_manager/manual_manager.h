/**
 * RAZR Launcher - Manual Manager
 */

#ifndef RAZR_MANUAL_MANAGER_H
#define RAZR_MANUAL_MANAGER_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char name[256];
    char type[64];
    char category[64];
    char description[1024];
    char title_id[32];
    char icon_path[512];
    char cover_path[512];
    char launch_path[512];
    bool is_favorite;
} ManualEntry;

bool manual_manager_init(void);
void manual_manager_shutdown(void);
bool manual_manager_add_entry(const ManualEntry* entry);
bool manual_manager_remove_entry(uint64_t id);
bool manual_manager_update_entry(uint64_t id, const ManualEntry* entry);
ManualEntry* manual_manager_get_entry(uint64_t id);
size_t manual_manager_get_all(ManualEntry** out_entries, size_t max_entries);

#ifdef __cplusplus
}
#endif

#endif // RAZR_MANUAL_MANAGER_H