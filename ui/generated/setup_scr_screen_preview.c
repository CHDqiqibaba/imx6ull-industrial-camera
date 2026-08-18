/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#include "lvgl.h"
#include <stdio.h>
#include "gui_guider.h"
#include "events_init.h"
#include "widgets_init.h"
#include "custom.h"



void setup_scr_screen_preview(lv_ui *ui)
{
    //Write codes screen_preview
    ui->screen_preview = lv_obj_create(NULL);
    lv_obj_set_size(ui->screen_preview, 1024, 600);
    lv_obj_set_scrollbar_mode(ui->screen_preview, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_preview, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_preview, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_preview_cont_preview
    ui->screen_preview_cont_preview = lv_obj_create(ui->screen_preview);
    lv_obj_set_pos(ui->screen_preview_cont_preview, 0, 0);
    lv_obj_set_size(ui->screen_preview_cont_preview, 1024, 600);
    lv_obj_set_scrollbar_mode(ui->screen_preview_cont_preview, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_preview_cont_preview, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_preview_cont_preview, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_preview_cont_preview, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_preview_cont_preview, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_preview_cont_preview, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_preview_cont_preview, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_preview_cont_preview, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_preview_cont_preview, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_preview_cont_preview, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_preview_cont_preview, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_preview_cont_preview, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_preview_img_preview
    ui->screen_preview_img_preview = lv_image_create(ui->screen_preview_cont_preview);
    lv_obj_set_pos(ui->screen_preview_img_preview, 112, 0);
    lv_obj_set_size(ui->screen_preview_img_preview, 800, 600);
    lv_obj_add_flag(ui->screen_preview_img_preview, LV_OBJ_FLAG_CLICKABLE);
    lv_image_set_pivot(ui->screen_preview_img_preview, 50,50);
    lv_image_set_rotation(ui->screen_preview_img_preview, 0);

    //Write style for screen_preview_img_preview, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_image_recolor_opa(ui->screen_preview_img_preview, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_image_opa(ui->screen_preview_img_preview, 255, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_preview_btn_album
    ui->screen_preview_btn_album = lv_button_create(ui->screen_preview_cont_preview);
    lv_obj_set_pos(ui->screen_preview_btn_album, 6, 250);
    lv_obj_set_size(ui->screen_preview_btn_album, 100, 100);
    ui->screen_preview_btn_album_label = lv_label_create(ui->screen_preview_btn_album);
    lv_label_set_text(ui->screen_preview_btn_album_label, "");
    lv_label_set_long_mode(ui->screen_preview_btn_album_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_preview_btn_album_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_preview_btn_album, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_preview_btn_album_label, LV_PCT(100));

    //Write style for screen_preview_btn_album, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_preview_btn_album, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_preview_btn_album, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_preview_btn_album, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_preview_btn_album, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_preview_btn_album, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_preview_btn_album, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_image_src(ui->screen_preview_btn_album, &_2_RGB888_100x100, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_image_opa(ui->screen_preview_btn_album, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_image_recolor_opa(ui->screen_preview_btn_album, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_preview_btn_album, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_preview_btn_album, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_preview_btn_album, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_preview_btn_album, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_preview_btn_capture
    ui->screen_preview_btn_capture = lv_button_create(ui->screen_preview_cont_preview);
    lv_obj_set_pos(ui->screen_preview_btn_capture, 919, 249);
    lv_obj_set_size(ui->screen_preview_btn_capture, 100, 100);
    ui->screen_preview_btn_capture_label = lv_label_create(ui->screen_preview_btn_capture);
    lv_label_set_text(ui->screen_preview_btn_capture_label, "");
    lv_label_set_long_mode(ui->screen_preview_btn_capture_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_preview_btn_capture_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_preview_btn_capture, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_preview_btn_capture_label, LV_PCT(100));

    //Write style for screen_preview_btn_capture, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_preview_btn_capture, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_preview_btn_capture, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_preview_btn_capture, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_preview_btn_capture, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_preview_btn_capture, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_preview_btn_capture, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_image_src(ui->screen_preview_btn_capture, &_1_RGB888_100x100, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_image_opa(ui->screen_preview_btn_capture, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_image_recolor_opa(ui->screen_preview_btn_capture, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_preview_btn_capture, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_preview_btn_capture, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_preview_btn_capture, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_preview_btn_capture, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_preview_btn_pre_to_main
    ui->screen_preview_btn_pre_to_main = lv_button_create(ui->screen_preview_cont_preview);
    lv_obj_set_pos(ui->screen_preview_btn_pre_to_main, 918, 400);
    lv_obj_set_size(ui->screen_preview_btn_pre_to_main, 100, 100);
    ui->screen_preview_btn_pre_to_main_label = lv_label_create(ui->screen_preview_btn_pre_to_main);
    lv_label_set_text(ui->screen_preview_btn_pre_to_main_label, "返回主页");
    lv_label_set_long_mode(ui->screen_preview_btn_pre_to_main_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_preview_btn_pre_to_main_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_preview_btn_pre_to_main, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_preview_btn_pre_to_main_label, LV_PCT(100));

    //Write style for screen_preview_btn_pre_to_main, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_preview_btn_pre_to_main, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_preview_btn_pre_to_main, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_preview_btn_pre_to_main, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_preview_btn_pre_to_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_preview_btn_pre_to_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_preview_btn_pre_to_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_preview_btn_pre_to_main, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_preview_btn_pre_to_main, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_preview_btn_pre_to_main, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_preview_btn_pre_to_main, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_preview_label_save_ok
    ui->screen_preview_label_save_ok = lv_label_create(ui->screen_preview_cont_preview);
    lv_obj_set_pos(ui->screen_preview_label_save_ok, 462, 20);
    lv_obj_set_size(ui->screen_preview_label_save_ok, 100, 30);
    lv_label_set_text(ui->screen_preview_label_save_ok, "保存成功");
    lv_label_set_long_mode(ui->screen_preview_label_save_ok, LV_LABEL_LONG_WRAP);

    //Write style for screen_preview_label_save_ok, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_preview_label_save_ok, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_preview_label_save_ok, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_preview_label_save_ok, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_preview_label_save_ok, &lv_font_SourceHanSerifSC_Regular_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_preview_label_save_ok, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_preview_label_save_ok, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_preview_label_save_ok, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_preview_label_save_ok, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_preview_label_save_ok, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_preview_label_save_ok, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_preview_label_save_ok, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_preview_label_save_ok, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_preview_label_save_ok, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_preview_label_save_ok, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //The custom code of screen_preview.


    //Update current screen layout.
    lv_obj_update_layout(ui->screen_preview);

    //Init events for screen.
    events_init_screen_preview(ui);
}
