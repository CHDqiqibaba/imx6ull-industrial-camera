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
#include "camera_app.h"



void setup_scr_screen_browse(lv_ui *ui)
{
    //Write codes screen_browse
    ui->screen_browse = lv_obj_create(NULL);
    lv_obj_set_size(ui->screen_browse, 1024, 600);
    lv_obj_set_scrollbar_mode(ui->screen_browse, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_browse, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_browse, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_browse_cont_browse
    ui->screen_browse_cont_browse = lv_obj_create(ui->screen_browse);
    lv_obj_set_pos(ui->screen_browse_cont_browse, 0, 0);
    lv_obj_set_size(ui->screen_browse_cont_browse, 1024, 600);
    lv_obj_set_scrollbar_mode(ui->screen_browse_cont_browse, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_browse_cont_browse, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_browse_cont_browse, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_browse_cont_browse, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_browse_cont_browse, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_browse_cont_browse, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_browse_cont_browse, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_browse_cont_browse, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_browse_cont_browse, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_browse_cont_browse, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_browse_cont_browse, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_browse_cont_browse, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_browse_cont_browse, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_browse_cont_browse, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_browse_cont_browse, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_browse_img_browse
    ui->screen_browse_img_browse = lv_image_create(ui->screen_browse_cont_browse);
    lv_obj_set_pos(ui->screen_browse_img_browse, 112, 0);
    lv_obj_set_size(ui->screen_browse_img_browse, 800, 600);
    lv_obj_add_flag(ui->screen_browse_img_browse, LV_OBJ_FLAG_CLICKABLE);
    lv_image_set_pivot(ui->screen_browse_img_browse, 50,50);
    lv_image_set_rotation(ui->screen_browse_img_browse, 0);

    //Write style for screen_browse_img_browse, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_image_recolor_opa(ui->screen_browse_img_browse, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_image_opa(ui->screen_browse_img_browse, 255, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_browse_btn_prev
    ui->screen_browse_btn_prev = lv_button_create(ui->screen_browse_cont_browse);
    lv_obj_set_pos(ui->screen_browse_btn_prev, 5, 250);
    lv_obj_set_size(ui->screen_browse_btn_prev, 100, 100);
    ui->screen_browse_btn_prev_label = lv_label_create(ui->screen_browse_btn_prev);
    lv_label_set_text(ui->screen_browse_btn_prev_label, "" LV_SYMBOL_LEFT "");
    lv_label_set_long_mode(ui->screen_browse_btn_prev_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_browse_btn_prev_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_browse_btn_prev, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_browse_btn_prev_label, LV_PCT(100));

    //Write style for screen_browse_btn_prev, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_browse_btn_prev, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_browse_btn_prev, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_browse_btn_prev, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_browse_btn_prev, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_browse_btn_prev, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_browse_btn_prev, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_browse_btn_prev, lv_color_hex(0xD01FBB), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_browse_btn_prev, &lv_font_SourceHanSerifSC_Regular_96, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_browse_btn_prev, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_browse_btn_prev, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_browse_btn_next
    ui->screen_browse_btn_next = lv_button_create(ui->screen_browse_cont_browse);
    lv_obj_set_pos(ui->screen_browse_btn_next, 918, 250);
    lv_obj_set_size(ui->screen_browse_btn_next, 100, 100);
    ui->screen_browse_btn_next_label = lv_label_create(ui->screen_browse_btn_next);
    lv_label_set_text(ui->screen_browse_btn_next_label, "" LV_SYMBOL_RIGHT "");
    lv_label_set_long_mode(ui->screen_browse_btn_next_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_browse_btn_next_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_browse_btn_next, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_browse_btn_next_label, LV_PCT(100));

    //Write style for screen_browse_btn_next, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_browse_btn_next, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_browse_btn_next, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_browse_btn_next, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_browse_btn_next, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_browse_btn_next, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_browse_btn_next, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_browse_btn_next, lv_color_hex(0xD01FBB), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_browse_btn_next, &lv_font_SourceHanSerifSC_Regular_96, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_browse_btn_next, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_browse_btn_next, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_browse_btn_brow_to_main
    ui->screen_browse_btn_brow_to_main = lv_button_create(ui->screen_browse_cont_browse);
    lv_obj_set_pos(ui->screen_browse_btn_brow_to_main, 918, 400);
    lv_obj_set_size(ui->screen_browse_btn_brow_to_main, 100, 100);
    ui->screen_browse_btn_brow_to_main_label = lv_label_create(ui->screen_browse_btn_brow_to_main);
    lv_label_set_text(ui->screen_browse_btn_brow_to_main_label, "返回主页");
    lv_label_set_long_mode(ui->screen_browse_btn_brow_to_main_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_browse_btn_brow_to_main_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_browse_btn_brow_to_main, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_browse_btn_brow_to_main_label, LV_PCT(100));

    //Write style for screen_browse_btn_brow_to_main, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_browse_btn_brow_to_main, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_browse_btn_brow_to_main, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_browse_btn_brow_to_main, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_browse_btn_brow_to_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_browse_btn_brow_to_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_browse_btn_brow_to_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_browse_btn_brow_to_main, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_browse_btn_brow_to_main, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_browse_btn_brow_to_main, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_browse_btn_brow_to_main, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_browse_btn_brow_to_shot
    ui->screen_browse_btn_brow_to_shot = lv_button_create(ui->screen_browse_cont_browse);
    lv_obj_set_pos(ui->screen_browse_btn_brow_to_shot, 5, 400);
    lv_obj_set_size(ui->screen_browse_btn_brow_to_shot, 100, 100);
    ui->screen_browse_btn_brow_to_shot_label = lv_label_create(ui->screen_browse_btn_brow_to_shot);
    lv_label_set_text(ui->screen_browse_btn_brow_to_shot_label, "返回相机");
    lv_label_set_long_mode(ui->screen_browse_btn_brow_to_shot_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_browse_btn_brow_to_shot_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_browse_btn_brow_to_shot, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_browse_btn_brow_to_shot_label, LV_PCT(100));

    //Write style for screen_browse_btn_brow_to_shot, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_browse_btn_brow_to_shot, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_browse_btn_brow_to_shot, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_browse_btn_brow_to_shot, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_browse_btn_brow_to_shot, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_browse_btn_brow_to_shot, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_browse_btn_brow_to_shot, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_browse_btn_brow_to_shot, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_browse_btn_brow_to_shot, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_browse_btn_brow_to_shot, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_browse_btn_brow_to_shot, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_browse_btn_delete
    ui->screen_browse_btn_delete = lv_button_create(ui->screen_browse_cont_browse);
    lv_obj_set_pos(ui->screen_browse_btn_delete, 5, 100);
    lv_obj_set_size(ui->screen_browse_btn_delete, 100, 100);
    ui->screen_browse_btn_delete_label = lv_label_create(ui->screen_browse_btn_delete);
    lv_label_set_text(ui->screen_browse_btn_delete_label, "删除照片");
    lv_label_set_long_mode(ui->screen_browse_btn_delete_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_browse_btn_delete_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_browse_btn_delete, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_browse_btn_delete_label, LV_PCT(100));

    //Write style for screen_browse_btn_delete, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_browse_btn_delete, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_browse_btn_delete, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_browse_btn_delete, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_browse_btn_delete, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_browse_btn_delete, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_browse_btn_delete, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_browse_btn_delete, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_browse_btn_delete, &lv_font_SourceHanSerifSC_Regular_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_browse_btn_delete, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_browse_btn_delete, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //The custom code of screen_browse.


    //Update current screen layout.
    lv_obj_update_layout(ui->screen_browse);

    //Init events for screen.
    events_init_screen_browse(ui);

    /*
     * Replace the generated album before this screen is first rendered.
     * Waiting for camera_app's periodic state synchronization would expose
     * the generated album for one timer interval and cause a visible jump.
     */
    camera_app_enter_album();
}
