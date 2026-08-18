#ifndef CAMERA_PIPELINE_H
#define CAMERA_PIPELINE_H

#include <stddef.h>
#include <stdint.h>

#include "camera_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CAMERA_PIPELINE_TEXT_MAX 160
#define CAMERA_PIPELINE_RECENT_FRAME_MS 1000U

typedef enum {
    CAMERA_STATE_CLOSED = 0,
    CAMERA_STATE_OPENING,
    CAMERA_STATE_STREAMING,
    CAMERA_STATE_ERROR,
    CAMERA_STATE_RECONNECTING,
} camera_state_t;

typedef struct {
    int enabled;
    int udev_enabled;
    unsigned int read_error_threshold;
    unsigned int frame_stale_timeout_ms;
    unsigned int reconnect_initial_delay_ms;
    unsigned int reconnect_max_delay_ms;
    unsigned int device_scan_interval_ms;
    unsigned int metrics_log_interval_sec;
} camera_recovery_config_t;

typedef struct {
    int running;
    int hotplug_enabled;
    int hotplug_active;
    camera_state_t state;
    camera_state_t previous_state;
    int camera_ready;
    int last_frame_valid;
    char device[CAMERA_HAL_DEVICE_MAX];
    char driver[32];
    char card[64];
    int width;
    int height;
    int fps;
    size_t frame_size;
    camera_hal_pixel_format_t input_format;
    camera_hal_output_format_t output_format;
    int new_frame_pending;
    unsigned long produced_frames;
    unsigned long displayed_frames;
    unsigned long dropped_frames;
    unsigned long timeout_count;
    unsigned long read_error_count;
    unsigned long disconnect_count;
    unsigned long reconnect_attempts;
    unsigned long reconnect_successes;
    unsigned long hotplug_event_count;
    unsigned int consecutive_failures;
    unsigned int failure_threshold;
    unsigned long hal_frame_count;
    unsigned long hal_drop_count;
    unsigned long hal_timeout_count;
    unsigned long hal_dqbuf_error_count;
    unsigned long hal_qbuf_error_count;
    unsigned long hal_short_frame_count;
    unsigned long hal_convert_error_count;
    unsigned long hal_last_bytesused;
    unsigned long last_read_cost_ms;
    unsigned long last_convert_cost_ms;
    unsigned long last_frame_id;
    uint64_t app_uptime_ms;
    uint64_t streaming_uptime_ms;
    uint64_t state_changed_ms;
    uint64_t last_frame_ms;
    uint64_t last_frame_age_ms;
    uint64_t retry_remaining_ms;
    float capture_fps;
    float display_fps;
    char last_error[CAMERA_PIPELINE_TEXT_MAX];
} camera_pipeline_status_t;

int camera_pipeline_start_with_config(
    const camera_hal_config_t *camera_cfg,
    const camera_recovery_config_t *recovery_cfg);
void camera_pipeline_stop(void);

int camera_pipeline_has_new_frame(void);
int camera_pipeline_copy_latest(unsigned char *dst,
                                size_t dst_size,
                                int *out_width,
                                int *out_height,
                                unsigned long *out_frame_id);
int camera_pipeline_copy_recent(unsigned char *dst,
                                size_t dst_size,
                                uint64_t max_age_ms,
                                int *out_width,
                                int *out_height,
                                unsigned long *out_frame_id);
void camera_pipeline_mark_displayed(unsigned long frame_id);
void camera_pipeline_get_status(camera_pipeline_status_t *status);
const char *camera_pipeline_state_name(camera_state_t state);

#ifdef __cplusplus
}
#endif

#endif
