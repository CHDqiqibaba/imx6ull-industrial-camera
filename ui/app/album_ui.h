#ifndef ALBUM_UI_H
#define ALBUM_UI_H

#include <stddef.h>
#include <stdint.h>

#include "gui_guider.h"
#include "photo_store.h"

#ifdef __cplusplus
extern "C" {
#endif

int album_ui_init(lv_ui *ui,
                  uint64_t max_directory_bytes,
                  unsigned int page_items);
void album_ui_deinit(void);
void album_ui_on_album_enter(void);
void album_ui_on_album_leave(void);
void album_ui_refresh(void);
void album_ui_tick(void);
size_t album_ui_photo_count(void);

void album_ui_show_storage_dialog(photo_store_result_t reason,
                                  const photo_store_stats_t *stats);
void album_ui_hide_storage_dialog(void);

#ifdef __cplusplus
}
#endif

#endif
