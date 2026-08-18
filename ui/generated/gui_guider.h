/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#ifndef GUI_GUIDER_H
#define GUI_GUIDER_H
#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"


typedef struct
{
  
	lv_obj_t *screen_main;
	bool screen_main_del;
	lv_obj_t *screen_main_cont_main;
	lv_obj_t *screen_main_btn_to_cam;
	lv_obj_t *screen_main_btn_to_cam_label;
	lv_obj_t *screen_main_btn_to_brow;
	lv_obj_t *screen_main_btn_to_brow_label;
	lv_obj_t *screen_main_btn_to_status;
	lv_obj_t *screen_main_btn_to_status_label;
	lv_obj_t *screen_preview;
	bool screen_preview_del;
	lv_obj_t *screen_preview_cont_preview;
	lv_obj_t *screen_preview_img_preview;
	lv_obj_t *screen_preview_btn_album;
	lv_obj_t *screen_preview_btn_album_label;
	lv_obj_t *screen_preview_btn_capture;
	lv_obj_t *screen_preview_btn_capture_label;
	lv_obj_t *screen_preview_btn_pre_to_main;
	lv_obj_t *screen_preview_btn_pre_to_main_label;
	lv_obj_t *screen_preview_label_save_ok;
	lv_obj_t *screen_browse;
	bool screen_browse_del;
	lv_obj_t *screen_browse_cont_browse;
	lv_obj_t *screen_browse_img_browse;
	lv_obj_t *screen_browse_btn_prev;
	lv_obj_t *screen_browse_btn_prev_label;
	lv_obj_t *screen_browse_btn_next;
	lv_obj_t *screen_browse_btn_next_label;
	lv_obj_t *screen_browse_btn_brow_to_main;
	lv_obj_t *screen_browse_btn_brow_to_main_label;
	lv_obj_t *screen_browse_btn_brow_to_shot;
	lv_obj_t *screen_browse_btn_brow_to_shot_label;
	lv_obj_t *screen_browse_btn_delete;
	lv_obj_t *screen_browse_btn_delete_label;
	lv_obj_t *screen_status;
	bool screen_status_del;
	lv_obj_t *screen_status_cont_status;
	lv_obj_t *screen_status_screen_status_btn_back;
	lv_obj_t *screen_status_screen_status_btn_back_label;
	lv_obj_t *screen_status_screen_status_label_title;
	lv_obj_t *screen_status_screen_status_label_device_name;
	lv_obj_t *screen_status_screen_status_label_device_value;
	lv_obj_t *screen_status_screen_status_label_format_value;
	lv_obj_t *screen_status_screen_status_label_format_name;
	lv_obj_t *screen_status_screen_status_label_size_value;
	lv_obj_t *screen_status_screen_status_label_size_name;
	lv_obj_t *screen_status_screen_status_label_fps_value;
	lv_obj_t *screen_status_screen_status_label_fps_name;
	lv_obj_t *screen_status_screen_status_label_fps_valu;
	lv_obj_t *screen_status_screen_status_labelfps_name;
	lv_obj_t *screen_status_screen_status_label_drop_value;
	lv_obj_t *screen_status_screen_status_label_drop_name;
	lv_obj_t *screen_status_screen_status_label_error_value;
	lv_obj_t *screen_status_screen_status_label_error_name;
}lv_ui;

typedef void (*ui_setup_scr_t)(lv_ui * ui);

void ui_init_style(lv_style_t * style);

void ui_load_scr_animation(lv_ui *ui, lv_obj_t ** new_scr, bool new_scr_del, bool * old_scr_del, ui_setup_scr_t setup_scr,
                           lv_screen_load_anim_t anim_type, uint32_t time, uint32_t delay, bool is_clean, bool auto_del);

void ui_animation(void * var, uint32_t duration, int32_t delay, int32_t start_value, int32_t end_value, lv_anim_path_cb_t path_cb,
                  uint32_t repeat_cnt, uint32_t repeat_delay, uint32_t playback_time, uint32_t playback_delay,
                  lv_anim_exec_xcb_t exec_cb, lv_anim_start_cb_t start_cb, lv_anim_completed_cb_t ready_cb, lv_anim_deleted_cb_t deleted_cb);


void init_scr_del_flag(lv_ui *ui);

void setup_bottom_layer(void);

void setup_ui(lv_ui *ui);

void video_play(lv_ui *ui);

void init_keyboard(lv_ui *ui);

extern lv_ui guider_ui;


void setup_scr_screen_main(lv_ui *ui);
void setup_scr_screen_preview(lv_ui *ui);
void setup_scr_screen_browse(lv_ui *ui);
void setup_scr_screen_status(lv_ui *ui);

LV_IMAGE_DECLARE(_3_RGB888_1024x600);

LV_IMAGE_DECLARE(_2_RGB888_100x100);

LV_IMAGE_DECLARE(_1_RGB888_100x100);

LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_32)
LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_18)
LV_FONT_DECLARE(lv_font_montserratMedium_16)
LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_16)
LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_96)
LV_FONT_DECLARE(lv_font_camera_status_18)


#ifdef __cplusplus
}
#endif
#endif
