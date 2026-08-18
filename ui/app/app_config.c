#include "app_config.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define APP_CONFIG_WIDTH_MIN 160
#define APP_CONFIG_WIDTH_MAX 1920
#define APP_CONFIG_HEIGHT_MIN 120
#define APP_CONFIG_HEIGHT_MAX 1080
#define APP_CONFIG_FPS_MIN 1
#define APP_CONFIG_FPS_MAX 120
#define APP_CONFIG_POLL_MIN 1
#define APP_CONFIG_POLL_MAX 1000
#define APP_CONFIG_ERROR_THRESHOLD_MIN 1
#define APP_CONFIG_ERROR_THRESHOLD_MAX 100
#define APP_CONFIG_STALE_TIMEOUT_MIN 500
#define APP_CONFIG_STALE_TIMEOUT_MAX 60000
#define APP_CONFIG_RECONNECT_DELAY_MIN 100
#define APP_CONFIG_RECONNECT_DELAY_MAX 300000
#define APP_CONFIG_SCAN_INTERVAL_MIN 200
#define APP_CONFIG_SCAN_INTERVAL_MAX 60000
#define APP_CONFIG_STATUS_REFRESH_MIN 200
#define APP_CONFIG_STATUS_REFRESH_MAX 10000
#define APP_CONFIG_METRICS_INTERVAL_MIN 5
#define APP_CONFIG_METRICS_INTERVAL_MAX 3600
#define APP_CONFIG_PHOTO_COUNT_MIN 1
#define APP_CONFIG_PHOTO_COUNT_MAX 100000
#define APP_CONFIG_STORAGE_MB_MIN 1
#define APP_CONFIG_STORAGE_MB_MAX (1024 * 1024)
#define APP_CONFIG_THUMBNAIL_MIN 32
#define APP_CONFIG_THUMBNAIL_MAX 1024
#define APP_CONFIG_ALBUM_ITEMS_MIN 4
#define APP_CONFIG_ALBUM_ITEMS_MAX 8

static void app_config_copy_text(char *dst, size_t dst_size, const char *src)
{
    if(dst == NULL || dst_size == 0U) {
        return;
    }

    if(src == NULL) {
        src = "";
    }

    snprintf(dst, dst_size, "%s", src);
}

static int app_config_text_equal_ignore_case(const char *a, const char *b)
{
    if(a == NULL || b == NULL) {
        return 0;
    }

    while(*a != '\0' && *b != '\0') {
        if(tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }

    return *a == '\0' && *b == '\0';
}

static char *app_config_trim(char *text)
{
    char *end;

    if(text == NULL) {
        return NULL;
    }

    while(*text != '\0' && isspace((unsigned char)*text)) {
        text++;
    }

    end = text + strlen(text);
    while(end > text && isspace((unsigned char)end[-1])) {
        end--;
    }
    *end = '\0';

    return text;
}

static int app_config_parse_int(const char *text,
                                int min_value,
                                int max_value,
                                int old_value,
                                const char *key)
{
    char *end = NULL;
    long value;

    if(text == NULL || text[0] == '\0') {
        return old_value;
    }

    errno = 0;
    value = strtol(text, &end, 10);
    if(errno != 0 || end == text) {
        printf("[config] invalid integer for %s: %s\n", key, text);
        return old_value;
    }

    while(end != NULL && *end != '\0' && isspace((unsigned char)*end)) {
        end++;
    }

    if(end != NULL && *end != '\0') {
        printf("[config] invalid integer tail for %s: %s\n", key, text);
        return old_value;
    }

    if(value < min_value || value > max_value) {
        printf("[config] %s out of range: %ld, keep %d\n",
               key,
               value,
               old_value);
        return old_value;
    }

    return (int)value;
}

static camera_hal_pixel_format_t app_config_parse_format(
    const char *text,
    camera_hal_pixel_format_t old_value)
{
    if(text == NULL || text[0] == '\0') {
        return old_value;
    }

    if(app_config_text_equal_ignore_case(text, "AUTO")) {
        return CAMERA_HAL_PIXEL_AUTO;
    }

    if(app_config_text_equal_ignore_case(text, "YUYV")) {
        return CAMERA_HAL_PIXEL_YUYV;
    }

    if(app_config_text_equal_ignore_case(text, "MJPG") ||
       app_config_text_equal_ignore_case(text, "MJPEG")) {
        return CAMERA_HAL_PIXEL_MJPEG;
    }

    if(app_config_text_equal_ignore_case(text, "RGB565")) {
        return CAMERA_HAL_PIXEL_RGB565;
    }

    printf("[config] unsupported format: %s, keep %s\n",
           text,
           camera_hal_pixel_format_name(old_value));
    return old_value;
}

static camera_hal_output_format_t app_config_parse_output_format(
    const char *text,
    camera_hal_output_format_t old_value)
{
    if(text == NULL || text[0] == '\0') {
        return old_value;
    }

    if(app_config_text_equal_ignore_case(text, "XRGB8888") ||
       app_config_text_equal_ignore_case(text, "ARGB8888") ||
       app_config_text_equal_ignore_case(text, "RGB32")) {
        return CAMERA_HAL_OUTPUT_XRGB8888;
    }

    if(app_config_text_equal_ignore_case(text, "RGB565")) {
        return CAMERA_HAL_OUTPUT_RGB565;
    }

    printf("[config] unsupported output_format: %s, keep %s\n",
           text,
           camera_hal_output_format_name(old_value));
    return old_value;
}

static app_config_scale_mode_t app_config_parse_scale_mode(
    const char *text,
    app_config_scale_mode_t old_value)
{
    if(text == NULL || text[0] == '\0') {
        return old_value;
    }

    if(app_config_text_equal_ignore_case(text, "FIT") ||
       app_config_text_equal_ignore_case(text, "CONTAIN") ||
       app_config_text_equal_ignore_case(text, "LETTERBOX")) {
        return APP_CONFIG_SCALE_FIT;
    }

    if(app_config_text_equal_ignore_case(text, "FILL") ||
       app_config_text_equal_ignore_case(text, "COVER") ||
       app_config_text_equal_ignore_case(text, "CROP")) {
        return APP_CONFIG_SCALE_FILL;
    }

    if(app_config_text_equal_ignore_case(text, "STRETCH")) {
        return APP_CONFIG_SCALE_STRETCH;
    }

    printf("[config] unsupported scale_mode: %s, keep %s\n",
           text,
           app_config_scale_mode_name(old_value));
    return old_value;
}

const char *app_config_scale_mode_name(app_config_scale_mode_t mode)
{
    switch(mode) {
    case APP_CONFIG_SCALE_FIT:
        return "fit";
    case APP_CONFIG_SCALE_FILL:
        return "fill";
    case APP_CONFIG_SCALE_STRETCH:
        return "stretch";
    default:
        return "unknown";
    }
}

static const char *app_config_getenv_not_empty(const char *name)
{
    const char *value = getenv(name);

    if(value == NULL || value[0] == '\0') {
        return NULL;
    }

    return value;
}

void app_config_set_defaults(app_config_t *cfg)
{
    if(cfg == NULL) {
        return;
    }

    memset(cfg, 0, sizeof(*cfg));

    app_config_copy_text(cfg->video_device, sizeof(cfg->video_device), "");
    app_config_copy_text(cfg->touch_device,
                         sizeof(cfg->touch_device),
                         "/dev/input/event1");
    app_config_copy_text(cfg->fb_device, sizeof(cfg->fb_device), "/dev/fb0");
    app_config_copy_text(cfg->photo_dir,
                         sizeof(cfg->photo_dir),
                         "/mnt/data/photos");

    cfg->width = 800;
    cfg->height = 600;
    cfg->fps = 15;
    cfg->poll_timeout_ms = 10;
    cfg->format = CAMERA_HAL_PIXEL_AUTO;
    cfg->output_format = CAMERA_HAL_OUTPUT_XRGB8888;
    cfg->scale_mode = APP_CONFIG_SCALE_FIT;
    cfg->reconnect_enabled = 1;
    cfg->udev_enabled = 1;
    cfg->read_error_threshold = 3U;
    cfg->frame_stale_timeout_ms = 2000U;
    cfg->reconnect_initial_delay_ms = 3000U;
    cfg->reconnect_max_delay_ms = 30000U;
    cfg->device_scan_interval_ms = 2000U;
    cfg->status_refresh_ms = 1000U;
    cfg->metrics_log_interval_sec = 60U;
    cfg->photo_max_count = 1000U;
    cfg->photo_max_dir_bytes = 1024ULL * 1024ULL * 1024ULL;
    cfg->photo_reserve_free_bytes = 256ULL * 1024ULL * 1024ULL;
    cfg->photo_warning_free_bytes = 512ULL * 1024ULL * 1024ULL;
    cfg->thumbnail_width = 220;
    cfg->thumbnail_height = 165;
    cfg->album_page_items = 8U;
}

static void app_config_set_key_value(app_config_t *cfg,
                                     const char *key,
                                     const char *value)
{
    if(cfg == NULL || key == NULL || value == NULL) {
        return;
    }

    if(strcmp(key, "video_device") == 0) {
        app_config_copy_text(cfg->video_device,
                             sizeof(cfg->video_device),
                             value);
    }
    else if(strcmp(key, "touch_device") == 0) {
        app_config_copy_text(cfg->touch_device,
                             sizeof(cfg->touch_device),
                             value);
    }
    else if(strcmp(key, "fb_device") == 0) {
        app_config_copy_text(cfg->fb_device, sizeof(cfg->fb_device), value);
    }
    else if(strcmp(key, "photo_dir") == 0) {
        app_config_copy_text(cfg->photo_dir, sizeof(cfg->photo_dir), value);
    }
    else if(strcmp(key, "width") == 0) {
        cfg->width = app_config_parse_int(value,
                                          APP_CONFIG_WIDTH_MIN,
                                          APP_CONFIG_WIDTH_MAX,
                                          cfg->width,
                                          key);
    }
    else if(strcmp(key, "height") == 0) {
        cfg->height = app_config_parse_int(value,
                                           APP_CONFIG_HEIGHT_MIN,
                                           APP_CONFIG_HEIGHT_MAX,
                                           cfg->height,
                                           key);
    }
    else if(strcmp(key, "fps") == 0) {
        cfg->fps = app_config_parse_int(value,
                                        APP_CONFIG_FPS_MIN,
                                        APP_CONFIG_FPS_MAX,
                                        cfg->fps,
                                        key);
    }
    else if(strcmp(key, "poll_timeout_ms") == 0 ||
            strcmp(key, "poll_ms") == 0) {
        cfg->poll_timeout_ms = app_config_parse_int(value,
                                                    APP_CONFIG_POLL_MIN,
                                                    APP_CONFIG_POLL_MAX,
                                                    cfg->poll_timeout_ms,
                                                    key);
    }
    else if(strcmp(key, "format") == 0) {
        cfg->format = app_config_parse_format(value, cfg->format);
    }
    else if(strcmp(key, "output_format") == 0 ||
            strcmp(key, "display_format") == 0) {
        cfg->output_format =
            app_config_parse_output_format(value, cfg->output_format);
    }
    else if(strcmp(key, "scale_mode") == 0 ||
            strcmp(key, "display_mode") == 0) {
        cfg->scale_mode = app_config_parse_scale_mode(value,
                                                      cfg->scale_mode);
    }
    else if(strcmp(key, "reconnect_enabled") == 0) {
        cfg->reconnect_enabled = app_config_parse_int(value,
                                                       0,
                                                       1,
                                                       cfg->reconnect_enabled,
                                                       key);
    }
    else if(strcmp(key, "udev_enabled") == 0) {
        cfg->udev_enabled = app_config_parse_int(value,
                                                  0,
                                                  1,
                                                  cfg->udev_enabled,
                                                  key);
    }
    else if(strcmp(key, "read_error_threshold") == 0) {
        cfg->read_error_threshold = (unsigned int)app_config_parse_int(
            value,
            APP_CONFIG_ERROR_THRESHOLD_MIN,
            APP_CONFIG_ERROR_THRESHOLD_MAX,
            (int)cfg->read_error_threshold,
            key);
    }
    else if(strcmp(key, "frame_stale_timeout_ms") == 0) {
        cfg->frame_stale_timeout_ms = (unsigned int)app_config_parse_int(
            value,
            APP_CONFIG_STALE_TIMEOUT_MIN,
            APP_CONFIG_STALE_TIMEOUT_MAX,
            (int)cfg->frame_stale_timeout_ms,
            key);
    }
    else if(strcmp(key, "reconnect_initial_delay_ms") == 0) {
        cfg->reconnect_initial_delay_ms = (unsigned int)app_config_parse_int(
            value,
            APP_CONFIG_RECONNECT_DELAY_MIN,
            APP_CONFIG_RECONNECT_DELAY_MAX,
            (int)cfg->reconnect_initial_delay_ms,
            key);
    }
    else if(strcmp(key, "reconnect_max_delay_ms") == 0) {
        cfg->reconnect_max_delay_ms = (unsigned int)app_config_parse_int(
            value,
            APP_CONFIG_RECONNECT_DELAY_MIN,
            APP_CONFIG_RECONNECT_DELAY_MAX,
            (int)cfg->reconnect_max_delay_ms,
            key);
    }
    else if(strcmp(key, "device_scan_interval_ms") == 0) {
        cfg->device_scan_interval_ms = (unsigned int)app_config_parse_int(
            value,
            APP_CONFIG_SCAN_INTERVAL_MIN,
            APP_CONFIG_SCAN_INTERVAL_MAX,
            (int)cfg->device_scan_interval_ms,
            key);
    }
    else if(strcmp(key, "status_refresh_ms") == 0) {
        cfg->status_refresh_ms = (unsigned int)app_config_parse_int(
            value,
            APP_CONFIG_STATUS_REFRESH_MIN,
            APP_CONFIG_STATUS_REFRESH_MAX,
            (int)cfg->status_refresh_ms,
            key);
    }
    else if(strcmp(key, "metrics_log_interval_sec") == 0) {
        cfg->metrics_log_interval_sec = (unsigned int)app_config_parse_int(
            value,
            APP_CONFIG_METRICS_INTERVAL_MIN,
            APP_CONFIG_METRICS_INTERVAL_MAX,
            (int)cfg->metrics_log_interval_sec,
            key);
    }
    else if(strcmp(key, "photo_max_count") == 0) {
        cfg->photo_max_count = (unsigned int)app_config_parse_int(
            value,
            APP_CONFIG_PHOTO_COUNT_MIN,
            APP_CONFIG_PHOTO_COUNT_MAX,
            (int)cfg->photo_max_count,
            key);
    }
    else if(strcmp(key, "photo_max_dir_mb") == 0) {
        int old_mb = (int)(cfg->photo_max_dir_bytes / (1024ULL * 1024ULL));
        int mb = app_config_parse_int(value,
                                      APP_CONFIG_STORAGE_MB_MIN,
                                      APP_CONFIG_STORAGE_MB_MAX,
                                      old_mb,
                                      key);
        cfg->photo_max_dir_bytes = (uint64_t)mb * 1024ULL * 1024ULL;
    }
    else if(strcmp(key, "photo_reserve_free_mb") == 0) {
        int old_mb = (int)(cfg->photo_reserve_free_bytes / (1024ULL * 1024ULL));
        int mb = app_config_parse_int(value,
                                      APP_CONFIG_STORAGE_MB_MIN,
                                      APP_CONFIG_STORAGE_MB_MAX,
                                      old_mb,
                                      key);
        cfg->photo_reserve_free_bytes = (uint64_t)mb * 1024ULL * 1024ULL;
    }
    else if(strcmp(key, "photo_warning_free_mb") == 0) {
        int old_mb = (int)(cfg->photo_warning_free_bytes / (1024ULL * 1024ULL));
        int mb = app_config_parse_int(value,
                                      APP_CONFIG_STORAGE_MB_MIN,
                                      APP_CONFIG_STORAGE_MB_MAX,
                                      old_mb,
                                      key);
        cfg->photo_warning_free_bytes = (uint64_t)mb * 1024ULL * 1024ULL;
    }
    else if(strcmp(key, "thumbnail_width") == 0) {
        cfg->thumbnail_width = app_config_parse_int(value,
                                                     APP_CONFIG_THUMBNAIL_MIN,
                                                     APP_CONFIG_THUMBNAIL_MAX,
                                                     cfg->thumbnail_width,
                                                     key);
    }
    else if(strcmp(key, "thumbnail_height") == 0) {
        cfg->thumbnail_height = app_config_parse_int(value,
                                                      APP_CONFIG_THUMBNAIL_MIN,
                                                      APP_CONFIG_THUMBNAIL_MAX,
                                                      cfg->thumbnail_height,
                                                      key);
    }
    else if(strcmp(key, "album_page_items") == 0) {
        cfg->album_page_items = (unsigned int)app_config_parse_int(
            value,
            APP_CONFIG_ALBUM_ITEMS_MIN,
            APP_CONFIG_ALBUM_ITEMS_MAX,
            (int)cfg->album_page_items,
            key);
    }
    else {
        printf("[config] unknown key: %s\n", key);
    }
}

int app_config_load_file(app_config_t *cfg, const char *path)
{
    FILE *fp;
    char line[256];
    int line_no = 0;

    if(cfg == NULL || path == NULL || path[0] == '\0') {
        return -1;
    }

    fp = fopen(path, "r");
    if(fp == NULL) {
        return -1;
    }

    printf("[config] load file: %s\n", path);

    while(fgets(line, sizeof(line), fp) != NULL) {
        char *text;
        char *eq;
        char *key;
        char *value;

        line_no++;
        text = app_config_trim(line);
        if(text == NULL || text[0] == '\0' ||
           text[0] == '#' || text[0] == ';') {
            continue;
        }

        eq = strchr(text, '=');
        if(eq == NULL) {
            printf("[config] ignore bad line %d: %s\n", line_no, text);
            continue;
        }

        *eq = '\0';
        key = app_config_trim(text);
        value = app_config_trim(eq + 1);

        if(key == NULL || key[0] == '\0') {
            printf("[config] ignore empty key at line %d\n", line_no);
            continue;
        }

        app_config_set_key_value(cfg, key, value);
    }

    fclose(fp);
    return 0;
}

void app_config_apply_env(app_config_t *cfg)
{
    const char *value;

    if(cfg == NULL) {
        return;
    }

    value = app_config_getenv_not_empty("CAMERA_VIDEO_DEVICE");
    if(value != NULL) {
        app_config_copy_text(cfg->video_device,
                             sizeof(cfg->video_device),
                             value);
    }

    value = app_config_getenv_not_empty("LV_LINUX_EVDEV_POINTER_DEVICE");
    if(value != NULL) {
        app_config_copy_text(cfg->touch_device,
                             sizeof(cfg->touch_device),
                             value);
    }

    value = app_config_getenv_not_empty("LV_LINUX_FBDEV_DEVICE");
    if(value != NULL) {
        app_config_copy_text(cfg->fb_device, sizeof(cfg->fb_device), value);
    }

    value = app_config_getenv_not_empty("CAMERA_PHOTO_DIR");
    if(value != NULL) {
        app_config_copy_text(cfg->photo_dir, sizeof(cfg->photo_dir), value);
    }

    value = app_config_getenv_not_empty("CAMERA_WIDTH");
    if(value != NULL) {
        cfg->width = app_config_parse_int(value,
                                          APP_CONFIG_WIDTH_MIN,
                                          APP_CONFIG_WIDTH_MAX,
                                          cfg->width,
                                          "CAMERA_WIDTH");
    }

    value = app_config_getenv_not_empty("CAMERA_HEIGHT");
    if(value != NULL) {
        cfg->height = app_config_parse_int(value,
                                           APP_CONFIG_HEIGHT_MIN,
                                           APP_CONFIG_HEIGHT_MAX,
                                           cfg->height,
                                           "CAMERA_HEIGHT");
    }

    value = app_config_getenv_not_empty("CAMERA_FPS");
    if(value != NULL) {
        cfg->fps = app_config_parse_int(value,
                                        APP_CONFIG_FPS_MIN,
                                        APP_CONFIG_FPS_MAX,
                                        cfg->fps,
                                        "CAMERA_FPS");
    }

    value = app_config_getenv_not_empty("CAMERA_POLL_MS");
    if(value != NULL) {
        cfg->poll_timeout_ms = app_config_parse_int(value,
                                                    APP_CONFIG_POLL_MIN,
                                                    APP_CONFIG_POLL_MAX,
                                                    cfg->poll_timeout_ms,
                                                    "CAMERA_POLL_MS");
    }

    value = app_config_getenv_not_empty("CAMERA_FORMAT");
    if(value != NULL) {
        cfg->format = app_config_parse_format(value, cfg->format);
    }

    value = app_config_getenv_not_empty("CAMERA_OUTPUT_FORMAT");
    if(value != NULL) {
        cfg->output_format =
            app_config_parse_output_format(value, cfg->output_format);
    }

    value = app_config_getenv_not_empty("CAMERA_SCALE_MODE");
    if(value != NULL) {
        cfg->scale_mode = app_config_parse_scale_mode(value,
                                                      cfg->scale_mode);
    }

    value = app_config_getenv_not_empty("CAMERA_RECONNECT_ENABLED");
    if(value != NULL) {
        cfg->reconnect_enabled = app_config_parse_int(
            value, 0, 1, cfg->reconnect_enabled, "CAMERA_RECONNECT_ENABLED");
    }

    value = app_config_getenv_not_empty("CAMERA_UDEV_ENABLED");
    if(value != NULL) {
        cfg->udev_enabled = app_config_parse_int(
            value, 0, 1, cfg->udev_enabled, "CAMERA_UDEV_ENABLED");
    }
}

int app_config_load(app_config_t *cfg, const char *path)
{
    const char *env_path;
    int loaded = 0;

    if(cfg == NULL) {
        return -1;
    }

    app_config_set_defaults(cfg);

    if(path != NULL && path[0] != '\0') {
        if(app_config_load_file(cfg, path) == 0) {
            loaded = 1;
        }
        else {
            printf("[config] config file not found: %s\n", path);
        }
    }
    else {
        env_path = app_config_getenv_not_empty(APP_CONFIG_PATH_ENV);
        if(env_path != NULL) {
            if(app_config_load_file(cfg, env_path) == 0) {
                loaded = 1;
            }
            else {
                printf("[config] config file not found: %s\n", env_path);
            }
        }
        else if(app_config_load_file(cfg, APP_CONFIG_PATH_DEFAULT) == 0) {
            loaded = 1;
        }
        else if(app_config_load_file(cfg, APP_CONFIG_PATH_LOCAL) == 0) {
            loaded = 1;
        }
    }

    if(!loaded) {
        printf("[config] use default config, env can still override it\n");
    }

    app_config_apply_env(cfg);

    if(cfg->photo_warning_free_bytes < cfg->photo_reserve_free_bytes) {
        cfg->photo_warning_free_bytes = cfg->photo_reserve_free_bytes;
    }
    if(cfg->reconnect_max_delay_ms < cfg->reconnect_initial_delay_ms) {
        cfg->reconnect_max_delay_ms = cfg->reconnect_initial_delay_ms;
    }
    app_config_dump(cfg);

    return 0;
}

void app_config_dump(const app_config_t *cfg)
{
    if(cfg == NULL) {
        return;
    }

    printf("[config] video_device=%s\n",
           cfg->video_device[0] != '\0' ? cfg->video_device : "auto");
    printf("[config] touch_device=%s\n", cfg->touch_device);
    printf("[config] fb_device=%s\n", cfg->fb_device);
    printf("[config] photo_dir=%s\n", cfg->photo_dir);
    printf("[config] width=%d height=%d fps=%d poll=%d format=%s output=%s scale=%s\n",
           cfg->width,
           cfg->height,
           cfg->fps,
           cfg->poll_timeout_ms,
           camera_hal_pixel_format_name(cfg->format),
           camera_hal_output_format_name(cfg->output_format),
           app_config_scale_mode_name(cfg->scale_mode));
    printf("[config] recovery reconnect=%d udev=%d threshold=%u stale=%ums retry=%u..%ums scan=%ums status=%ums metrics=%us\n",
           cfg->reconnect_enabled,
           cfg->udev_enabled,
           cfg->read_error_threshold,
           cfg->frame_stale_timeout_ms,
           cfg->reconnect_initial_delay_ms,
           cfg->reconnect_max_delay_ms,
           cfg->device_scan_interval_ms,
           cfg->status_refresh_ms,
           cfg->metrics_log_interval_sec);
    printf("[config] photos max=%u dir=%lluMB reserve=%lluMB warning=%lluMB thumb=%dx%d page=%u\n",
           cfg->photo_max_count,
           (unsigned long long)(cfg->photo_max_dir_bytes / (1024ULL * 1024ULL)),
           (unsigned long long)(cfg->photo_reserve_free_bytes / (1024ULL * 1024ULL)),
           (unsigned long long)(cfg->photo_warning_free_bytes / (1024ULL * 1024ULL)),
           cfg->thumbnail_width,
           cfg->thumbnail_height,
           cfg->album_page_items);
}
