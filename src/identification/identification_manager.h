/**
 * RAZR Launcher - Identification Manager
 */

#ifndef RAZR_IDENTIFICATION_MANAGER_H
#define RAZR_IDENTIFICATION_MANAGER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char title_id[32];
    char name[256];
    char version[32];
    char category[64];
    char icon_path[512];
    char content_path[512];
} IdentifiedTitle;

bool identification_manager_init(void);
void identification_manager_shutdown(void);
int identification_scan_titles(IdentifiedTitle** out_titles, int max_titles);
bool identification_extract_metadata(const char* path, IdentifiedTitle* title);

#ifdef __cplusplus
}
#endif

#endif // RAZR_IDENTIFICATION_MANAGER_H