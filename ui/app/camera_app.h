#ifndef CAMERA_APP_H
#define CAMERA_APP_H

#include <stdbool.h>
#include "gui_guider.h"
#include "app_config.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CAMERA_APP_PREVIEW_W 800
#define CAMERA_APP_PREVIEW_H 600
#define CAMERA_APP_PREVIEW_X 112
#define CAMERA_APP_PREVIEW_Y 0

int camera_app_init(lv_ui *ui);
int camera_app_init_with_config(lv_ui *ui, const app_config_t *cfg);
void camera_app_deinit(void);
void camera_app_status_screen_created(lv_ui *ui);

void camera_app_enter_preview(void);
void camera_app_enter_album(void);
void camera_app_back_to_main(void);
void camera_app_request_capture(void);
void camera_app_toggle_album(void);
void camera_app_show_previous(void);
void camera_app_show_next(void);
void camera_app_delete_current_photo(void);

bool camera_app_is_album_mode(void);

#ifdef __cplusplus
}
#endif

#endif
