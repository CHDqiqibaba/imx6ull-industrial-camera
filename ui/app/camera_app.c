#include "camera_app.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "album_ui.h"
#include "camera_hal.h"
#include "camera_pipeline.h"
#include "photo_save_thread.h"
#include "photo_store.h"

#ifndef LV_UNUSED
#define LV_UNUSED(x) ((void)(x))
#endif

typedef enum {
    CAMERA_APP_STATE_MAIN = 0,
    CAMERA_APP_STATE_PREVIEW,
    CAMERA_APP_STATE_ALBUM,
    CAMERA_APP_STATE_STATUS,
} camera_app_state_t;

static lv_ui *s_ui;
static camera_app_state_t s_state = CAMERA_APP_STATE_MAIN;
static lv_timer_t *s_preview_timer;
static lv_timer_t *s_save_hint_timer;
static lv_image_dsc_t s_preview_dsc;
static unsigned char *s_preview_buf;
static size_t s_preview_buf_size;
static int s_preview_w = CAMERA_APP_PREVIEW_W;
static int s_preview_h = CAMERA_APP_PREVIEW_H;
static camera_hal_output_format_t s_output_format = CAMERA_HAL_OUTPUT_XRGB8888;
static app_config_scale_mode_t s_scale_mode = APP_CONFIG_SCALE_FIT;
static char s_status_text[128];
static lv_obj_t *s_attached_capture_btn;
static int s_pipeline_started;
static unsigned long s_last_save_saved_count;
static unsigned long s_last_save_failed_count;
static int s_cached_photo_count;
static lv_obj_t *s_camera_offline_label;
static lv_obj_t *s_preview_screen_instance;
static lv_obj_t *s_status_screen_instance;
static camera_state_t s_last_camera_state = CAMERA_STATE_CLOSED;
static unsigned int s_status_refresh_ms = 1000U;
static uint32_t s_last_status_tick;

static void camera_app_set_status(const char *text)
{
    if(text == NULL) {
        text = "";
    }

    snprintf(s_status_text, sizeof(s_status_text), "%s", text);
    printf("[camera_app] %s\n", s_status_text);
}

static lv_color_format_t camera_app_lv_color_format(void)
{
    if(s_output_format == CAMERA_HAL_OUTPUT_RGB565) {
        return LV_COLOR_FORMAT_RGB565;
    }

    return LV_COLOR_FORMAT_XRGB8888;
}

static lv_image_align_t camera_app_lv_image_align(void)
{
    switch(s_scale_mode) {
    case APP_CONFIG_SCALE_FILL:
        return LV_IMAGE_ALIGN_COVER;
    case APP_CONFIG_SCALE_STRETCH:
        return LV_IMAGE_ALIGN_STRETCH;
    case APP_CONFIG_SCALE_FIT:
    default:
        return LV_IMAGE_ALIGN_CONTAIN;
    }
}

static int camera_app_preview_stride(int width)
{
    int bpp = camera_hal_output_bytes_per_pixel(s_output_format);

    return bpp > 0 ? width * bpp : 0;
}

static int camera_app_alloc_preview_buffer(int width,
                                           int height,
                                           camera_hal_output_format_t format)
{
    size_t size;
    unsigned char *new_buf;

    if(width <= 0 || height <= 0) {
        return -1;
    }

    if(format == CAMERA_HAL_OUTPUT_UNKNOWN) {
        format = CAMERA_HAL_OUTPUT_XRGB8888;
    }

    size = camera_hal_output_frame_size(width, height, format);
    if(size == 0U) {
        return -1;
    }

    new_buf = (unsigned char *)malloc(size);
    if(new_buf == NULL) {
        camera_app_set_status("preview buffer malloc failed");
        return -1;
    }

    memset(new_buf, 0, size);
    free(s_preview_buf);

    s_preview_buf = new_buf;
    s_preview_buf_size = size;
    s_preview_w = width;
    s_preview_h = height;
    s_output_format = format;

    return 0;
}

static void camera_app_refresh_preview_image(void)
{
    int stride;

    if(s_ui == NULL || s_preview_buf == NULL ||
       s_ui->screen_preview_img_preview == NULL ||
       !lv_obj_is_valid(s_ui->screen_preview_img_preview)) {
        return;
    }

    stride = camera_app_preview_stride(s_preview_w);
    if(stride <= 0) {
        return;
    }

    s_preview_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    s_preview_dsc.header.cf = camera_app_lv_color_format();
    s_preview_dsc.header.w = (uint32_t)s_preview_w;
    s_preview_dsc.header.h = (uint32_t)s_preview_h;
    s_preview_dsc.header.stride = (uint32_t)stride;
    s_preview_dsc.data_size = s_preview_buf_size;
    s_preview_dsc.data = s_preview_buf;

    lv_obj_set_pos(s_ui->screen_preview_img_preview,
                   CAMERA_APP_PREVIEW_X,
                   CAMERA_APP_PREVIEW_Y);
    lv_obj_set_size(s_ui->screen_preview_img_preview,
                    CAMERA_APP_PREVIEW_W,
                    CAMERA_APP_PREVIEW_H);
    lv_image_set_antialias(s_ui->screen_preview_img_preview, false);
    lv_image_set_inner_align(s_ui->screen_preview_img_preview,
                             camera_app_lv_image_align());
    lv_image_set_src(s_ui->screen_preview_img_preview, &s_preview_dsc);
    lv_obj_invalidate(s_ui->screen_preview_img_preview);
}

static const char *camera_app_offline_text(camera_state_t state)
{
    switch(state) {
    case CAMERA_STATE_OPENING:
        return "正在打开摄像头...";
    case CAMERA_STATE_RECONNECTING:
        return "摄像头离线\n正在重连...";
    case CAMERA_STATE_ERROR:
        return "摄像头离线\n等待恢复";
    case CAMERA_STATE_CLOSED:
    default:
        return "摄像头离线";
    }
}

static const char *camera_app_camera_state_text(camera_state_t state)
{
    switch(state) {
    case CAMERA_STATE_OPENING:
        return "正在打开";
    case CAMERA_STATE_STREAMING:
        return "正常采集";
    case CAMERA_STATE_ERROR:
        return "摄像头错误";
    case CAMERA_STATE_RECONNECTING:
        return "正在重连";
    case CAMERA_STATE_CLOSED:
    default:
        return "摄像头离线";
    }
}

static void camera_app_update_camera_ui(const camera_pipeline_status_t *status)
{
    int online;
    int preview_instance_changed = 0;
    lv_obj_t *preview;

    if(status == NULL || s_ui == NULL) {
        return;
    }

    online = status->state == CAMERA_STATE_STREAMING &&
             status->camera_ready;

    /*
     * GUI Guider deletes inactive screens and later creates new objects. A
     * deleted object's address may be reused by another LVGL object, so
     * lv_obj_is_valid() alone cannot prove that a cached pointer is a label.
     * Never touch preview-owned dynamic widgets while preview is inactive,
     * and drop every cached child when the preview screen instance changes.
     */
    if(s_ui->screen_preview == NULL ||
       lv_screen_active() != s_ui->screen_preview) {
        s_camera_offline_label = NULL;
        s_preview_screen_instance = NULL;
        s_attached_capture_btn = NULL;
        s_last_camera_state = status->state;
        return;
    }

    if(s_preview_screen_instance != s_ui->screen_preview) {
        s_preview_screen_instance = s_ui->screen_preview;
        s_camera_offline_label = NULL;
        s_attached_capture_btn = NULL;
        preview_instance_changed = 1;
    }

    preview = s_ui->screen_preview_img_preview;

    if(s_ui->screen_preview_btn_capture != NULL &&
       lv_obj_is_valid(s_ui->screen_preview_btn_capture)) {
        if(online) {
            lv_obj_clear_state(s_ui->screen_preview_btn_capture,
                               LV_STATE_DISABLED);
        }
        else {
            lv_obj_add_state(s_ui->screen_preview_btn_capture,
                             LV_STATE_DISABLED);
        }
    }

    if(preview == NULL || !lv_obj_is_valid(preview)) {
        s_camera_offline_label = NULL;
        s_last_camera_state = status->state;
        return;
    }

    if(online) {
        if(s_camera_offline_label != NULL) {
            lv_obj_add_flag(s_camera_offline_label, LV_OBJ_FLAG_HIDDEN);
        }
    }
    else {
        if((preview_instance_changed ||
            s_last_camera_state == CAMERA_STATE_STREAMING) &&
           s_preview_buf != NULL && s_preview_buf_size > 0U) {
            memset(s_preview_buf, 0, s_preview_buf_size);
            camera_app_refresh_preview_image();
        }

        if(s_camera_offline_label == NULL) {
            s_camera_offline_label = lv_label_create(preview);
            lv_obj_set_size(s_camera_offline_label, LV_PCT(100), LV_PCT(100));
            lv_obj_center(s_camera_offline_label);
            lv_obj_set_style_bg_color(s_camera_offline_label,
                                      lv_color_hex(0x20242a),
                                      LV_PART_MAIN);
            lv_obj_set_style_bg_opa(s_camera_offline_label,
                                    LV_OPA_90,
                                    LV_PART_MAIN);
            lv_obj_set_style_text_color(s_camera_offline_label,
                                        lv_color_hex(0xffffff),
                                        LV_PART_MAIN);
            lv_obj_set_style_text_font(s_camera_offline_label,
                                       &lv_font_camera_status_18,
                                       LV_PART_MAIN);
            lv_obj_set_style_text_align(s_camera_offline_label,
                                        LV_TEXT_ALIGN_CENTER,
                                        LV_PART_MAIN);
            lv_obj_set_style_pad_top(s_camera_offline_label, 245,
                                     LV_PART_MAIN);
        }

        lv_label_set_text(s_camera_offline_label,
                          camera_app_offline_text(status->state));
        lv_obj_clear_flag(s_camera_offline_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(s_camera_offline_label);
    }

    s_last_camera_state = status->state;
}

static void camera_app_update_preview_from_pipeline(void)
{
    camera_pipeline_status_t status;
    int width;
    int height;
    unsigned long frame_id;

    if(!s_pipeline_started) {
        return;
    }

    camera_pipeline_get_status(&status);
    camera_app_update_camera_ui(&status);

    if(status.state != CAMERA_STATE_STREAMING || !status.camera_ready ||
       status.width <= 0 || status.height <= 0 || status.frame_size == 0U) {
        return;
    }

    if(s_preview_buf == NULL || s_preview_buf_size != status.frame_size ||
       s_preview_w != status.width || s_preview_h != status.height ||
       s_output_format != status.output_format) {
        if(camera_app_alloc_preview_buffer(status.width,
                                           status.height,
                                           status.output_format) != 0) {
            return;
        }
        camera_app_refresh_preview_image();
        camera_app_update_camera_ui(&status);
    }

    if(!camera_pipeline_has_new_frame()) {
        return;
    }

    if(camera_pipeline_copy_latest(s_preview_buf,
                                   s_preview_buf_size,
                                   &width,
                                   &height,
                                   &frame_id) != 0) {
        return;
    }

    s_preview_w = width;
    s_preview_h = height;
    camera_app_refresh_preview_image();
    camera_pipeline_mark_displayed(frame_id);
}

static void camera_app_hide_save_hint(void)
{
    if(s_ui == NULL || s_ui->screen_preview == NULL ||
       lv_screen_active() != s_ui->screen_preview ||
       s_ui->screen_preview_label_save_ok == NULL ||
       !lv_obj_is_valid(s_ui->screen_preview_label_save_ok)) {
        return;
    }

    lv_obj_add_flag(s_ui->screen_preview_label_save_ok, LV_OBJ_FLAG_HIDDEN);
}

static void camera_app_hide_save_hint_timer_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    camera_app_hide_save_hint();

    if(s_save_hint_timer != NULL) {
        lv_timer_delete(s_save_hint_timer);
        s_save_hint_timer = NULL;
    }
}

static void camera_app_show_save_hint_text(const char *text)
{
    if(s_ui == NULL || s_ui->screen_preview == NULL ||
       lv_screen_active() != s_ui->screen_preview ||
       s_ui->screen_preview_label_save_ok == NULL ||
       !lv_obj_is_valid(s_ui->screen_preview_label_save_ok)) {
        return;
    }

    lv_label_set_text(s_ui->screen_preview_label_save_ok,
                      text != NULL ? text : "");
    lv_obj_clear_flag(s_ui->screen_preview_label_save_ok, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_ui->screen_preview_label_save_ok);

    if(s_save_hint_timer != NULL) {
        lv_timer_delete(s_save_hint_timer);
        s_save_hint_timer = NULL;
    }

    s_save_hint_timer = lv_timer_create(camera_app_hide_save_hint_timer_cb,
                                        500,
                                        NULL);
}

static void camera_app_show_save_hint(void)
{
    camera_app_show_save_hint_text("Saved");
}

static void camera_app_update_save_status(void)
{
    photo_save_status_t save_status;

    photo_save_thread_get_status(&save_status);

    if(save_status.saved_count != s_last_save_saved_count) {
        char msg[128];
        photo_store_stats_t stats;

        s_last_save_saved_count = save_status.saved_count;
        if(photo_store_get_stats(&stats) == 0) {
            s_cached_photo_count = (int)stats.photo_count;
        }
        snprintf(msg,
                 sizeof(msg),
                 "saved frame %lu cost=%lums",
                 save_status.last_frame_id,
                 save_status.last_save_cost_ms);
        camera_app_set_status(msg);
        camera_app_show_save_hint();

        if(s_state == CAMERA_APP_STATE_ALBUM) {
            album_ui_refresh();
        }
    }

    if(save_status.failed_count != s_last_save_failed_count) {
        s_last_save_failed_count = save_status.failed_count;
        camera_app_set_status(save_status.last_error[0] != '\0' ?
                                  save_status.last_error :
                                  "save photo failed");
        camera_app_show_save_hint_text("Save failed");
    }
}

static void camera_app_capture_event_cb(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
        camera_app_request_capture();
    }
}

static void camera_app_attach_click_cb(lv_obj_t **attached_obj,
                                       lv_obj_t *obj,
                                       lv_event_cb_t cb)
{
    if(attached_obj == NULL || obj == NULL || cb == NULL) {
        return;
    }

    if(*attached_obj != NULL && !lv_obj_is_valid(*attached_obj)) {
        *attached_obj = NULL;
    }

    if(*attached_obj == obj) {
        return;
    }

    if(!lv_obj_is_valid(obj)) {
        return;
    }

    lv_obj_add_event_cb(obj, cb, LV_EVENT_CLICKED, NULL);
    *attached_obj = obj;
}

static void camera_app_attach_ui_events(void)
{
    lv_obj_t *active;

    if(s_ui == NULL) {
        return;
    }

    /*
     * GUI Guider owns page navigation buttons. Do not add another callback to
     * those buttons, because its generated handler may delete the current
     * screen during the same click event. We only hook business-only buttons.
     */
    active = lv_screen_active();
    if(s_ui->screen_preview != NULL &&
       lv_obj_is_valid(s_ui->screen_preview) &&
       active == s_ui->screen_preview) {
        camera_app_attach_click_cb(&s_attached_capture_btn,
                                   s_ui->screen_preview_btn_capture,
                                   camera_app_capture_event_cb);
    }

}

static void camera_app_set_label_text(lv_obj_t *label, const char *text)
{
    if(label != NULL && lv_obj_is_valid(label)) {
        lv_label_set_text(label, text != NULL ? text : "");
    }
}

static void camera_app_update_status_page(void)
{
    camera_pipeline_status_t pipe_status;
    photo_save_status_t save_status;
    char text[768];
    int photo_count;

    if(s_ui == NULL || s_ui->screen_status == NULL ||
       !lv_obj_is_valid(s_ui->screen_status)) {
        return;
    }

    camera_pipeline_get_status(&pipe_status);
    photo_save_thread_get_status(&save_status);
    photo_count = s_cached_photo_count;
    snprintf(text,
             sizeof(text),
             "相机状态: %s",
             camera_app_camera_state_text(pipe_status.state));
    camera_app_set_label_text(
        s_ui->screen_status_screen_status_label_title,
        text);

    camera_app_set_label_text(
        s_ui->screen_status_screen_status_label_device_value,
        pipe_status.device[0] != '\0' ? pipe_status.device : "--");

    snprintf(text,
             sizeof(text),
             "%s -> %s",
             camera_hal_pixel_format_name(pipe_status.input_format),
             camera_hal_output_format_name(
                 pipe_status.output_format != CAMERA_HAL_OUTPUT_UNKNOWN ?
                     pipe_status.output_format : s_output_format));
    camera_app_set_label_text(s_ui->screen_status_screen_status_label_format_value,
                              text);

    if(pipe_status.width > 0 && pipe_status.height > 0) {
        snprintf(text, sizeof(text), "%dx%d", pipe_status.width, pipe_status.height);
    }
    else {
        snprintf(text, sizeof(text), "--");
    }
    camera_app_set_label_text(s_ui->screen_status_screen_status_label_size_value,
                              text);

    if(pipe_status.fps > 0) {
        snprintf(text, sizeof(text), "%d fps", pipe_status.fps);
    }
    else {
        snprintf(text, sizeof(text), "--");
    }
    camera_app_set_label_text(s_ui->screen_status_screen_status_label_fps_value,
                              text);

    snprintf(text,
             sizeof(text),
             "cap %.1f / ui %.1f fps",
             (double)pipe_status.capture_fps,
             (double)pipe_status.display_fps);
    camera_app_set_label_text(s_ui->screen_status_screen_status_label_fps_valu,
                              text);

    snprintf(text,
             sizeof(text),
             "掉线 %lu 次  重连成功 %lu/%lu 次  连续失败 %u/%u  运行 %llu 秒",
             pipe_status.disconnect_count,
             pipe_status.reconnect_successes,
             pipe_status.reconnect_attempts,
             pipe_status.consecutive_failures,
             pipe_status.failure_threshold,
             (unsigned long long)(pipe_status.app_uptime_ms / 1000U));
    camera_app_set_label_text(
        s_ui->screen_status_screen_status_label_drop_value,
        text);

    snprintf(text,
             sizeof(text),
             "state=%s previous=%s uptime=%llus stream=%llus retry=%llums\n"
             "recovery: disconnect=%lu attempts=%lu success=%lu failures=%u/%u udev=%s events=%lu\n"
             "app=%s\n"
             "pipe: run=%d ready=%d valid=%d pending=%d frame=%lu age=%llums photos=%d\n"
             "fps: cap=%.1f ui=%.1f prod=%lu disp=%lu pdrop=%lu timeout=%lu rerr=%lu\n"
             "perf: frame=%luB read=%lums convert=%lums save=%lums scale=%s\n"
             "save: run=%d busy=%d depth=%u queued=%lu ok=%lu fail=%lu drop=%lu thumb=%lu rebuild=%lu tfail=%lu\n"
             "hal: frames=%lu drop=%lu timeout=%lu short=%lu conv_err=%lu dqerr=%lu qerr=%lu bytes=%lu\n"
             "last=%s",
             camera_pipeline_state_name(pipe_status.state),
             camera_pipeline_state_name(pipe_status.previous_state),
             (unsigned long long)(pipe_status.app_uptime_ms / 1000U),
             (unsigned long long)(pipe_status.streaming_uptime_ms / 1000U),
             (unsigned long long)pipe_status.retry_remaining_ms,
             pipe_status.disconnect_count,
             pipe_status.reconnect_attempts,
             pipe_status.reconnect_successes,
             pipe_status.consecutive_failures,
             pipe_status.failure_threshold,
             pipe_status.hotplug_active ? "active" :
                 (pipe_status.hotplug_enabled ? "fallback-scan" : "off"),
             pipe_status.hotplug_event_count,
             s_status_text[0] != '\0' ? s_status_text : "none",
             pipe_status.running,
             pipe_status.camera_ready,
             pipe_status.last_frame_valid,
             pipe_status.new_frame_pending,
             pipe_status.last_frame_id,
             (unsigned long long)pipe_status.last_frame_age_ms,
             photo_count,
             (double)pipe_status.capture_fps,
             (double)pipe_status.display_fps,
             pipe_status.produced_frames,
             pipe_status.displayed_frames,
             pipe_status.dropped_frames,
             pipe_status.timeout_count,
             pipe_status.read_error_count,
             (unsigned long)pipe_status.frame_size,
             pipe_status.last_read_cost_ms,
             pipe_status.last_convert_cost_ms,
             save_status.last_save_cost_ms,
             app_config_scale_mode_name(s_scale_mode),
             save_status.running,
             save_status.busy,
             save_status.queue_depth,
             save_status.queued_count,
             save_status.saved_count,
             save_status.failed_count,
             save_status.dropped_count,
             save_status.thumbnail_saved_count,
             save_status.thumbnail_rebuilt_count,
             save_status.thumbnail_failed_count,
             pipe_status.hal_frame_count,
             pipe_status.hal_drop_count,
             pipe_status.hal_timeout_count,
             pipe_status.hal_short_frame_count,
             pipe_status.hal_convert_error_count,
             pipe_status.hal_dqbuf_error_count,
             pipe_status.hal_qbuf_error_count,
             pipe_status.hal_last_bytesused,
             pipe_status.last_error[0] != '\0' ? pipe_status.last_error : "none");
    camera_app_set_label_text(
        s_ui->screen_status_screen_status_label_error_value,
        text);
}

void camera_app_status_screen_created(lv_ui *ui)
{
    if(ui == NULL || s_ui != ui || ui->screen_status == NULL) {
        return;
    }

    /* Fill the newly created status widgets before lv_screen_load_anim(). */
    s_status_screen_instance = ui->screen_status;
    s_last_status_tick = lv_tick_get();
    camera_app_update_status_page();
}

static void camera_app_sync_state_with_active_screen(void)
{
    lv_obj_t *active;

    if(s_ui == NULL) {
        return;
    }

    active = lv_screen_active();

    if(s_ui->screen_preview != NULL &&
       lv_obj_is_valid(s_ui->screen_preview) &&
       active == s_ui->screen_preview) {
        if(s_state != CAMERA_APP_STATE_PREVIEW) {
            if(s_state == CAMERA_APP_STATE_ALBUM) {
                album_ui_on_album_leave();
            }
            s_state = CAMERA_APP_STATE_PREVIEW;
            camera_app_hide_save_hint();
            camera_app_set_status("enter preview");
        }
    }
    else if(s_ui->screen_browse != NULL &&
            lv_obj_is_valid(s_ui->screen_browse) &&
       active == s_ui->screen_browse) {
        if(s_state != CAMERA_APP_STATE_ALBUM) {
            s_state = CAMERA_APP_STATE_ALBUM;
            album_ui_on_album_enter();
            camera_app_set_status("enter album");
        }
    }
    else if(s_ui->screen_status != NULL &&
            lv_obj_is_valid(s_ui->screen_status) &&
       active == s_ui->screen_status) {
        if(s_state != CAMERA_APP_STATE_STATUS) {
            photo_store_stats_t stats;
            if(s_state == CAMERA_APP_STATE_ALBUM) {
                album_ui_on_album_leave();
            }
            if(photo_store_get_stats(&stats) == 0) {
                s_cached_photo_count = (int)stats.photo_count;
            }
            s_state = CAMERA_APP_STATE_STATUS;
            camera_app_set_status("enter status");
        }
    }
    else if(s_state != CAMERA_APP_STATE_MAIN) {
        if(s_state == CAMERA_APP_STATE_ALBUM) {
            album_ui_on_album_leave();
        }
        s_state = CAMERA_APP_STATE_MAIN;
        camera_app_set_status("enter main");
    }
}

static void camera_app_preview_timer_cb(lv_timer_t *timer)
{
    camera_pipeline_status_t pipe_status;
    lv_obj_t *active;
    uint32_t now_tick;

    LV_UNUSED(timer);

    camera_app_sync_state_with_active_screen();
    camera_app_update_save_status();

    if(s_pipeline_started) {
        camera_pipeline_get_status(&pipe_status);
        camera_app_update_camera_ui(&pipe_status);
    }

    camera_app_attach_ui_events();

    if(s_state == CAMERA_APP_STATE_PREVIEW) {
        camera_app_update_preview_from_pipeline();
    }

    active = lv_screen_active();
    if(s_ui != NULL && s_ui->screen_status != NULL &&
       active == s_ui->screen_status) {
        now_tick = lv_tick_get();
        if(s_status_screen_instance != active) {
            /*
             * Every GUI Guider status-page rebuild starts with static
             * placeholder text. Refresh the newly active screen immediately,
             * even when s_state was already STATUS during a fast transition.
             */
            s_status_screen_instance = active;
            s_last_status_tick = now_tick;
            camera_app_update_status_page();
        }
        else if((uint32_t)(now_tick - s_last_status_tick) >=
                s_status_refresh_ms) {
            s_last_status_tick = now_tick;
            camera_app_update_status_page();
        }
    }
    else {
        s_status_screen_instance = NULL;
    }

    if(s_state == CAMERA_APP_STATE_ALBUM) {
        album_ui_tick();
    }
}

int camera_app_init_with_config(lv_ui *ui, const app_config_t *app_cfg)
{
    camera_hal_config_t cfg;
    camera_recovery_config_t recovery_cfg;
    app_config_t fallback_cfg;
    int ret;
    int store_ret;
    photo_store_config_t store_cfg;

    if(app_cfg == NULL) {
        app_config_set_defaults(&fallback_cfg);
        app_config_apply_env(&fallback_cfg);
        app_cfg = &fallback_cfg;
    }

    s_ui = ui;
    s_state = CAMERA_APP_STATE_MAIN;
    s_pipeline_started = 0;
    s_output_format = app_cfg->output_format != CAMERA_HAL_OUTPUT_UNKNOWN ?
                      app_cfg->output_format :
                      CAMERA_HAL_OUTPUT_XRGB8888;
    s_scale_mode = app_cfg->scale_mode;
    s_last_save_saved_count = 0;
    s_last_save_failed_count = 0;
    s_cached_photo_count = 0;
    s_camera_offline_label = NULL;
    s_preview_screen_instance = NULL;
    s_status_screen_instance = NULL;
    s_last_camera_state = CAMERA_STATE_CLOSED;
    s_status_refresh_ms = app_cfg->status_refresh_ms;
    s_last_status_tick = 0U;

    memset(&store_cfg, 0, sizeof(store_cfg));
    store_cfg.max_photo_count = app_cfg->photo_max_count;
    store_cfg.max_directory_bytes = app_cfg->photo_max_dir_bytes;
    store_cfg.reserve_free_bytes = app_cfg->photo_reserve_free_bytes;
    store_cfg.warning_free_bytes = app_cfg->photo_warning_free_bytes;
    store_cfg.thumbnail_width = app_cfg->thumbnail_width;
    store_cfg.thumbnail_height = app_cfg->thumbnail_height;
    store_ret = photo_store_init_ex(app_cfg->photo_dir, &store_cfg);
    if(store_ret < 0) {
        camera_app_set_status("photo dir init failed");
    }
    else {
        photo_store_stats_t stats;
        if(photo_store_get_stats(&stats) == 0) {
            s_cached_photo_count = (int)stats.photo_count;
        }
    }

    album_ui_init(ui,
                  app_cfg->photo_max_dir_bytes,
                  app_cfg->album_page_items);

    if(photo_save_thread_start() != 0) {
        camera_app_set_status("photo save thread start failed");
    }

    memset(&cfg, 0, sizeof(cfg));
    snprintf(cfg.device,
             sizeof(cfg.device),
             "%s",
             app_cfg->video_device);
    cfg.req_width = app_cfg->width;
    cfg.req_height = app_cfg->height;
    cfg.req_fps = app_cfg->fps;
    cfg.poll_timeout_ms = app_cfg->poll_timeout_ms;
    cfg.req_format = app_cfg->format;
    cfg.output_format = s_output_format;

    memset(&recovery_cfg, 0, sizeof(recovery_cfg));
    recovery_cfg.enabled = app_cfg->reconnect_enabled;
    recovery_cfg.udev_enabled = app_cfg->udev_enabled;
    recovery_cfg.read_error_threshold = app_cfg->read_error_threshold;
    recovery_cfg.frame_stale_timeout_ms = app_cfg->frame_stale_timeout_ms;
    recovery_cfg.reconnect_initial_delay_ms = app_cfg->reconnect_initial_delay_ms;
    recovery_cfg.reconnect_max_delay_ms = app_cfg->reconnect_max_delay_ms;
    recovery_cfg.device_scan_interval_ms = app_cfg->device_scan_interval_ms;
    recovery_cfg.metrics_log_interval_sec = app_cfg->metrics_log_interval_sec;

    ret = camera_app_alloc_preview_buffer(CAMERA_APP_PREVIEW_W,
                                          CAMERA_APP_PREVIEW_H,
                                          s_output_format);
    if(ret == 0) {
        ret = camera_pipeline_start_with_config(&cfg, &recovery_cfg);
    }

    if(ret != 0) {
        camera_app_set_status("camera recovery pipeline start failed");
    }
    else {
        s_pipeline_started = 1;
        camera_app_set_status("camera recovery pipeline started");
    }

    camera_app_refresh_preview_image();
    camera_app_hide_save_hint();
    camera_app_attach_ui_events();

    if(s_preview_timer == NULL) {
        s_preview_timer = lv_timer_create(camera_app_preview_timer_cb, 33, NULL);
    }

    return ret;
}

int camera_app_init(lv_ui *ui)
{
    app_config_t cfg;

    app_config_load(&cfg, NULL);
    return camera_app_init_with_config(ui, &cfg);
}

void camera_app_deinit(void)
{
    if(s_preview_timer != NULL) {
        lv_timer_delete(s_preview_timer);
        s_preview_timer = NULL;
    }

    if(s_save_hint_timer != NULL) {
        lv_timer_delete(s_save_hint_timer);
        s_save_hint_timer = NULL;
    }

    camera_pipeline_stop();
    s_pipeline_started = 0;
    photo_save_thread_stop();
    album_ui_deinit();
    photo_store_deinit();
    free(s_preview_buf);
    s_preview_buf = NULL;
    s_preview_buf_size = 0;
    s_preview_w = CAMERA_APP_PREVIEW_W;
    s_preview_h = CAMERA_APP_PREVIEW_H;

    s_ui = NULL;
    s_attached_capture_btn = NULL;
    s_camera_offline_label = NULL;
    s_preview_screen_instance = NULL;
    s_status_screen_instance = NULL;
}

void camera_app_enter_preview(void)
{
    s_state = CAMERA_APP_STATE_PREVIEW;
    camera_app_hide_save_hint();
    camera_app_set_status("enter preview");
}

void camera_app_enter_album(void)
{
    s_state = CAMERA_APP_STATE_ALBUM;
    album_ui_on_album_enter();
    camera_app_set_status("enter album");
}

void camera_app_back_to_main(void)
{
    s_state = CAMERA_APP_STATE_MAIN;
    camera_app_set_status("back to main");
}

void camera_app_request_capture(void)
{
    camera_pipeline_status_t pipe_status;
    char path[256];
    unsigned char *snapshot;
    size_t snapshot_size;
    int width = 0;
    int height = 0;
    unsigned long frame_id = 0;
    uint64_t reserved_bytes = 0U;
    photo_store_stats_t store_stats;
    photo_store_result_t store_result;
    int ret;

    if(s_state != CAMERA_APP_STATE_PREVIEW) {
        camera_app_set_status("ignore capture outside preview");
        return;
    }

    camera_pipeline_get_status(&pipe_status);
    if(!s_pipeline_started || s_preview_buf_size == 0U ||
       pipe_status.state != CAMERA_STATE_STREAMING ||
       !pipe_status.camera_ready) {
        camera_app_set_status("no camera pipeline");
        camera_app_show_save_hint_text("Camera offline");
        return;
    }

    snapshot_size = s_preview_buf_size;
    snapshot = (unsigned char *)malloc(snapshot_size);
    if(snapshot == NULL) {
        camera_app_set_status("snapshot malloc failed");
        return;
    }

    ret = camera_pipeline_copy_recent(snapshot,
                                      snapshot_size,
                                      CAMERA_PIPELINE_RECENT_FRAME_MS,
                                      &width,
                                      &height,
                                      &frame_id);
    if(ret != 0) {
        free(snapshot);
        camera_app_set_status("no valid recent frame");
        return;
    }

    store_result = photo_store_prepare_capture(width,
                                               height,
                                               s_output_format,
                                               &reserved_bytes,
                                               &store_stats);
    if(store_result != PHOTO_STORE_OK) {
        free(snapshot);
        camera_app_set_status(photo_store_result_text(store_result));
        album_ui_show_storage_dialog(store_result, &store_stats);
        return;
    }

    ret = photo_store_make_path(path, sizeof(path), frame_id);
    if(ret != 0) {
        photo_store_release_reservation(reserved_bytes);
        free(snapshot);
        camera_app_set_status("make photo path failed");
        return;
    }

    ret = photo_save_thread_submit_bmp(path,
                                       snapshot,
                                       snapshot_size,
                                       width,
                                       height,
                                       s_output_format,
                                       frame_id,
                                       reserved_bytes);
    if(ret == 0) {
        char msg[128];
        snprintf(msg, sizeof(msg), "saving frame %lu", frame_id);
        camera_app_set_status(msg);
        camera_app_show_save_hint_text("Saving...");
    }
    else {
        photo_store_release_reservation(reserved_bytes);
        free(snapshot);
        camera_app_set_status("photo save queue busy");
    }
}

void camera_app_toggle_album(void)
{
    if(s_state == CAMERA_APP_STATE_ALBUM) {
        camera_app_enter_preview();
    }
    else {
        camera_app_enter_album();
    }
}

void camera_app_show_previous(void)
{
    camera_app_set_status("album navigation is handled by album_ui");
}

void camera_app_show_next(void)
{
    camera_app_set_status("album navigation is handled by album_ui");
}

void camera_app_delete_current_photo(void)
{
    camera_app_set_status("photo deletion is handled by album_ui");
}

bool camera_app_is_album_mode(void)
{
    return s_state == CAMERA_APP_STATE_ALBUM;
}
