#ifndef PHOTO_INDEX_H
#define PHOTO_INDEX_H

#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include "photo_store.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char photo_path[PHOTO_STORE_PATH_MAX];
    char thumbnail_path[PHOTO_STORE_PATH_MAX];
    char display_time[32];
    uint64_t photo_size;
    time_t modified_time;
    int thumbnail_exists;
    int selected;
} photo_entry_t;

typedef struct {
    photo_entry_t *items;
    size_t count;
    size_t capacity;
    size_t selected_count;
    unsigned long generation;
} photo_index_t;

void photo_index_init(photo_index_t *index);
void photo_index_deinit(photo_index_t *index);
int photo_index_scan(photo_index_t *index);
size_t photo_index_count(const photo_index_t *index);
const photo_entry_t *photo_index_get(const photo_index_t *index,
                                     size_t position);
photo_entry_t *photo_index_get_mutable(photo_index_t *index,
                                       size_t position);
void photo_index_clear_selection(photo_index_t *index);
void photo_index_select_all(photo_index_t *index, int selected);
int photo_index_toggle_selected(photo_index_t *index, size_t position);
size_t photo_index_selected_count(const photo_index_t *index);
int photo_index_remove_at(photo_index_t *index, size_t position);

#ifdef __cplusplus
}
#endif

#endif
