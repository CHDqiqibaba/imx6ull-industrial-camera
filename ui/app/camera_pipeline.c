#include "camera_pipeline.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "camera_hal.h"
#include "camera_hotplug.h"

#define CAMERA_PIPELINE_BUFFER_COUNT 2
#define CAMERA_PIPELINE_RECONNECT_SLEEP_MS 100U

typedef struct {
    unsigned char *data;
    size_t size;
    int width;
    int height;
    unsigned long frame_id;
    uint64_t timestamp_ms;
    int valid;
} camera_pipeline_buffer_t;

static pthread_t s_capture_thread;
static pthread_mutex_t s_mutex = PTHREAD_MUTEX_INITIALIZER;
static int s_thread_created;
static int s_running;
static camera_hal_config_t s_camera_cfg;
static camera_recovery_config_t s_recovery_cfg;
static camera_pipeline_buffer_t s_buffers[CAMERA_PIPELINE_BUFFER_COUNT];
static camera_pipeline_status_t s_status;
static int s_front_index;
static int s_back_index = 1;
static int s_new_frame;
static unsigned int s_retry_delay_ms;
static uint64_t s_next_retry_ms;
static uint64_t s_next_scan_ms;
static uint64_t s_app_started_ms;
static uint64_t s_stream_started_ms;
static uint64_t s_streaming_accumulated_ms;
static uint64_t s_capture_fps_last_ms;
static unsigned long s_capture_fps_last_frames;
static uint64_t s_display_fps_last_ms;
static unsigned long s_display_fps_last_frames;
static uint64_t s_metrics_last_ms;
static unsigned long s_open_attempt_count;

static uint64_t camera_pipeline_now_ms(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL +
           (uint64_t)ts.tv_nsec / 1000000ULL;
}

static void camera_pipeline_copy_text(char *dst,
                                      size_t dst_size,
                                      const char *src)
{
    if(dst == NULL || dst_size == 0U) {
        return;
    }

    snprintf(dst, dst_size, "%s", src != NULL ? src : "");
}

const char *camera_pipeline_state_name(camera_state_t state)
{
    switch(state) {
    case CAMERA_STATE_CLOSED:
        return "CLOSED";
    case CAMERA_STATE_OPENING:
        return "OPENING";
    case CAMERA_STATE_STREAMING:
        return "STREAMING";
    case CAMERA_STATE_ERROR:
        return "ERROR";
    case CAMERA_STATE_RECONNECTING:
        return "RECONNECTING";
    default:
        return "UNKNOWN";
    }
}

static int camera_pipeline_should_run(void)
{
    int running;

    pthread_mutex_lock(&s_mutex);
    running = s_running;
    pthread_mutex_unlock(&s_mutex);

    return running;
}

static camera_state_t camera_pipeline_get_state(void)
{
    camera_state_t state;

    pthread_mutex_lock(&s_mutex);
    state = s_status.state;
    pthread_mutex_unlock(&s_mutex);

    return state;
}

static void camera_pipeline_set_state_locked(camera_state_t next,
                                             const char *reason)
{
    camera_state_t old = s_status.state;

    if(old == next) {
        if(reason != NULL && reason[0] != '\0') {
            camera_pipeline_copy_text(s_status.last_error,
                                      sizeof(s_status.last_error),
                                      reason);
        }
        return;
    }

    printf("[recovery] state %s -> %s reason=%s\n",
           camera_pipeline_state_name(old),
           camera_pipeline_state_name(next),
           reason != NULL && reason[0] != '\0' ? reason : "none");

    s_status.previous_state = old;
    s_status.state = next;
    s_status.state_changed_ms = camera_pipeline_now_ms();

    if(reason != NULL && reason[0] != '\0') {
        camera_pipeline_copy_text(s_status.last_error,
                                  sizeof(s_status.last_error),
                                  reason);
    }
}

static void camera_pipeline_sync_hal_locked(const camera_hal_status_t *hal)
{
    if(hal == NULL) {
        return;
    }

    if(hal->device[0] != '\0') {
        camera_pipeline_copy_text(s_status.device,
                                  sizeof(s_status.device),
                                  hal->device);
    }
    if(hal->driver[0] != '\0') {
        camera_pipeline_copy_text(s_status.driver,
                                  sizeof(s_status.driver),
                                  hal->driver);
    }
    if(hal->card[0] != '\0') {
        camera_pipeline_copy_text(s_status.card,
                                  sizeof(s_status.card),
                                  hal->card);
    }

    if(hal->width > 0 && hal->height > 0) {
        s_status.width = hal->width;
        s_status.height = hal->height;
    }
    if(hal->fps > 0) {
        s_status.fps = hal->fps;
    }
    if(hal->format != CAMERA_HAL_PIXEL_UNKNOWN) {
        s_status.input_format = hal->format;
    }

    s_status.hal_frame_count = hal->frame_count;
    s_status.hal_drop_count = hal->drop_count;
    s_status.hal_timeout_count = hal->timeout_count;
    s_status.hal_dqbuf_error_count = hal->dqbuf_error_count;
    s_status.hal_qbuf_error_count = hal->qbuf_error_count;
    s_status.hal_short_frame_count = hal->short_frame_count;
    s_status.hal_convert_error_count = hal->convert_error_count;
    s_status.hal_last_bytesused = hal->last_bytesused;
    s_status.last_convert_cost_ms = hal->last_convert_cost_ms;
}

static void camera_pipeline_release_buffer_array(
    camera_pipeline_buffer_t buffers[CAMERA_PIPELINE_BUFFER_COUNT])
{
    int i;

    for(i = 0; i < CAMERA_PIPELINE_BUFFER_COUNT; i++) {
        free(buffers[i].data);
        memset(&buffers[i], 0, sizeof(buffers[i]));
    }
}

static void camera_pipeline_release_buffers(void)
{
    camera_pipeline_buffer_t old[CAMERA_PIPELINE_BUFFER_COUNT];
    int i;

    memset(old, 0, sizeof(old));

    pthread_mutex_lock(&s_mutex);
    for(i = 0; i < CAMERA_PIPELINE_BUFFER_COUNT; i++) {
        old[i] = s_buffers[i];
        memset(&s_buffers[i], 0, sizeof(s_buffers[i]));
    }
    s_front_index = 0;
    s_back_index = 1;
    s_new_frame = 0;
    s_status.new_frame_pending = 0;
    s_status.last_frame_valid = 0;
    s_status.frame_size = 0U;
    pthread_mutex_unlock(&s_mutex);

    camera_pipeline_release_buffer_array(old);
}

static int camera_pipeline_resize_buffers(int width,
                                          int height,
                                          camera_hal_output_format_t format)
{
    camera_pipeline_buffer_t fresh[CAMERA_PIPELINE_BUFFER_COUNT];
    camera_pipeline_buffer_t old[CAMERA_PIPELINE_BUFFER_COUNT];
    size_t frame_size;
    int i;

    frame_size = camera_hal_output_frame_size(width, height, format);
    if(width <= 0 || height <= 0 || frame_size == 0U) {
        return -1;
    }

    memset(fresh, 0, sizeof(fresh));
    memset(old, 0, sizeof(old));

    for(i = 0; i < CAMERA_PIPELINE_BUFFER_COUNT; i++) {
        fresh[i].data = (unsigned char *)malloc(frame_size);
        if(fresh[i].data == NULL) {
            camera_pipeline_release_buffer_array(fresh);
            return -1;
        }
        memset(fresh[i].data, 0, frame_size);
        fresh[i].size = frame_size;
        fresh[i].width = width;
        fresh[i].height = height;
    }

    pthread_mutex_lock(&s_mutex);
    for(i = 0; i < CAMERA_PIPELINE_BUFFER_COUNT; i++) {
        old[i] = s_buffers[i];
        s_buffers[i] = fresh[i];
        memset(&fresh[i], 0, sizeof(fresh[i]));
    }
    s_front_index = 0;
    s_back_index = 1;
    s_new_frame = 0;
    s_status.new_frame_pending = 0;
    s_status.last_frame_valid = 0;
    s_status.width = width;
    s_status.height = height;
    s_status.frame_size = frame_size;
    s_status.output_format = format;
    pthread_mutex_unlock(&s_mutex);

    camera_pipeline_release_buffer_array(old);
    return 0;
}

static void camera_pipeline_invalidate_frames_locked(void)
{
    int i;

    for(i = 0; i < CAMERA_PIPELINE_BUFFER_COUNT; i++) {
        s_buffers[i].valid = 0;
        s_buffers[i].frame_id = 0UL;
        s_buffers[i].timestamp_ms = 0U;
    }
    s_new_frame = 0;
    s_status.new_frame_pending = 0;
    s_status.last_frame_valid = 0;
    s_status.last_frame_ms = 0U;
}

static void camera_pipeline_update_capture_fps_locked(uint64_t now_ms)
{
    if(s_capture_fps_last_ms == 0U) {
        s_capture_fps_last_ms = now_ms;
        s_capture_fps_last_frames = s_status.produced_frames;
        return;
    }

    if(now_ms - s_capture_fps_last_ms >= 1000U) {
        unsigned long diff =
            s_status.produced_frames - s_capture_fps_last_frames;

        s_status.capture_fps = (float)diff * 1000.0f /
                               (float)(now_ms - s_capture_fps_last_ms);
        s_capture_fps_last_ms = now_ms;
        s_capture_fps_last_frames = s_status.produced_frames;
    }
}

static void camera_pipeline_update_display_fps_locked(uint64_t now_ms)
{
    if(s_display_fps_last_ms == 0U) {
        s_display_fps_last_ms = now_ms;
        s_display_fps_last_frames = s_status.displayed_frames;
        return;
    }

    if(now_ms - s_display_fps_last_ms >= 1000U) {
        unsigned long diff =
            s_status.displayed_frames - s_display_fps_last_frames;

        s_status.display_fps = (float)diff * 1000.0f /
                               (float)(now_ms - s_display_fps_last_ms);
        s_display_fps_last_ms = now_ms;
        s_display_fps_last_frames = s_status.displayed_frames;
    }
}

static void camera_pipeline_increase_retry_delay(void)
{
    unsigned int next = s_retry_delay_ms * 2U;

    if(next < s_retry_delay_ms ||
       next > s_recovery_cfg.reconnect_max_delay_ms) {
        next = s_recovery_cfg.reconnect_max_delay_ms;
    }
    s_retry_delay_ms = next;
}

static void camera_pipeline_schedule_recovery(const char *reason,
                                              int count_disconnect)
{
    uint64_t now_ms = camera_pipeline_now_ms();
    camera_hal_status_t hal;
    int was_streaming;

    camera_hal_get_status(&hal);

    pthread_mutex_lock(&s_mutex);
    was_streaming = s_status.state == CAMERA_STATE_STREAMING;

    if(was_streaming && s_stream_started_ms != 0U &&
       now_ms >= s_stream_started_ms) {
        s_streaming_accumulated_ms += now_ms - s_stream_started_ms;
        s_stream_started_ms = 0U;
    }

    if(count_disconnect && was_streaming) {
        s_status.disconnect_count++;
    }

    camera_pipeline_sync_hal_locked(&hal);
    s_status.camera_ready = 0;
    s_status.capture_fps = 0.0f;
    s_status.consecutive_failures = 0U;
    camera_pipeline_invalidate_frames_locked();
    camera_pipeline_set_state_locked(CAMERA_STATE_ERROR, reason);
    pthread_mutex_unlock(&s_mutex);

    camera_hal_close();

    pthread_mutex_lock(&s_mutex);
    if(!s_running) {
        camera_pipeline_set_state_locked(CAMERA_STATE_CLOSED,
                                         "pipeline stopping");
    }
    else if(s_recovery_cfg.enabled) {
        s_next_retry_ms = now_ms + s_retry_delay_ms;
        s_next_scan_ms = now_ms + s_recovery_cfg.device_scan_interval_ms;
        camera_pipeline_set_state_locked(CAMERA_STATE_RECONNECTING,
                                         reason);
    }
    pthread_mutex_unlock(&s_mutex);
}

static int camera_pipeline_try_open(void)
{
    camera_hal_status_t hal;
    int is_reconnect;
    int ret;

    pthread_mutex_lock(&s_mutex);
    is_reconnect = s_open_attempt_count > 0UL;
    camera_pipeline_set_state_locked(CAMERA_STATE_OPENING,
                                     is_reconnect ? "retry open" :
                                                    "initial open");
    if(is_reconnect) {
        s_status.reconnect_attempts++;
    }
    pthread_mutex_unlock(&s_mutex);

    s_open_attempt_count++;
    ret = camera_hal_open_ex(&s_camera_cfg);
    camera_hal_get_status(&hal);

    if(!camera_pipeline_should_run()) {
        camera_hal_close();
        return -1;
    }

    if(ret != 0 || hal.width <= 0 || hal.height <= 0) {
        const char *reason = hal.last_error[0] != '\0' ?
                             hal.last_error : "camera open failed";

        camera_pipeline_schedule_recovery(reason, 0);
        camera_pipeline_increase_retry_delay();
        return -1;
    }

    if(camera_pipeline_resize_buffers(hal.width,
                                      hal.height,
                                      s_camera_cfg.output_format) != 0) {
        camera_pipeline_schedule_recovery(
            "pipeline frame buffer allocation failed", 0);
        camera_pipeline_increase_retry_delay();
        return -1;
    }

    pthread_mutex_lock(&s_mutex);
    camera_pipeline_sync_hal_locked(&hal);
    s_status.camera_ready = 1;
    s_status.consecutive_failures = 0U;
    s_status.last_frame_valid = 0;
    s_status.last_frame_ms = 0U;
    s_stream_started_ms = camera_pipeline_now_ms();
    s_next_retry_ms = 0U;
    s_next_scan_ms = 0U;
    s_capture_fps_last_ms = 0U;
    s_capture_fps_last_frames = s_status.produced_frames;
    camera_pipeline_copy_text(s_status.last_error,
                              sizeof(s_status.last_error),
                              "none");
    if(is_reconnect) {
        s_status.reconnect_successes++;
    }
    camera_pipeline_set_state_locked(CAMERA_STATE_STREAMING,
                                     is_reconnect ? "reconnect success" :
                                                    "open success");
    pthread_mutex_unlock(&s_mutex);

    s_retry_delay_ms = s_recovery_cfg.reconnect_initial_delay_ms;
    return 0;
}

static int camera_pipeline_event_matches_current(
    const camera_hotplug_event_t *event)
{
    int matches;

    pthread_mutex_lock(&s_mutex);
    matches = event != NULL && event->devnode[0] != '\0' &&
              s_status.device[0] != '\0' &&
              strcmp(event->devnode, s_status.device) == 0;
    pthread_mutex_unlock(&s_mutex);

    return matches;
}

static void camera_pipeline_process_hotplug_events(void)
{
    camera_hotplug_event_t event;

    while(camera_hotplug_take_event(&event)) {
        camera_state_t state = camera_pipeline_get_state();

        if(event.action == CAMERA_HOTPLUG_REMOVE &&
           state == CAMERA_STATE_STREAMING &&
           camera_pipeline_event_matches_current(&event)) {
            camera_pipeline_schedule_recovery("udev camera remove", 1);
            continue;
        }

        if((event.action == CAMERA_HOTPLUG_ADD ||
            event.action == CAMERA_HOTPLUG_CHANGE) &&
           state == CAMERA_STATE_RECONNECTING) {
            pthread_mutex_lock(&s_mutex);
            s_next_retry_ms = camera_pipeline_now_ms();
            pthread_mutex_unlock(&s_mutex);
        }
    }
}

static int camera_pipeline_frame_is_stale_locked(uint64_t now_ms)
{
    uint64_t base = s_status.last_frame_ms != 0U ?
                    s_status.last_frame_ms : s_stream_started_ms;

    return base != 0U && now_ms >= base &&
           now_ms - base >= s_recovery_cfg.frame_stale_timeout_ms;
}

static void camera_pipeline_capture_once(void)
{
    camera_hal_status_t hal;
    unsigned char *dst;
    size_t dst_size;
    int width;
    int height;
    int back;
    int ret;
    int need_recovery = 0;
    int count_disconnect = 0;
    char reason[CAMERA_PIPELINE_TEXT_MAX];
    unsigned long convert_cost_ms = 0UL;
    uint64_t read_begin_ms;
    uint64_t now_ms;

    memset(reason, 0, sizeof(reason));

    pthread_mutex_lock(&s_mutex);
    back = s_back_index;
    dst = s_buffers[back].data;
    dst_size = s_buffers[back].size;
    width = s_status.width;
    height = s_status.height;
    pthread_mutex_unlock(&s_mutex);

    if(dst == NULL || dst_size == 0U || width <= 0 || height <= 0) {
        camera_pipeline_schedule_recovery("invalid pipeline frame buffer", 0);
        return;
    }

    read_begin_ms = camera_pipeline_now_ms();
    ret = camera_hal_read_frame(dst,
                                dst_size,
                                width,
                                height,
                                s_camera_cfg.output_format,
                                &convert_cost_ms);
    now_ms = camera_pipeline_now_ms();
    camera_hal_get_status(&hal);

    pthread_mutex_lock(&s_mutex);
    camera_pipeline_sync_hal_locked(&hal);

    if(ret == CAMERA_HAL_READ_OK) {
        int old_front = s_front_index;

        if(s_new_frame) {
            s_status.dropped_frames++;
        }

        s_status.produced_frames++;
        s_status.camera_ready = 1;
        s_status.last_frame_valid = 1;
        s_status.last_frame_id = s_status.produced_frames;
        s_status.last_frame_ms = now_ms;
        s_status.last_read_cost_ms =
            (unsigned long)(now_ms - read_begin_ms);
        s_status.last_convert_cost_ms = convert_cost_ms;
        s_status.consecutive_failures = 0U;

        s_buffers[back].frame_id = s_status.produced_frames;
        s_buffers[back].timestamp_ms = now_ms;
        s_buffers[back].valid = 1;

        s_front_index = back;
        s_back_index = old_front;
        s_new_frame = 1;
        s_status.new_frame_pending = 1;
        camera_pipeline_copy_text(s_status.last_error,
                                  sizeof(s_status.last_error),
                                  "none");
        camera_pipeline_update_capture_fps_locked(now_ms);
    }
    else if(ret == CAMERA_HAL_READ_TIMEOUT) {
        s_status.timeout_count++;
        if(camera_pipeline_frame_is_stale_locked(now_ms)) {
            camera_pipeline_copy_text(reason,
                                      sizeof(reason),
                                      "no frame within stale timeout");
            need_recovery = 1;
            count_disconnect = 1;
        }
    }
    else if(ret == CAMERA_HAL_READ_DROPPED) {
        s_status.dropped_frames++;
        camera_pipeline_copy_text(s_status.last_error,
                                  sizeof(s_status.last_error),
                                  hal.last_error[0] != '\0' ?
                                      hal.last_error : "dropped frame");
    }
    else if(ret == CAMERA_HAL_READ_DISCONNECTED) {
        s_status.read_error_count++;
        camera_pipeline_copy_text(reason,
                                  sizeof(reason),
                                  hal.last_error[0] != '\0' ?
                                      hal.last_error : "camera disconnected");
        need_recovery = 1;
        count_disconnect = 1;
    }
    else {
        s_status.read_error_count++;
        s_status.consecutive_failures++;
        camera_pipeline_copy_text(s_status.last_error,
                                  sizeof(s_status.last_error),
                                  hal.last_error[0] != '\0' ?
                                      hal.last_error : "camera read error");

        if(s_status.consecutive_failures >= s_status.failure_threshold) {
            camera_pipeline_copy_text(reason,
                                      sizeof(reason),
                                      s_status.last_error);
            need_recovery = 1;
            count_disconnect = 1;
        }
    }

    pthread_mutex_unlock(&s_mutex);

    if(need_recovery) {
        camera_pipeline_schedule_recovery(reason, count_disconnect);
    }
}

static void camera_pipeline_wait_reconnect(void)
{
    char found[CAMERA_HAL_DEVICE_MAX];
    uint64_t now_ms = camera_pipeline_now_ms();
    int retry_due;
    int scan_due;

    pthread_mutex_lock(&s_mutex);
    retry_due = now_ms >= s_next_retry_ms;
    scan_due = now_ms >= s_next_scan_ms;
    if(scan_due) {
        s_next_scan_ms = now_ms + s_recovery_cfg.device_scan_interval_ms;
    }
    pthread_mutex_unlock(&s_mutex);

    if(!retry_due && scan_due) {
        memset(found, 0, sizeof(found));
        if(camera_hal_find_usable_device(&s_camera_cfg,
                                         found,
                                         sizeof(found)) == 0) {
            printf("[recovery] periodic scan found %s\n", found);
            retry_due = 1;
        }
    }

    if(retry_due) {
        pthread_mutex_lock(&s_mutex);
        camera_pipeline_set_state_locked(CAMERA_STATE_OPENING,
                                         "retry due or device found");
        pthread_mutex_unlock(&s_mutex);
        return;
    }

    usleep(CAMERA_PIPELINE_RECONNECT_SLEEP_MS * 1000U);
}

static void camera_pipeline_log_metrics_if_due(void)
{
    camera_pipeline_status_t status;
    uint64_t now_ms = camera_pipeline_now_ms();
    uint64_t interval_ms =
        (uint64_t)s_recovery_cfg.metrics_log_interval_sec * 1000ULL;

    if(interval_ms == 0U ||
       (s_metrics_last_ms != 0U &&
        now_ms - s_metrics_last_ms < interval_ms)) {
        return;
    }

    s_metrics_last_ms = now_ms;
    camera_pipeline_get_status(&status);

    printf("[metric] uptime=%llus state=%s dev=%s cap_fps=%.1f ui_fps=%.1f frames=%lu drop=%lu timeout=%lu readerr=%lu disconnect=%lu retry=%lu recovered=%lu\n",
           (unsigned long long)(status.app_uptime_ms / 1000U),
           camera_pipeline_state_name(status.state),
           status.device[0] != '\0' ? status.device : "none",
           (double)status.capture_fps,
           (double)status.display_fps,
           status.produced_frames,
           status.dropped_frames,
           status.timeout_count,
           status.read_error_count,
           status.disconnect_count,
           status.reconnect_attempts,
           status.reconnect_successes);
}

static void *camera_pipeline_thread_main(void *arg)
{
    (void)arg;

    printf("[pipeline] capture and recovery thread started\n");

    pthread_mutex_lock(&s_mutex);
    camera_pipeline_set_state_locked(CAMERA_STATE_OPENING,
                                     "pipeline started");
    pthread_mutex_unlock(&s_mutex);

    while(camera_pipeline_should_run()) {
        camera_state_t state;

        camera_pipeline_process_hotplug_events();
        state = camera_pipeline_get_state();

        switch(state) {
        case CAMERA_STATE_CLOSED:
            pthread_mutex_lock(&s_mutex);
            camera_pipeline_set_state_locked(CAMERA_STATE_OPENING,
                                             "start opening");
            pthread_mutex_unlock(&s_mutex);
            break;

        case CAMERA_STATE_OPENING:
            camera_pipeline_try_open();
            break;

        case CAMERA_STATE_STREAMING:
            camera_pipeline_capture_once();
            break;

        case CAMERA_STATE_ERROR:
            usleep(CAMERA_PIPELINE_RECONNECT_SLEEP_MS * 1000U);
            break;

        case CAMERA_STATE_RECONNECTING:
            camera_pipeline_wait_reconnect();
            break;

        default:
            camera_pipeline_schedule_recovery("invalid camera state", 0);
            break;
        }

        camera_pipeline_log_metrics_if_due();
    }

    camera_hal_close();

    pthread_mutex_lock(&s_mutex);
    if(s_status.state == CAMERA_STATE_STREAMING &&
       s_stream_started_ms != 0U) {
        uint64_t now_ms = camera_pipeline_now_ms();
        if(now_ms >= s_stream_started_ms) {
            s_streaming_accumulated_ms += now_ms - s_stream_started_ms;
        }
        s_stream_started_ms = 0U;
    }
    s_status.camera_ready = 0;
    camera_pipeline_invalidate_frames_locked();
    camera_pipeline_set_state_locked(CAMERA_STATE_CLOSED,
                                     "pipeline stopped");
    pthread_mutex_unlock(&s_mutex);

    printf("[pipeline] capture and recovery thread stopped\n");
    return NULL;
}

static void camera_pipeline_set_default_recovery_config(
    camera_recovery_config_t *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    cfg->enabled = 1;
    cfg->udev_enabled = 1;
    cfg->read_error_threshold = 3U;
    cfg->frame_stale_timeout_ms = 2000U;
    cfg->reconnect_initial_delay_ms = 3000U;
    cfg->reconnect_max_delay_ms = 30000U;
    cfg->device_scan_interval_ms = 2000U;
    cfg->metrics_log_interval_sec = 60U;
}

int camera_pipeline_start_with_config(
    const camera_hal_config_t *camera_cfg,
    const camera_recovery_config_t *recovery_cfg)
{
    camera_recovery_config_t defaults;
    int ret;

    if(camera_cfg == NULL) {
        return -1;
    }

    camera_pipeline_stop();
    camera_pipeline_set_default_recovery_config(&defaults);

    pthread_mutex_lock(&s_mutex);
    s_camera_cfg = *camera_cfg;
    s_recovery_cfg = recovery_cfg != NULL ? *recovery_cfg : defaults;

    if(s_camera_cfg.output_format == CAMERA_HAL_OUTPUT_UNKNOWN) {
        s_camera_cfg.output_format = CAMERA_HAL_OUTPUT_XRGB8888;
    }
    if(s_recovery_cfg.read_error_threshold == 0U) {
        s_recovery_cfg.read_error_threshold = defaults.read_error_threshold;
    }
    if(s_recovery_cfg.frame_stale_timeout_ms == 0U) {
        s_recovery_cfg.frame_stale_timeout_ms =
            defaults.frame_stale_timeout_ms;
    }
    if(s_recovery_cfg.reconnect_initial_delay_ms == 0U) {
        s_recovery_cfg.reconnect_initial_delay_ms =
            defaults.reconnect_initial_delay_ms;
    }
    if(s_recovery_cfg.reconnect_max_delay_ms <
       s_recovery_cfg.reconnect_initial_delay_ms) {
        s_recovery_cfg.reconnect_max_delay_ms =
            s_recovery_cfg.reconnect_initial_delay_ms;
    }
    if(s_recovery_cfg.device_scan_interval_ms == 0U) {
        s_recovery_cfg.device_scan_interval_ms =
            defaults.device_scan_interval_ms;
    }
    if(s_recovery_cfg.metrics_log_interval_sec == 0U) {
        s_recovery_cfg.metrics_log_interval_sec =
            defaults.metrics_log_interval_sec;
    }

    memset(&s_status, 0, sizeof(s_status));
    s_status.running = 1;
    s_status.state = CAMERA_STATE_CLOSED;
    s_status.previous_state = CAMERA_STATE_CLOSED;
    s_status.output_format = s_camera_cfg.output_format;
    s_status.failure_threshold = s_recovery_cfg.read_error_threshold;
    s_status.hotplug_enabled = s_recovery_cfg.udev_enabled;
    camera_pipeline_copy_text(s_status.last_error,
                              sizeof(s_status.last_error),
                              "none");

    s_front_index = 0;
    s_back_index = 1;
    s_new_frame = 0;
    s_running = 1;
    s_retry_delay_ms = s_recovery_cfg.reconnect_initial_delay_ms;
    s_next_retry_ms = 0U;
    s_next_scan_ms = 0U;
    s_app_started_ms = camera_pipeline_now_ms();
    s_stream_started_ms = 0U;
    s_streaming_accumulated_ms = 0U;
    s_capture_fps_last_ms = 0U;
    s_capture_fps_last_frames = 0UL;
    s_display_fps_last_ms = 0U;
    s_display_fps_last_frames = 0UL;
    s_metrics_last_ms = 0U;
    s_open_attempt_count = 0UL;
    pthread_mutex_unlock(&s_mutex);

    if(s_recovery_cfg.udev_enabled) {
        ret = camera_hotplug_start();
        pthread_mutex_lock(&s_mutex);
        s_status.hotplug_active = ret == 0;
        pthread_mutex_unlock(&s_mutex);
        if(ret != 0) {
            printf("[pipeline] hotplug unavailable; periodic scan is active\n");
        }
    }

    ret = pthread_create(&s_capture_thread,
                         NULL,
                         camera_pipeline_thread_main,
                         NULL);
    if(ret != 0) {
        pthread_mutex_lock(&s_mutex);
        s_running = 0;
        s_status.running = 0;
        pthread_mutex_unlock(&s_mutex);
        camera_hotplug_stop();
        fprintf(stderr, "[pipeline] pthread_create failed: %d\n", ret);
        return -1;
    }

    pthread_mutex_lock(&s_mutex);
    s_thread_created = 1;
    pthread_mutex_unlock(&s_mutex);

    return 0;
}

void camera_pipeline_stop(void)
{
    int join_needed;

    pthread_mutex_lock(&s_mutex);
    s_running = 0;
    s_status.running = 0;
    join_needed = s_thread_created;
    pthread_mutex_unlock(&s_mutex);

    if(join_needed) {
        pthread_join(s_capture_thread, NULL);
    }

    camera_hotplug_stop();
    camera_pipeline_release_buffers();

    pthread_mutex_lock(&s_mutex);
    s_thread_created = 0;
    s_status.hotplug_active = 0;
    s_status.camera_ready = 0;
    s_status.state = CAMERA_STATE_CLOSED;
    pthread_mutex_unlock(&s_mutex);
}

int camera_pipeline_has_new_frame(void)
{
    int ret;

    pthread_mutex_lock(&s_mutex);
    ret = s_new_frame;
    pthread_mutex_unlock(&s_mutex);

    return ret;
}

static int camera_pipeline_copy_locked(unsigned char *dst,
                                       size_t dst_size,
                                       uint64_t max_age_ms,
                                       int check_age,
                                       int *out_width,
                                       int *out_height,
                                       unsigned long *out_frame_id)
{
    camera_pipeline_buffer_t *frame = &s_buffers[s_front_index];
    uint64_t now_ms = camera_pipeline_now_ms();

    if(dst == NULL || s_status.state != CAMERA_STATE_STREAMING ||
       !frame->valid || frame->data == NULL || dst_size < frame->size) {
        return -1;
    }

    if(check_age &&
       (!s_status.last_frame_valid || now_ms < frame->timestamp_ms ||
        now_ms - frame->timestamp_ms > max_age_ms)) {
        return -1;
    }

    memcpy(dst, frame->data, frame->size);

    if(out_width != NULL) {
        *out_width = frame->width;
    }
    if(out_height != NULL) {
        *out_height = frame->height;
    }
    if(out_frame_id != NULL) {
        *out_frame_id = frame->frame_id;
    }

    return 0;
}

int camera_pipeline_copy_latest(unsigned char *dst,
                                size_t dst_size,
                                int *out_width,
                                int *out_height,
                                unsigned long *out_frame_id)
{
    int ret;

    pthread_mutex_lock(&s_mutex);
    ret = camera_pipeline_copy_locked(dst,
                                      dst_size,
                                      0U,
                                      0,
                                      out_width,
                                      out_height,
                                      out_frame_id);
    pthread_mutex_unlock(&s_mutex);

    return ret;
}

int camera_pipeline_copy_recent(unsigned char *dst,
                                size_t dst_size,
                                uint64_t max_age_ms,
                                int *out_width,
                                int *out_height,
                                unsigned long *out_frame_id)
{
    int ret;

    pthread_mutex_lock(&s_mutex);
    ret = camera_pipeline_copy_locked(dst,
                                      dst_size,
                                      max_age_ms,
                                      1,
                                      out_width,
                                      out_height,
                                      out_frame_id);
    pthread_mutex_unlock(&s_mutex);

    return ret;
}

void camera_pipeline_mark_displayed(unsigned long frame_id)
{
    uint64_t now_ms = camera_pipeline_now_ms();

    pthread_mutex_lock(&s_mutex);

    if(frame_id != 0UL && s_buffers[s_front_index].valid) {
        s_status.displayed_frames++;
    }
    if(s_buffers[s_front_index].frame_id == frame_id) {
        s_new_frame = 0;
        s_status.new_frame_pending = 0;
    }
    camera_pipeline_update_display_fps_locked(now_ms);

    pthread_mutex_unlock(&s_mutex);
}

void camera_pipeline_get_status(camera_pipeline_status_t *status)
{
    uint64_t now_ms;

    if(status == NULL) {
        return;
    }

    now_ms = camera_pipeline_now_ms();

    pthread_mutex_lock(&s_mutex);
    *status = s_status;

    if(now_ms >= s_app_started_ms) {
        status->app_uptime_ms = now_ms - s_app_started_ms;
    }
    status->streaming_uptime_ms = s_streaming_accumulated_ms;
    if(s_status.state == CAMERA_STATE_STREAMING &&
       s_stream_started_ms != 0U && now_ms >= s_stream_started_ms) {
        status->streaming_uptime_ms += now_ms - s_stream_started_ms;
    }
    if(s_status.last_frame_valid && now_ms >= s_status.last_frame_ms) {
        status->last_frame_age_ms = now_ms - s_status.last_frame_ms;
    }
    else {
        status->last_frame_age_ms = 0U;
    }
    if(s_status.state == CAMERA_STATE_RECONNECTING &&
       s_next_retry_ms > now_ms) {
        status->retry_remaining_ms = s_next_retry_ms - now_ms;
    }
    else {
        status->retry_remaining_ms = 0U;
    }
    pthread_mutex_unlock(&s_mutex);

    status->hotplug_active = camera_hotplug_is_running();
    status->hotplug_event_count = camera_hotplug_get_event_count();
}
