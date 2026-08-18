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



void setup_scr_screen_status(lv_ui *ui)
{
    //Write codes screen_status
    ui->screen_status = lv_obj_create(NULL);
    lv_obj_set_size(ui->screen_status, 1024, 600);
    lv_obj_set_scrollbar_mode(ui->screen_status, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_status, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_cont_status
    ui->screen_status_cont_status = lv_obj_create(ui->screen_status);
    lv_obj_set_pos(ui->screen_status_cont_status, 0, -1);
    lv_obj_set_size(ui->screen_status_cont_status, 1024, 600);
    lv_obj_set_scrollbar_mode(ui->screen_status_cont_status, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_status_cont_status, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_cont_status, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_status_cont_status, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_status_cont_status, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_btn_back
    ui->screen_status_screen_status_btn_back = lv_button_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_btn_back, 874, 12);
    lv_obj_set_size(ui->screen_status_screen_status_btn_back, 130, 48);
    ui->screen_status_screen_status_btn_back_label = lv_label_create(ui->screen_status_screen_status_btn_back);
    lv_label_set_text(ui->screen_status_screen_status_btn_back_label, "返回主页");
    lv_label_set_long_mode(ui->screen_status_screen_status_btn_back_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_status_screen_status_btn_back_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_status_screen_status_btn_back, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_status_screen_status_btn_back_label, LV_PCT(100));

    //Write style for screen_status_screen_status_btn_back, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_btn_back, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_status_screen_status_btn_back, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_status_screen_status_btn_back, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_status_screen_status_btn_back, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_btn_back, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_btn_back, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_btn_back, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_btn_back, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_btn_back, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_btn_back, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_title
    ui->screen_status_screen_status_label_title = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_title, 30, 16);
    lv_obj_set_size(ui->screen_status_screen_status_label_title, 760, 36);
    lv_label_set_text(ui->screen_status_screen_status_label_title, "相机状态");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_title, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_title, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_title, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_title, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_title, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_title, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_device_name
    ui->screen_status_screen_status_label_device_name = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_device_name, 30, 72);
    lv_obj_set_size(ui->screen_status_screen_status_label_device_name, 130, 30);
    lv_label_set_text(ui->screen_status_screen_status_label_device_name, "设备节点:");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_device_name, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_device_name, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_device_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_device_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_device_name, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_device_name, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_device_name, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_device_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_device_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_device_name, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_device_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_device_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_device_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_device_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_device_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_device_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_device_value
    ui->screen_status_screen_status_label_device_value = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_device_value, 175, 72);
    lv_obj_set_size(ui->screen_status_screen_status_label_device_value, 790, 30);
    lv_label_set_text(ui->screen_status_screen_status_label_device_value, "--");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_device_value, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_device_value, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_device_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_device_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_device_value, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_device_value, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_device_value, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_device_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_device_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_device_value, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_device_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_device_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_device_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_device_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_device_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_device_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_format_value
    ui->screen_status_screen_status_label_format_value = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_format_value, 175, 112);
    lv_obj_set_size(ui->screen_status_screen_status_label_format_value, 790, 30);
    lv_label_set_text(ui->screen_status_screen_status_label_format_value, "--");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_format_value, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_format_value, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_format_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_format_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_format_value, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_format_value, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_format_value, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_format_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_format_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_format_value, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_format_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_format_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_format_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_format_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_format_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_format_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_format_name
    ui->screen_status_screen_status_label_format_name = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_format_name, 30, 112);
    lv_obj_set_size(ui->screen_status_screen_status_label_format_name, 130, 30);
    lv_label_set_text(ui->screen_status_screen_status_label_format_name, "输入输出:");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_format_name, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_format_name, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_format_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_format_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_format_name, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_format_name, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_format_name, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_format_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_format_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_format_name, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_format_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_format_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_format_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_format_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_format_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_format_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_size_value
    ui->screen_status_screen_status_label_size_value = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_size_value, 175, 152);
    lv_obj_set_size(ui->screen_status_screen_status_label_size_value, 790, 30);
    lv_label_set_text(ui->screen_status_screen_status_label_size_value, "--");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_size_value, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_size_value, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_size_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_size_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_size_value, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_size_value, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_size_value, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_size_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_size_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_size_value, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_size_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_size_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_size_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_size_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_size_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_size_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_size_name
    ui->screen_status_screen_status_label_size_name = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_size_name, 30, 152);
    lv_obj_set_size(ui->screen_status_screen_status_label_size_name, 130, 30);
    lv_label_set_text(ui->screen_status_screen_status_label_size_name, "分辨率:");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_size_name, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_size_name, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_size_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_size_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_size_name, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_size_name, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_size_name, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_size_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_size_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_size_name, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_size_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_size_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_size_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_size_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_size_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_size_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_fps_value
    ui->screen_status_screen_status_label_fps_value = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_fps_value, 175, 192);
    lv_obj_set_size(ui->screen_status_screen_status_label_fps_value, 790, 30);
    lv_label_set_text(ui->screen_status_screen_status_label_fps_value, "--");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_fps_value, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_fps_value, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_fps_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_fps_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_fps_value, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_fps_value, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_fps_value, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_fps_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_fps_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_fps_value, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_fps_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_fps_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_fps_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_fps_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_fps_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_fps_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_fps_name
    ui->screen_status_screen_status_label_fps_name = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_fps_name, 30, 192);
    lv_obj_set_size(ui->screen_status_screen_status_label_fps_name, 130, 30);
    lv_label_set_text(ui->screen_status_screen_status_label_fps_name, "采集帧率:");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_fps_name, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_fps_name, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_fps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_fps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_fps_name, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_fps_name, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_fps_name, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_fps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_fps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_fps_name, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_fps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_fps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_fps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_fps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_fps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_fps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_fps_valu
    ui->screen_status_screen_status_label_fps_valu = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_fps_valu, 175, 232);
    lv_obj_set_size(ui->screen_status_screen_status_label_fps_valu, 790, 30);
    lv_label_set_text(ui->screen_status_screen_status_label_fps_valu, "--");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_fps_valu, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_fps_valu, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_fps_valu, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_fps_valu, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_fps_valu, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_fps_valu, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_fps_valu, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_fps_valu, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_fps_valu, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_fps_valu, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_fps_valu, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_fps_valu, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_fps_valu, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_fps_valu, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_fps_valu, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_fps_valu, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_labelfps_name
    ui->screen_status_screen_status_labelfps_name = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_labelfps_name, 30, 232);
    lv_obj_set_size(ui->screen_status_screen_status_labelfps_name, 130, 30);
    lv_label_set_text(ui->screen_status_screen_status_labelfps_name, "显示帧率:");
    lv_label_set_long_mode(ui->screen_status_screen_status_labelfps_name, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_labelfps_name, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_labelfps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_labelfps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_labelfps_name, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_labelfps_name, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_labelfps_name, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_labelfps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_labelfps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_labelfps_name, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_labelfps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_labelfps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_labelfps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_labelfps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_labelfps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_labelfps_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_drop_value
    ui->screen_status_screen_status_label_drop_value = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_drop_value, 175, 272);
    lv_obj_set_size(ui->screen_status_screen_status_label_drop_value, 800, 48);
    lv_label_set_text(ui->screen_status_screen_status_label_drop_value, "...");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_drop_value, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_drop_value, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_drop_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_drop_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_drop_value, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_drop_value, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_drop_value, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_drop_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_drop_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_drop_value, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_drop_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_drop_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_drop_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_drop_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_drop_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_drop_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_drop_name
    ui->screen_status_screen_status_label_drop_name = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_drop_name, 30, 272);
    lv_obj_set_size(ui->screen_status_screen_status_label_drop_name, 130, 30);
    lv_label_set_text(ui->screen_status_screen_status_label_drop_name, "恢复统计:");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_drop_name, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_drop_name, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_drop_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_drop_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_drop_name, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_drop_name, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_drop_name, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_drop_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_drop_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_drop_name, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_drop_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_drop_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_drop_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_drop_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_drop_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_drop_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_error_value
    ui->screen_status_screen_status_label_error_value = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_error_value, 175, 332);
    lv_obj_set_size(ui->screen_status_screen_status_label_error_value, 800, 248);
    lv_label_set_text(ui->screen_status_screen_status_label_error_value, "...");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_error_value, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_error_value, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_error_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_error_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_error_value, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_error_value, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_error_value, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_error_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_error_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_error_value, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_error_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_error_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_error_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_error_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_error_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_error_value, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_status_screen_status_label_error_name
    ui->screen_status_screen_status_label_error_name = lv_label_create(ui->screen_status_cont_status);
    lv_obj_set_pos(ui->screen_status_screen_status_label_error_name, 30, 332);
    lv_obj_set_size(ui->screen_status_screen_status_label_error_name, 130, 30);
    lv_label_set_text(ui->screen_status_screen_status_label_error_name, "详细信息:");
    lv_label_set_long_mode(ui->screen_status_screen_status_label_error_name, LV_LABEL_LONG_WRAP);

    //Write style for screen_status_screen_status_label_error_name, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_status_screen_status_label_error_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_status_screen_status_label_error_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_status_screen_status_label_error_name, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_status_screen_status_label_error_name, &lv_font_camera_status_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_status_screen_status_label_error_name, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_status_screen_status_label_error_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_status_screen_status_label_error_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_status_screen_status_label_error_name, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_status_screen_status_label_error_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_status_screen_status_label_error_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_status_screen_status_label_error_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_status_screen_status_label_error_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_status_screen_status_label_error_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_status_screen_status_label_error_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //The custom code of screen_status.
    camera_app_status_screen_created(ui);

    //Update current screen layout.
    lv_obj_update_layout(ui->screen_status);

    //Init events for screen.
    events_init_screen_status(ui);
}
