#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>

#include "camera_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define APP_CONFIG_PATH_ENV "CAMERA_CONFIG"
#define APP_CONFIG_PATH_DEFAULT "/etc/imx6ull-industrial-camera/camera.conf"
#define APP_CONFIG_PATH_LOCAL "./camera.conf"

#define APP_CONFIG_DEVICE_MAX 64
#define APP_CONFIG_PATH_MAX 256

typedef enum {
    APP_CONFIG_SCALE_FIT = 0,
    APP_CONFIG_SCALE_FILL,
    APP_CONFIG_SCALE_STRETCH,
} app_config_scale_mode_t;

typedef struct {
    char video_device[APP_CONFIG_DEVICE_MAX];
    char touch_device[APP_CONFIG_DEVICE_MAX];
    char fb_device[APP_CONFIG_DEVICE_MAX];
    char photo_dir[APP_CONFIG_PATH_MAX];
    int width;
    int height;
    int fps;
    int poll_timeout_ms;
    camera_hal_pixel_format_t format;
    camera_hal_output_format_t output_format;
    app_config_scale_mode_t scale_mode;
    int reconnect_enabled;
    int udev_enabled;
    unsigned int read_error_threshold;
    unsigned int frame_stale_timeout_ms;
    unsigned int reconnect_initial_delay_ms;
    unsigned int reconnect_max_delay_ms;
    unsigned int device_scan_interval_ms;
    unsigned int status_refresh_ms;
    unsigned int metrics_log_interval_sec;
    unsigned int photo_max_count;
    uint64_t photo_max_dir_bytes;
    uint64_t photo_reserve_free_bytes;
    uint64_t photo_warning_free_bytes;
    int thumbnail_width;
    int thumbnail_height;
    unsigned int album_page_items;
} app_config_t;

void app_config_set_defaults(app_config_t *cfg);
int app_config_load_file(app_config_t *cfg, const char *path);
void app_config_apply_env(app_config_t *cfg);
int app_config_load(app_config_t *cfg, const char *path);
void app_config_dump(const app_config_t *cfg);
const char *app_config_scale_mode_name(app_config_scale_mode_t mode);

#ifdef __cplusplus
}
#endif

#endif
