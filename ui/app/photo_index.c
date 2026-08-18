#include "photo_index.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#define lstat stat
#endif

static int photo_index_has_bmp_suffix(const char *name)
{
    size_t len;

    if(name == NULL) {
        return 0;
    }
    len = strlen(name);
    if(len < 4U) {
        return 0;
    }
    return strcmp(name + len - 4U, ".bmp") == 0 ||
           strcmp(name + len - 4U, ".BMP") == 0;
}

static int photo_index_reserve(photo_index_t *index, size_t required)
{
    size_t new_capacity;
    photo_entry_t *new_items;

    if(required <= index->capacity) {
        return 0;
    }

    new_capacity = index->capacity == 0U ? 64U : index->capacity;
    while(new_capacity < required) {
        if(new_capacity > SIZE_MAX / 2U) {
            return -1;
        }
        new_capacity *= 2U;
    }

    new_items = realloc(index->items,
                        new_capacity * sizeof(*new_items));
    if(new_items == NULL) {
        return -1;
    }

    index->items = new_items;
    index->capacity = new_capacity;
    return 0;
}

static int photo_index_compare_newest_first(const void *a, const void *b)
{
    const photo_entry_t *pa = a;
    const photo_entry_t *pb = b;
    const char *name_a = strrchr(pa->photo_path, '/');
    const char *name_b = strrchr(pb->photo_path, '/');

    name_a = name_a != NULL ? name_a + 1 : pa->photo_path;
    name_b = name_b != NULL ? name_b + 1 : pb->photo_path;
    return strcmp(name_b, name_a);
}

static void photo_index_format_time(time_t value,
                                    char *text,
                                    size_t text_size)
{
    struct tm tm_value;

#ifdef _WIN32
    localtime_s(&tm_value, &value);
#else
    localtime_r(&value, &tm_value);
#endif
    snprintf(text,
             text_size,
             "%02d-%02d %02d:%02d:%02d",
             tm_value.tm_mon + 1,
             tm_value.tm_mday,
             tm_value.tm_hour,
             tm_value.tm_min,
             tm_value.tm_sec);
}

void photo_index_init(photo_index_t *index)
{
    if(index != NULL) {
        memset(index, 0, sizeof(*index));
    }
}

void photo_index_deinit(photo_index_t *index)
{
    if(index == NULL) {
        return;
    }
    free(index->items);
    memset(index, 0, sizeof(*index));
}

int photo_index_scan(photo_index_t *index)
{
    const char *directory;
    DIR *dir;
    struct dirent *ent;
    size_t count = 0U;

    if(index == NULL) {
        return -1;
    }

    directory = photo_store_directory();
    dir = opendir(directory);
    if(dir == NULL) {
        index->count = 0U;
        index->selected_count = 0U;
        index->generation++;
        return -1;
    }

    while((ent = readdir(dir)) != NULL) {
        photo_entry_t *entry;
        struct stat st;
        int written;

        if(!photo_index_has_bmp_suffix(ent->d_name)) {
            continue;
        }
        if(photo_index_reserve(index, count + 1U) != 0) {
            closedir(dir);
            index->count = count;
            return -1;
        }

        entry = &index->items[count];
        memset(entry, 0, sizeof(*entry));
        written = snprintf(entry->photo_path,
                           sizeof(entry->photo_path),
                           "%s/%s",
                           directory,
                           ent->d_name);
        if(written < 0 || (size_t)written >= sizeof(entry->photo_path) ||
           lstat(entry->photo_path, &st) != 0 ||
           !S_ISREG(st.st_mode)) {
            continue;
        }

        if(photo_store_thumbnail_path(entry->photo_path,
                                      entry->thumbnail_path,
                                      sizeof(entry->thumbnail_path)) != 0) {
            entry->thumbnail_path[0] = '\0';
        }
        entry->thumbnail_exists = entry->thumbnail_path[0] != '\0' &&
                                  stat(entry->thumbnail_path, &st) == 0 &&
                                  S_ISREG(st.st_mode);

        if(lstat(entry->photo_path, &st) == 0) {
            entry->photo_size = st.st_size > 0 ? (uint64_t)st.st_size : 0U;
            entry->modified_time = st.st_mtime;
            photo_index_format_time(entry->modified_time,
                                    entry->display_time,
                                    sizeof(entry->display_time));
        }
        count++;
    }

    closedir(dir);
    index->count = count;
    index->selected_count = 0U;
    index->generation++;
    if(index->count > 1U) {
        qsort(index->items,
              index->count,
              sizeof(index->items[0]),
              photo_index_compare_newest_first);
    }
    return (int)index->count;
}

size_t photo_index_count(const photo_index_t *index)
{
    return index != NULL ? index->count : 0U;
}

const photo_entry_t *photo_index_get(const photo_index_t *index,
                                     size_t position)
{
    if(index == NULL || position >= index->count) {
        return NULL;
    }
    return &index->items[position];
}

photo_entry_t *photo_index_get_mutable(photo_index_t *index,
                                       size_t position)
{
    if(index == NULL || position >= index->count) {
        return NULL;
    }
    return &index->items[position];
}

void photo_index_clear_selection(photo_index_t *index)
{
    if(index == NULL) {
        return;
    }
    for(size_t i = 0U; i < index->count; i++) {
        index->items[i].selected = 0;
    }
    index->selected_count = 0U;
}

void photo_index_select_all(photo_index_t *index, int selected)
{
    if(index == NULL) {
        return;
    }
    for(size_t i = 0U; i < index->count; i++) {
        index->items[i].selected = selected != 0;
    }
    index->selected_count = selected != 0 ? index->count : 0U;
}

int photo_index_toggle_selected(photo_index_t *index, size_t position)
{
    photo_entry_t *entry = photo_index_get_mutable(index, position);

    if(entry == NULL) {
        return -1;
    }
    entry->selected = !entry->selected;
    if(entry->selected) {
        index->selected_count++;
    }
    else if(index->selected_count > 0U) {
        index->selected_count--;
    }
    return entry->selected;
}

size_t photo_index_selected_count(const photo_index_t *index)
{
    return index != NULL ? index->selected_count : 0U;
}

int photo_index_remove_at(photo_index_t *index, size_t position)
{
    if(index == NULL || position >= index->count) {
        return -1;
    }
    if(index->items[position].selected && index->selected_count > 0U) {
        index->selected_count--;
    }
    if(position + 1U < index->count) {
        memmove(&index->items[position],
                &index->items[position + 1U],
                (index->count - position - 1U) * sizeof(index->items[0]));
    }
    index->count--;
    index->generation++;
    return 0;
}
