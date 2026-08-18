#include "album_ui.h"

#include <stdio.h>
#include <string.h>

#include "photo_index.h"
#include "photo_save_thread.h"

LV_FONT_DECLARE(lv_font_album_18);

#define ALBUM_CARD_COUNT 8U
#define ALBUM_CARD_W 232
#define ALBUM_CARD_H 196
#define ALBUM_THUMB_W 220
#define ALBUM_THUMB_H 165
#define ALBUM_LVGL_PATH_MAX (PHOTO_STORE_PATH_MAX + 4)

typedef struct {
    lv_obj_t *button;
    lv_obj_t *image;
    lv_obj_t *placeholder;
    lv_obj_t *time_label;
    lv_obj_t *select_mark;
    size_t index_position;
    char source_path[ALBUM_LVGL_PATH_MAX];
} album_card_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *root;
    lv_obj_t *count_label;
    lv_obj_t *manage_button_label;
    lv_obj_t *storage_label;
    lv_obj_t *storage_free_label;
    lv_obj_t *storage_warning_label;
    lv_obj_t *storage_bar;
    lv_obj_t *grid;
    lv_obj_t *empty_label;
    lv_obj_t *normal_toolbar;
    lv_obj_t *manage_toolbar;
    lv_obj_t *range_label;
    lv_obj_t *page_prev_button;
    lv_obj_t *page_next_button;
    lv_obj_t *selected_label;
    lv_obj_t *delete_selected_button;
    lv_obj_t *viewer;
    lv_obj_t *viewer_image;
    lv_obj_t *viewer_index_label;
    lv_obj_t *viewer_time_label;
    lv_obj_t *delete_mask;
    lv_obj_t *delete_message;
    lv_obj_t *preview_storage_mask;
    lv_obj_t *preview_storage_message;
    char viewer_source_path[ALBUM_LVGL_PATH_MAX];
    album_card_t cards[ALBUM_CARD_COUNT];
} album_widgets_t;

static lv_ui *s_ui;
static album_widgets_t s_widgets;
static photo_index_t s_index;
static uint64_t s_max_directory_bytes;
static size_t s_page;
static size_t s_page_items = ALBUM_CARD_COUNT;
static size_t s_viewer_index;
static size_t s_rebuild_cursor;
static int s_manage_mode;
static int s_delete_mode;
static unsigned long s_last_thumbnail_rebuilt_count;
static unsigned long s_last_thumbnail_failed_count;

static void album_ui_refresh_cards(void);

static int album_ui_valid(lv_obj_t *obj)
{
    return obj != NULL && lv_obj_is_valid(obj);
}

static lv_obj_t *album_ui_create_label(lv_obj_t *parent,
                                       const char *text,
                                       int x,
                                       int y,
                                       int width,
                                       int height,
                                       const lv_font_t *font,
                                       lv_color_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_size(label, width, height);
    lv_label_set_text(label, text);
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
    return label;
}

static lv_obj_t *album_ui_create_button(lv_obj_t *parent,
                                        const char *text,
                                        int x,
                                        int y,
                                        int width,
                                        int height,
                                        lv_color_t color,
                                        lv_event_cb_t callback)
{
    lv_obj_t *button = lv_button_create(parent);
    lv_obj_t *label;

    lv_obj_set_pos(button, x, y);
    lv_obj_set_size(button, width, height);
    lv_obj_set_style_bg_color(button, color, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(button, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(button, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_all(button, 0, LV_PART_MAIN);
    if(callback != NULL) {
        lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, NULL);
    }

    label = lv_label_create(button);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label,
                               &lv_font_album_18,
                               LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN);
    lv_obj_center(label);
    return button;
}

static lv_obj_t *album_ui_create_symbol_button(lv_obj_t *parent,
                                                const char *symbol,
                                                int x,
                                                int y,
                                                int width,
                                                int height,
                                                lv_color_t color,
                                                lv_event_cb_t callback)
{
    lv_obj_t *button = album_ui_create_button(parent,
                                               symbol,
                                               x,
                                               y,
                                               width,
                                               height,
                                               color,
                                               callback);
    lv_obj_t *label = lv_obj_get_child(button, 0);

    if(label != NULL) {
        lv_obj_set_style_text_font(label, LV_FONT_DEFAULT, LV_PART_MAIN);
    }
    return button;
}

static void album_ui_navigate_preview(void)
{
    if(s_ui == NULL) {
        return;
    }
    ui_load_scr_animation(s_ui,
                          &s_ui->screen_preview,
                          s_ui->screen_preview_del,
                          &s_ui->screen_browse_del,
                          setup_scr_screen_preview,
                          LV_SCR_LOAD_ANIM_NONE,
                          0,
                          0,
                          true,
                          true);
}

static void album_ui_navigate_main(void)
{
    if(s_ui == NULL) {
        return;
    }
    ui_load_scr_animation(s_ui,
                          &s_ui->screen_main,
                          s_ui->screen_main_del,
                          &s_ui->screen_browse_del,
                          setup_scr_screen_main,
                          LV_SCR_LOAD_ANIM_NONE,
                          0,
                          0,
                          true,
                          true);
}

static void album_ui_navigate_album_from_preview(void)
{
    if(s_ui == NULL) {
        return;
    }
    ui_load_scr_animation(s_ui,
                          &s_ui->screen_browse,
                          s_ui->screen_browse_del,
                          &s_ui->screen_preview_del,
                          setup_scr_screen_browse,
                          LV_SCR_LOAD_ANIM_FADE_ON,
                          0,
                          0,
                          true,
                          true);
}

static void album_ui_back_camera_cb(lv_event_t *event)
{
    (void)event;
    album_ui_navigate_preview();
}

static void album_ui_home_cb(lv_event_t *event)
{
    (void)event;
    album_ui_navigate_main();
}

static void album_ui_refresh_cb(lv_event_t *event)
{
    (void)event;
    album_ui_refresh();
}

static void album_ui_page_prev_cb(lv_event_t *event)
{
    (void)event;
    if(s_page > 0U) {
        s_page--;
        s_rebuild_cursor = s_page * s_page_items;
        album_ui_refresh_cards();
    }
}

static void album_ui_page_next_cb(lv_event_t *event)
{
    size_t page_count;
    (void)event;

    page_count = (s_index.count + s_page_items - 1U) / s_page_items;
    if(s_page + 1U < page_count) {
        s_page++;
        s_rebuild_cursor = s_page * s_page_items;
        album_ui_refresh_cards();
    }
}

static void album_ui_leave_manage(void)
{
    s_manage_mode = 0;
    photo_index_clear_selection(&s_index);
    if(album_ui_valid(s_widgets.normal_toolbar)) {
        lv_obj_clear_flag(s_widgets.normal_toolbar, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_widgets.manage_toolbar, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(s_widgets.manage_button_label, "管理");
    }
    album_ui_refresh_cards();
}

static void album_ui_manage_cb(lv_event_t *event)
{
    (void)event;
    if(s_manage_mode) {
        album_ui_leave_manage();
    }
    else {
        s_manage_mode = 1;
        lv_obj_add_flag(s_widgets.normal_toolbar, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(s_widgets.manage_toolbar, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(s_widgets.manage_button_label, "取消");
        album_ui_refresh_cards();
    }
}

static void album_ui_cancel_manage_cb(lv_event_t *event)
{
    (void)event;
    album_ui_leave_manage();
}

static void album_ui_select_all_cb(lv_event_t *event)
{
    (void)event;
    photo_index_select_all(&s_index,
                           s_index.selected_count != s_index.count);
    album_ui_refresh_cards();
}

static void album_ui_show_delete_dialog(int mode)
{
    char text[128];

    s_delete_mode = mode;
    if(mode == 2) {
        snprintf(text,
                 sizeof(text),
                 "确定删除选中的 %u 张照片吗？\n删除后无法恢复。",
                 (unsigned int)s_index.selected_count);
    }
    else {
        snprintf(text, sizeof(text), "确定删除这张照片吗？\n删除后无法恢复。");
    }
    lv_label_set_text(s_widgets.delete_message, text);
    lv_obj_clear_flag(s_widgets.delete_mask, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_widgets.delete_mask);
}

static void album_ui_delete_selected_cb(lv_event_t *event)
{
    (void)event;
    if(s_index.selected_count > 0U) {
        album_ui_show_delete_dialog(2);
    }
}

static void album_ui_viewer_delete_cb(lv_event_t *event)
{
    (void)event;
    if(s_viewer_index < s_index.count) {
        album_ui_show_delete_dialog(1);
    }
}

static void album_ui_delete_cancel_cb(lv_event_t *event)
{
    (void)event;
    lv_obj_add_flag(s_widgets.delete_mask, LV_OBJ_FLAG_HIDDEN);
    s_delete_mode = 0;
}

static void album_ui_close_viewer(void)
{
    if(album_ui_valid(s_widgets.viewer_image)) {
        lv_image_set_src(s_widgets.viewer_image, NULL);
        lv_obj_add_flag(s_widgets.viewer, LV_OBJ_FLAG_HIDDEN);
    }
}

static void album_ui_refresh_viewer(void)
{
    const photo_entry_t *entry;
    char text[64];

    if(s_index.count == 0U || s_viewer_index >= s_index.count) {
        album_ui_close_viewer();
        return;
    }

    entry = photo_index_get(&s_index, s_viewer_index);
    snprintf(s_widgets.viewer_source_path,
             sizeof(s_widgets.viewer_source_path),
             "A:%s",
             entry->photo_path);
    lv_image_set_src(s_widgets.viewer_image, s_widgets.viewer_source_path);
    snprintf(text,
             sizeof(text),
             "%u / %u",
             (unsigned int)(s_viewer_index + 1U),
             (unsigned int)s_index.count);
    lv_label_set_text(s_widgets.viewer_index_label, text);
    lv_label_set_text(s_widgets.viewer_time_label, entry->display_time);
}

static void album_ui_delete_confirm_cb(lv_event_t *event)
{
    (void)event;

    if(s_delete_mode == 1 && s_viewer_index < s_index.count) {
        const photo_entry_t *entry = photo_index_get(&s_index, s_viewer_index);
        if(entry != NULL && photo_store_delete_pair(entry->photo_path) == 0) {
            photo_index_remove_at(&s_index, s_viewer_index);
            if(s_viewer_index >= s_index.count && s_viewer_index > 0U) {
                s_viewer_index--;
            }
            album_ui_refresh_viewer();
        }
    }
    else if(s_delete_mode == 2) {
        for(size_t i = s_index.count; i > 0U; i--) {
            const photo_entry_t *entry = photo_index_get(&s_index, i - 1U);
            if(entry != NULL && entry->selected &&
               photo_store_delete_pair(entry->photo_path) == 0) {
                photo_index_remove_at(&s_index, i - 1U);
            }
        }
        album_ui_leave_manage();
    }

    lv_obj_add_flag(s_widgets.delete_mask, LV_OBJ_FLAG_HIDDEN);
    s_delete_mode = 0;
    if(s_page * s_page_items >= s_index.count && s_page > 0U) {
        s_page--;
    }
    album_ui_refresh_cards();
}

static void album_ui_viewer_back_cb(lv_event_t *event)
{
    (void)event;
    album_ui_close_viewer();
}

static void album_ui_viewer_prev_cb(lv_event_t *event)
{
    (void)event;
    if(s_index.count > 0U) {
        s_viewer_index = (s_viewer_index + s_index.count - 1U) % s_index.count;
        album_ui_refresh_viewer();
    }
}

static void album_ui_viewer_next_cb(lv_event_t *event)
{
    (void)event;
    if(s_index.count > 0U) {
        s_viewer_index = (s_viewer_index + 1U) % s_index.count;
        album_ui_refresh_viewer();
    }
}

static void album_ui_card_cb(lv_event_t *event)
{
    album_card_t *card = lv_event_get_user_data(event);

    if(card == NULL || card->index_position >= s_index.count) {
        return;
    }
    if(s_manage_mode) {
        photo_index_toggle_selected(&s_index, card->index_position);
        album_ui_refresh_cards();
    }
    else {
        s_viewer_index = card->index_position;
        lv_obj_clear_flag(s_widgets.viewer, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(s_widgets.viewer);
        album_ui_refresh_viewer();
    }
}

static void album_ui_storage_album_cb(lv_event_t *event)
{
    (void)event;
    album_ui_hide_storage_dialog();
    album_ui_navigate_album_from_preview();
}

static void album_ui_storage_cancel_cb(lv_event_t *event)
{
    (void)event;
    album_ui_hide_storage_dialog();
}

static void album_ui_create_cards(void)
{
    static const int x_positions[4] = {16, 260, 504, 748};
    static const int y_positions[2] = {6, 208};

    for(size_t i = 0U; i < ALBUM_CARD_COUNT; i++) {
        album_card_t *card = &s_widgets.cards[i];
        int column = (int)(i % 4U);
        int row = (int)(i / 4U);

        card->button = lv_button_create(s_widgets.grid);
        lv_obj_set_pos(card->button, x_positions[column], y_positions[row]);
        lv_obj_set_size(card->button, ALBUM_CARD_W, ALBUM_CARD_H);
        lv_obj_set_style_bg_color(card->button,
                                  lv_color_white(),
                                  LV_PART_MAIN);
        lv_obj_set_style_bg_opa(card->button, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_border_width(card->button, 1, LV_PART_MAIN);
        lv_obj_set_style_border_color(card->button,
                                      lv_color_hex(0xd1d5db),
                                      LV_PART_MAIN);
        lv_obj_set_style_radius(card->button, 6, LV_PART_MAIN);
        lv_obj_set_style_pad_all(card->button, 0, LV_PART_MAIN);
        lv_obj_add_event_cb(card->button,
                            album_ui_card_cb,
                            LV_EVENT_CLICKED,
                            card);

        card->image = lv_image_create(card->button);
        lv_obj_set_pos(card->image, 6, 4);
        lv_obj_set_size(card->image, ALBUM_THUMB_W, ALBUM_THUMB_H);
        lv_image_set_inner_align(card->image, LV_IMAGE_ALIGN_CONTAIN);

        card->placeholder = album_ui_create_label(
            card->button,
            "缩略图\n待生成",
            6,
            52,
            ALBUM_THUMB_W,
            70,
            &lv_font_album_18,
            lv_color_hex(0x6b7280));
        lv_obj_set_style_text_align(card->placeholder,
                                    LV_TEXT_ALIGN_CENTER,
                                    LV_PART_MAIN);

        card->time_label = album_ui_create_label(
            card->button,
            "--",
            8,
            169,
            190,
            24,
            &lv_font_album_18,
            lv_color_hex(0x374151));

        card->select_mark = album_ui_create_label(
            card->button,
            LV_SYMBOL_OK,
            194,
            8,
            30,
            30,
            LV_FONT_DEFAULT,
            lv_color_white());
        lv_obj_set_style_bg_color(card->select_mark,
                                  lv_color_hex(0x2195f6),
                                  LV_PART_MAIN);
        lv_obj_set_style_bg_opa(card->select_mark, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_radius(card->select_mark, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_style_text_align(card->select_mark,
                                    LV_TEXT_ALIGN_CENTER,
                                    LV_PART_MAIN);
        lv_obj_add_flag(card->select_mark, LV_OBJ_FLAG_HIDDEN);
    }
}

static void album_ui_create_delete_dialog(void)
{
    lv_obj_t *dialog;

    s_widgets.delete_mask = lv_obj_create(s_widgets.root);
    lv_obj_set_pos(s_widgets.delete_mask, 0, 0);
    lv_obj_set_size(s_widgets.delete_mask, 1024, 600);
    lv_obj_set_style_bg_color(s_widgets.delete_mask, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_widgets.delete_mask, LV_OPA_50, LV_PART_MAIN);
    lv_obj_set_style_border_width(s_widgets.delete_mask, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_widgets.delete_mask, 0, LV_PART_MAIN);
    lv_obj_add_flag(s_widgets.delete_mask, LV_OBJ_FLAG_HIDDEN);

    dialog = lv_obj_create(s_widgets.delete_mask);
    lv_obj_set_pos(dialog, 262, 170);
    lv_obj_set_size(dialog, 500, 260);
    lv_obj_set_style_bg_color(dialog, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_radius(dialog, 10, LV_PART_MAIN);
    album_ui_create_label(dialog,
                          "确认删除",
                          30,
                          22,
                          440,
                          42,
                          &lv_font_album_18,
                          lv_color_hex(0x111827));
    s_widgets.delete_message = album_ui_create_label(
        dialog,
        "--",
        30,
        78,
        440,
        80,
        &lv_font_album_18,
        lv_color_hex(0x374151));
    album_ui_create_button(dialog,
                           "取消",
                           30,
                           188,
                           196,
                           48,
                           lv_color_hex(0x6b7280),
                           album_ui_delete_cancel_cb);
    album_ui_create_button(dialog,
                           "确认删除",
                           274,
                           188,
                           196,
                           48,
                           lv_color_hex(0xef4444),
                           album_ui_delete_confirm_cb);
}

static void album_ui_create_viewer(void)
{
    s_widgets.viewer = lv_obj_create(s_widgets.root);
    lv_obj_set_pos(s_widgets.viewer, 0, 0);
    lv_obj_set_size(s_widgets.viewer, 1024, 600);
    lv_obj_set_style_bg_color(s_widgets.viewer, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_widgets.viewer, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(s_widgets.viewer, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_widgets.viewer, 0, LV_PART_MAIN);
    lv_obj_add_flag(s_widgets.viewer, LV_OBJ_FLAG_HIDDEN);

    album_ui_create_button(s_widgets.viewer,
                           "返回相册",
                           16,
                           10,
                           128,
                           44,
                           lv_color_hex(0x374151),
                           album_ui_viewer_back_cb);
    s_widgets.viewer_index_label = album_ui_create_label(
        s_widgets.viewer,
        "0 / 0",
        400,
        18,
        224,
        28,
        &lv_font_album_18,
        lv_color_white());
    lv_obj_set_style_text_align(s_widgets.viewer_index_label,
                                LV_TEXT_ALIGN_CENTER,
                                LV_PART_MAIN);
    s_widgets.viewer_time_label = album_ui_create_label(
        s_widgets.viewer,
        "--",
        680,
        18,
        250,
        28,
        &lv_font_album_18,
        lv_color_white());

    s_widgets.viewer_image = lv_image_create(s_widgets.viewer);
    lv_obj_set_pos(s_widgets.viewer_image, 112, 64);
    lv_obj_set_size(s_widgets.viewer_image, 800, 472);
    lv_image_set_inner_align(s_widgets.viewer_image, LV_IMAGE_ALIGN_CONTAIN);

    album_ui_create_symbol_button(s_widgets.viewer,
                                  LV_SYMBOL_LEFT,
                                  16,
                                  246,
                                  80,
                                  88,
                                  lv_color_hex(0x374151),
                                  album_ui_viewer_prev_cb);
    album_ui_create_symbol_button(s_widgets.viewer,
                                  LV_SYMBOL_RIGHT,
                                  928,
                                  246,
                                  80,
                                  88,
                                  lv_color_hex(0x374151),
                                  album_ui_viewer_next_cb);
    album_ui_create_button(s_widgets.viewer,
                           "删除照片",
                           864,
                           546,
                           144,
                           44,
                           lv_color_hex(0xef4444),
                           album_ui_viewer_delete_cb);
}

static void album_ui_create_screen(void)
{
    lv_obj_t *header;
    lv_obj_t *storage;
    lv_obj_t *manage_button;
    lv_obj_t *button;

    memset(&s_widgets, 0, sizeof(s_widgets));
    s_widgets.screen = s_ui->screen_browse;
    s_widgets.root = lv_obj_create(s_widgets.screen);
    lv_obj_set_pos(s_widgets.root, 0, 0);
    lv_obj_set_size(s_widgets.root, 1024, 600);
    lv_obj_set_style_bg_color(s_widgets.root, lv_color_hex(0xf3f4f6), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_widgets.root, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(s_widgets.root, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(s_widgets.root, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_widgets.root, 0, LV_PART_MAIN);
    lv_obj_set_scrollbar_mode(s_widgets.root, LV_SCROLLBAR_MODE_OFF);

    header = lv_obj_create(s_widgets.root);
    lv_obj_set_pos(header, 0, 0);
    lv_obj_set_size(header, 1024, 64);
    lv_obj_set_style_bg_color(header, lv_color_hex(0x1f2937), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(header, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(header, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(header, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(header, 0, LV_PART_MAIN);
    album_ui_create_button(header,
                           "返回相机",
                           16,
                           10,
                           128,
                           44,
                           lv_color_hex(0x2195f6),
                           album_ui_back_camera_cb);
    album_ui_create_label(header,
                          "相册",
                          164,
                          13,
                          180,
                          40,
                          &lv_font_album_18,
                          lv_color_white());
    s_widgets.count_label = album_ui_create_label(
        header,
        "共 0 张",
        360,
        20,
        250,
        28,
        &lv_font_album_18,
        lv_color_hex(0xd1d5db));
    manage_button = album_ui_create_button(header,
                                            "管理",
                                            880,
                                            10,
                                            128,
                                            44,
                                            lv_color_hex(0x2195f6),
                                            album_ui_manage_cb);
    s_widgets.manage_button_label = lv_obj_get_child(manage_button, 0);

    storage = lv_obj_create(s_widgets.root);
    lv_obj_set_pos(storage, 0, 64);
    lv_obj_set_size(storage, 1024, 52);
    lv_obj_set_style_bg_color(storage, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(storage, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(storage, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(storage, 0, LV_PART_MAIN);
    s_widgets.storage_label = album_ui_create_label(
        storage,
        "照片 0 MB / 1024 MB",
        20,
        14,
        260,
        26,
        &lv_font_album_18,
        lv_color_hex(0x374151));
    s_widgets.storage_bar = lv_bar_create(storage);
    lv_obj_set_pos(s_widgets.storage_bar, 286, 17);
    lv_obj_set_size(s_widgets.storage_bar, 420, 18);
    lv_bar_set_range(s_widgets.storage_bar, 0, 100);
    lv_bar_set_value(s_widgets.storage_bar, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_widgets.storage_bar,
                              lv_color_hex(0xe5e7eb),
                              LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_widgets.storage_bar,
                              lv_color_hex(0x22c55e),
                              LV_PART_INDICATOR);
    s_widgets.storage_free_label = album_ui_create_label(
        storage,
        "剩余 -- MB",
        724,
        14,
        280,
        26,
        &lv_font_album_18,
        lv_color_hex(0x374151));
    lv_obj_set_style_text_align(s_widgets.storage_free_label,
                                LV_TEXT_ALIGN_RIGHT,
                                LV_PART_MAIN);
    s_widgets.storage_warning_label = album_ui_create_label(
        storage,
        "空间偏低，请及时清理",
        286,
        34,
        420,
        16,
        &lv_font_album_18,
        lv_color_hex(0xf59e0b));
    lv_obj_add_flag(s_widgets.storage_warning_label, LV_OBJ_FLAG_HIDDEN);

    s_widgets.grid = lv_obj_create(s_widgets.root);
    lv_obj_set_pos(s_widgets.grid, 0, 116);
    lv_obj_set_size(s_widgets.grid, 1024, 420);
    lv_obj_set_style_bg_opa(s_widgets.grid, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(s_widgets.grid, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_widgets.grid, 0, LV_PART_MAIN);
    lv_obj_set_scrollbar_mode(s_widgets.grid, LV_SCROLLBAR_MODE_OFF);
    album_ui_create_cards();

    s_widgets.empty_label = album_ui_create_label(
        s_widgets.root,
        "暂无照片\n请返回相机拍摄照片",
        312,
        250,
        400,
        100,
        &lv_font_album_18,
        lv_color_hex(0x6b7280));
    lv_obj_set_style_text_align(s_widgets.empty_label,
                                LV_TEXT_ALIGN_CENTER,
                                LV_PART_MAIN);
    lv_obj_add_flag(s_widgets.empty_label, LV_OBJ_FLAG_HIDDEN);

    s_widgets.normal_toolbar = lv_obj_create(s_widgets.root);
    lv_obj_set_pos(s_widgets.normal_toolbar, 0, 536);
    lv_obj_set_size(s_widgets.normal_toolbar, 1024, 64);
    lv_obj_set_style_bg_color(s_widgets.normal_toolbar,
                              lv_color_white(),
                              LV_PART_MAIN);
    lv_obj_set_style_border_width(s_widgets.normal_toolbar, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_widgets.normal_toolbar, 0, LV_PART_MAIN);
    album_ui_create_button(s_widgets.normal_toolbar,
                           "返回主页",
                           16,
                           10,
                           128,
                           44,
                           lv_color_hex(0x6b7280),
                           album_ui_home_cb);
    album_ui_create_button(s_widgets.normal_toolbar,
                           "刷新",
                           160,
                           10,
                           96,
                           44,
                           lv_color_hex(0x2195f6),
                           album_ui_refresh_cb);
    s_widgets.page_prev_button = album_ui_create_button(
        s_widgets.normal_toolbar,
        "上一页",
        294,
        10,
        112,
        44,
        lv_color_hex(0x2195f6),
        album_ui_page_prev_cb);
    s_widgets.range_label = album_ui_create_label(
        s_widgets.normal_toolbar,
        "0-0 / 0",
        418,
        20,
        188,
        26,
        &lv_font_album_18,
        lv_color_hex(0x374151));
    lv_obj_set_style_text_align(s_widgets.range_label,
                                LV_TEXT_ALIGN_CENTER,
                                LV_PART_MAIN);
    s_widgets.page_next_button = album_ui_create_button(
        s_widgets.normal_toolbar,
        "下一页",
        618,
        10,
        112,
        44,
        lv_color_hex(0x2195f6),
        album_ui_page_next_cb);
    album_ui_create_button(s_widgets.normal_toolbar,
                           "返回相机",
                           880,
                           10,
                           128,
                           44,
                           lv_color_hex(0x2195f6),
                           album_ui_back_camera_cb);

    s_widgets.manage_toolbar = lv_obj_create(s_widgets.root);
    lv_obj_set_pos(s_widgets.manage_toolbar, 0, 536);
    lv_obj_set_size(s_widgets.manage_toolbar, 1024, 64);
    lv_obj_set_style_bg_color(s_widgets.manage_toolbar,
                              lv_color_white(),
                              LV_PART_MAIN);
    lv_obj_set_style_border_width(s_widgets.manage_toolbar, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_widgets.manage_toolbar, 0, LV_PART_MAIN);
    album_ui_create_button(s_widgets.manage_toolbar,
                           "全选",
                           16,
                           10,
                           128,
                           44,
                           lv_color_hex(0x2195f6),
                           album_ui_select_all_cb);
    s_widgets.selected_label = album_ui_create_label(
        s_widgets.manage_toolbar,
        "已选择 0 张",
        180,
        20,
        300,
        26,
        &lv_font_album_18,
        lv_color_hex(0x374151));
    s_widgets.delete_selected_button = album_ui_create_button(
        s_widgets.manage_toolbar,
        "删除所选",
        724,
        10,
        140,
        44,
        lv_color_hex(0xef4444),
        album_ui_delete_selected_cb);
    button = album_ui_create_button(s_widgets.manage_toolbar,
                                    "取消",
                                    880,
                                    10,
                                    128,
                                    44,
                                    lv_color_hex(0x6b7280),
                                    album_ui_cancel_manage_cb);
    (void)button;
    lv_obj_add_flag(s_widgets.manage_toolbar, LV_OBJ_FLAG_HIDDEN);

    album_ui_create_viewer();
    album_ui_create_delete_dialog();
}

static void album_ui_update_storage(void)
{
    photo_store_stats_t stats;
    char text[128];
    int percent = 0;

    if(photo_store_get_stats(&stats) != 0 ||
       !album_ui_valid(s_widgets.storage_label)) {
        return;
    }
    if(s_max_directory_bytes > 0U) {
        uint64_t value = stats.directory_bytes * 100ULL /
                         s_max_directory_bytes;
        percent = value > 100ULL ? 100 : (int)value;
    }

    snprintf(text,
             sizeof(text),
             "照片 %llu MB / %llu MB",
             (unsigned long long)(stats.directory_bytes / (1024ULL * 1024ULL)),
             (unsigned long long)(s_max_directory_bytes / (1024ULL * 1024ULL)));
    lv_label_set_text(s_widgets.storage_label, text);
    snprintf(text,
             sizeof(text),
             "剩余 %llu MB",
             (unsigned long long)(stats.fs_available_bytes / (1024ULL * 1024ULL)));
    lv_label_set_text(s_widgets.storage_free_label, text);
    lv_bar_set_value(s_widgets.storage_bar, percent, LV_ANIM_OFF);

    if(stats.warning) {
        lv_obj_clear_flag(s_widgets.storage_warning_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_bg_color(s_widgets.storage_bar,
                                  lv_color_hex(0xf59e0b),
                                  LV_PART_INDICATOR);
    }
    else {
        lv_obj_add_flag(s_widgets.storage_warning_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_bg_color(s_widgets.storage_bar,
                                  lv_color_hex(0x22c55e),
                                  LV_PART_INDICATOR);
    }
}

static void album_ui_refresh_cards(void)
{
    size_t first = s_page * s_page_items;
    size_t last = first + s_page_items;
    size_t page_count;
    char text[96];

    if(!album_ui_valid(s_widgets.root)) {
        return;
    }
    if(first >= s_index.count && s_page > 0U) {
        s_page--;
        first = s_page * s_page_items;
        last = first + s_page_items;
    }

    snprintf(text, sizeof(text), "共 %u 张", (unsigned int)s_index.count);
    lv_label_set_text(s_widgets.count_label, text);
    snprintf(text,
             sizeof(text),
             "已选择 %u 张",
             (unsigned int)s_index.selected_count);
    lv_label_set_text(s_widgets.selected_label, text);

    for(size_t i = 0U; i < ALBUM_CARD_COUNT; i++) {
        album_card_t *card = &s_widgets.cards[i];
        size_t position = first + i;
        const photo_entry_t *entry = photo_index_get(&s_index, position);

        if(i >= s_page_items) {
            lv_obj_add_flag(card->button, LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        card->index_position = position;
        if(entry == NULL) {
            lv_obj_add_flag(card->button, LV_OBJ_FLAG_HIDDEN);
            continue;
        }

        lv_obj_clear_flag(card->button, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(card->time_label, entry->display_time);
        if(entry->thumbnail_exists) {
            snprintf(card->source_path,
                     sizeof(card->source_path),
                     "A:%s",
                     entry->thumbnail_path);
            lv_image_set_src(card->image, card->source_path);
            lv_obj_clear_flag(card->image, LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(card->placeholder, LV_OBJ_FLAG_HIDDEN);
        }
        else {
            lv_image_set_src(card->image, NULL);
            lv_obj_add_flag(card->image, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(card->placeholder, LV_OBJ_FLAG_HIDDEN);
        }

        if(s_manage_mode) {
            lv_obj_clear_flag(card->select_mark, LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_bg_color(card->select_mark,
                                      entry->selected ? lv_color_hex(0x2195f6) :
                                                        lv_color_hex(0x9ca3af),
                                      LV_PART_MAIN);
        }
        else {
            lv_obj_add_flag(card->select_mark, LV_OBJ_FLAG_HIDDEN);
        }
    }

    if(s_index.count == 0U) {
        lv_obj_add_flag(s_widgets.grid, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(s_widgets.empty_label, LV_OBJ_FLAG_HIDDEN);
    }
    else {
        lv_obj_clear_flag(s_widgets.grid, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_widgets.empty_label, LV_OBJ_FLAG_HIDDEN);
    }

    if(last > s_index.count) {
        last = s_index.count;
    }
    snprintf(text,
             sizeof(text),
             "%u-%u / %u",
             s_index.count > 0U ? (unsigned int)(first + 1U) : 0U,
             (unsigned int)last,
             (unsigned int)s_index.count);
    lv_label_set_text(s_widgets.range_label, text);

    page_count = (s_index.count + s_page_items - 1U) / s_page_items;
    if(s_page == 0U) {
        lv_obj_add_state(s_widgets.page_prev_button, LV_STATE_DISABLED);
    }
    else {
        lv_obj_remove_state(s_widgets.page_prev_button, LV_STATE_DISABLED);
    }
    if(page_count == 0U || s_page + 1U >= page_count) {
        lv_obj_add_state(s_widgets.page_next_button, LV_STATE_DISABLED);
    }
    else {
        lv_obj_remove_state(s_widgets.page_next_button, LV_STATE_DISABLED);
    }
    if(s_index.selected_count == 0U) {
        lv_obj_add_state(s_widgets.delete_selected_button, LV_STATE_DISABLED);
    }
    else {
        lv_obj_remove_state(s_widgets.delete_selected_button, LV_STATE_DISABLED);
    }
    album_ui_update_storage();
}

int album_ui_init(lv_ui *ui,
                  uint64_t max_directory_bytes,
                  unsigned int page_items)
{
    s_ui = ui;
    s_max_directory_bytes = max_directory_bytes;
    s_page_items = page_items < 4U ? 4U : page_items;
    if(s_page_items > ALBUM_CARD_COUNT) {
        s_page_items = ALBUM_CARD_COUNT;
    }
    photo_index_init(&s_index);
    memset(&s_widgets, 0, sizeof(s_widgets));
    return 0;
}

void album_ui_deinit(void)
{
    album_ui_hide_storage_dialog();
    if(album_ui_valid(s_widgets.root)) {
        lv_obj_delete(s_widgets.root);
    }
    photo_index_deinit(&s_index);
    memset(&s_widgets, 0, sizeof(s_widgets));
    s_ui = NULL;
}

void album_ui_on_album_enter(void)
{
    if(s_ui == NULL || !album_ui_valid(s_ui->screen_browse)) {
        return;
    }
    if(!album_ui_valid(s_widgets.root) ||
       s_widgets.screen != s_ui->screen_browse) {
        album_ui_create_screen();
    }
    s_page = 0U;
    s_rebuild_cursor = 0U;
    s_manage_mode = 0;
    photo_index_scan(&s_index);
    album_ui_refresh_cards();
}

void album_ui_on_album_leave(void)
{
    album_ui_close_viewer();
    s_manage_mode = 0;
    photo_index_clear_selection(&s_index);
}

void album_ui_refresh(void)
{
    photo_index_scan(&s_index);
    s_rebuild_cursor = s_page * s_page_items;
    album_ui_refresh_cards();
}

void album_ui_tick(void)
{
    photo_save_status_t status;
    size_t page_end;

    if(s_ui == NULL || !album_ui_valid(s_widgets.root) ||
       lv_screen_active() != s_ui->screen_browse) {
        return;
    }

    photo_save_thread_get_status(&status);
    if(status.thumbnail_rebuilt_count != s_last_thumbnail_rebuilt_count ||
       status.thumbnail_failed_count != s_last_thumbnail_failed_count) {
        s_last_thumbnail_rebuilt_count = status.thumbnail_rebuilt_count;
        s_last_thumbnail_failed_count = status.thumbnail_failed_count;
        photo_index_scan(&s_index);
        album_ui_refresh_cards();
    }

    if(status.busy || status.queue_depth != 0U) {
        return;
    }

    page_end = (s_page + 1U) * s_page_items;
    if(page_end > s_index.count) {
        page_end = s_index.count;
    }
    while(s_rebuild_cursor < page_end) {
        const photo_entry_t *entry = photo_index_get(&s_index,
                                                     s_rebuild_cursor++);
        if(entry != NULL && !entry->thumbnail_exists) {
            if(photo_save_thread_submit_thumbnail(entry->photo_path) == 0) {
                break;
            }
        }
    }
}

size_t album_ui_photo_count(void)
{
    return s_index.count;
}

void album_ui_show_storage_dialog(photo_store_result_t reason,
                                  const photo_store_stats_t *stats)
{
    lv_obj_t *dialog;
    char text[256];

    if(s_ui == NULL || !album_ui_valid(s_ui->screen_preview)) {
        return;
    }
    album_ui_hide_storage_dialog();

    s_widgets.preview_storage_mask = lv_obj_create(s_ui->screen_preview);
    lv_obj_set_pos(s_widgets.preview_storage_mask, 0, 0);
    lv_obj_set_size(s_widgets.preview_storage_mask, 1024, 600);
    lv_obj_set_style_bg_color(s_widgets.preview_storage_mask,
                              lv_color_black(),
                              LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_widgets.preview_storage_mask,
                            LV_OPA_50,
                            LV_PART_MAIN);
    lv_obj_set_style_border_width(s_widgets.preview_storage_mask, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_widgets.preview_storage_mask, 0, LV_PART_MAIN);

    dialog = lv_obj_create(s_widgets.preview_storage_mask);
    lv_obj_set_pos(dialog, 242, 160);
    lv_obj_set_size(dialog, 540, 280);
    lv_obj_set_style_bg_color(dialog, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_radius(dialog, 10, LV_PART_MAIN);
    album_ui_create_label(dialog,
                          reason == PHOTO_STORE_ERR_COUNT_LIMIT ?
                              "照片数量已达上限" : "存储空间不足",
                          30,
                          22,
                          480,
                          42,
                          &lv_font_album_18,
                          lv_color_hex(0x111827));

    if(reason == PHOTO_STORE_ERR_COUNT_LIMIT) {
        snprintf(text,
                 sizeof(text),
                 "当前已有 %u 张照片。\n请进入相册删除照片后再拍照。",
                 stats != NULL ? (unsigned int)stats->photo_count : 0U);
    }
    else if(stats != NULL) {
        snprintf(text,
                 sizeof(text),
                 "剩余空间 %llu MB，当前保存策略不允许继续拍照。\n请进入相册删除不需要的照片。",
                 (unsigned long long)(stats->fs_available_bytes /
                                      (1024ULL * 1024ULL)));
    }
    else {
        snprintf(text, sizeof(text), "当前无法安全保存照片，请进入相册清理。");
    }
    s_widgets.preview_storage_message = album_ui_create_label(
        dialog,
        text,
        30,
        78,
        480,
        92,
        &lv_font_album_18,
        lv_color_hex(0x374151));
    album_ui_create_button(dialog,
                           "取消",
                           30,
                           206,
                           210,
                           48,
                           lv_color_hex(0x6b7280),
                           album_ui_storage_cancel_cb);
    album_ui_create_button(dialog,
                           "进入相册",
                           300,
                           206,
                           210,
                           48,
                           lv_color_hex(0x2195f6),
                           album_ui_storage_album_cb);
    lv_obj_move_foreground(s_widgets.preview_storage_mask);
}

void album_ui_hide_storage_dialog(void)
{
    if(album_ui_valid(s_widgets.preview_storage_mask)) {
        lv_obj_delete(s_widgets.preview_storage_mask);
    }
    s_widgets.preview_storage_mask = NULL;
    s_widgets.preview_storage_message = NULL;
}
