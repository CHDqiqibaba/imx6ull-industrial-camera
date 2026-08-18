/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#include "events_init.h"
#include <stdio.h>
#include "lvgl.h"

#if LV_USE_GUIDER_SIMULATOR && LV_USE_FREEMASTER
#include "freemaster_client.h"
#endif


static void screen_main_btn_to_cam_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_preview, guider_ui.screen_preview_del, &guider_ui.screen_main_del, setup_scr_screen_preview, LV_SCR_LOAD_ANIM_NONE, 0, 0, true, true);
        break;
    }
    default:
        break;
    }
}

static void screen_main_btn_to_brow_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_browse, guider_ui.screen_browse_del, &guider_ui.screen_main_del, setup_scr_screen_browse, LV_SCR_LOAD_ANIM_NONE, 0, 0, true, true);
        break;
    }
    default:
        break;
    }
}

static void screen_main_btn_to_status_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_status, guider_ui.screen_status_del, &guider_ui.screen_main_del, setup_scr_screen_status, LV_SCR_LOAD_ANIM_NONE, 0, 0, true, true);
        break;
    }
    default:
        break;
    }
}

void events_init_screen_main (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_main_btn_to_cam, screen_main_btn_to_cam_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_main_btn_to_brow, screen_main_btn_to_brow_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_main_btn_to_status, screen_main_btn_to_status_event_handler, LV_EVENT_ALL, ui);
}

static void screen_preview_btn_album_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_browse, guider_ui.screen_browse_del, &guider_ui.screen_preview_del, setup_scr_screen_browse, LV_SCR_LOAD_ANIM_FADE_ON, 0, 0, true, true);
        break;
    }
    default:
        break;
    }
}

static void screen_preview_btn_capture_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        //camera_app_capture();
        break;
    }
    default:
        break;
    }
}

static void screen_preview_btn_pre_to_main_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_main, guider_ui.screen_main_del, &guider_ui.screen_preview_del, setup_scr_screen_main, LV_SCR_LOAD_ANIM_NONE, 0, 0, true, true);
        break;
    }
    default:
        break;
    }
}

void events_init_screen_preview (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_preview_btn_album, screen_preview_btn_album_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_preview_btn_capture, screen_preview_btn_capture_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_preview_btn_pre_to_main, screen_preview_btn_pre_to_main_event_handler, LV_EVENT_ALL, ui);
}

static void screen_browse_btn_prev_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        //camera_app_album_prev()
        break;
    }
    default:
        break;
    }
}

static void screen_browse_btn_next_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        //camera_app_album_next()
        break;
    }
    default:
        break;
    }
}

static void screen_browse_btn_brow_to_main_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_main, guider_ui.screen_main_del, &guider_ui.screen_browse_del, setup_scr_screen_main, LV_SCR_LOAD_ANIM_NONE, 0, 0, true, true);
        break;
    }
    default:
        break;
    }
}

static void screen_browse_btn_brow_to_shot_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_preview, guider_ui.screen_preview_del, &guider_ui.screen_browse_del, setup_scr_screen_preview, LV_SCR_LOAD_ANIM_NONE, 0, 0, true, true);
        break;
    }
    default:
        break;
    }
}

static void screen_browse_btn_delete_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        // camera_delete();
        break;
    }
    default:
        break;
    }
}

void events_init_screen_browse (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_browse_btn_prev, screen_browse_btn_prev_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_browse_btn_next, screen_browse_btn_next_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_browse_btn_brow_to_main, screen_browse_btn_brow_to_main_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_browse_btn_brow_to_shot, screen_browse_btn_brow_to_shot_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_browse_btn_delete, screen_browse_btn_delete_event_handler, LV_EVENT_ALL, ui);
}

static void screen_status_screen_status_btn_back_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_main, guider_ui.screen_main_del, &guider_ui.screen_status_del, setup_scr_screen_main, LV_SCR_LOAD_ANIM_NONE, 0, 0, true, true);
        break;
    }
    default:
        break;
    }
}

void events_init_screen_status (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_status_screen_status_btn_back, screen_status_screen_status_btn_back_event_handler, LV_EVENT_ALL, ui);
}


void events_init(lv_ui *ui)
{

}
