#ifndef CAMERA_HAL_H
#define CAMERA_HAL_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CAMERA_HAL_DEVICE_MAX 64
#define CAMERA_HAL_TEXT_MAX 128

#define CAMERA_HAL_READ_OK 0
#define CAMERA_HAL_READ_ERROR (-1)
#define CAMERA_HAL_READ_TIMEOUT (-2)
#define CAMERA_HAL_READ_DROPPED (-3)
#define CAMERA_HAL_READ_DISCONNECTED (-4)

typedef enum {
    CAMERA_HAL_PIXEL_UNKNOWN = 0,
    CAMERA_HAL_PIXEL_AUTO,
    CAMERA_HAL_PIXEL_YUYV,
    CAMERA_HAL_PIXEL_MJPEG,
    CAMERA_HAL_PIXEL_RGB565,
} camera_hal_pixel_format_t;

typedef enum {
    CAMERA_HAL_OUTPUT_UNKNOWN = 0,
    CAMERA_HAL_OUTPUT_XRGB8888,
    CAMERA_HAL_OUTPUT_RGB565,
} camera_hal_output_format_t;

typedef struct {
    char device[CAMERA_HAL_DEVICE_MAX];
    int req_width;
    int req_height;
    int req_fps;
    int poll_timeout_ms;
    camera_hal_pixel_format_t req_format;
    camera_hal_output_format_t output_format;
} camera_hal_config_t;

typedef struct {
    char device[CAMERA_HAL_DEVICE_MAX];
    char driver[32];
    char card[64];
    camera_hal_pixel_format_t format;
    int width;
    int height;
    int fps;
    int streaming;
    unsigned long frame_count;
    unsigned long drop_count;
    unsigned long timeout_count;
    unsigned long dqbuf_error_count;
    unsigned long qbuf_error_count;
    unsigned long short_frame_count;
    unsigned long convert_error_count;
    unsigned long last_bytesused;
    unsigned long last_convert_cost_ms;
    char last_error[CAMERA_HAL_TEXT_MAX];
} camera_hal_status_t;

/*
 * Camera HAL used by camera_app.c.
 *
 * Input:  V4L2 camera, auto/YUYV/MJPEG/RGB565 format.
 * Output: LVGL image buffer.
 *         XRGB8888 uses B, G, R, X byte order on little-endian Linux.
 *         RGB565 uses little-endian RGB565.
 */
int camera_hal_open(const char *dev_name, int width, int height, int fps);
int camera_hal_open_ex(const camera_hal_config_t *cfg);
int camera_hal_find_usable_device(const camera_hal_config_t *cfg,
                                  char *out_path,
                                  size_t out_size);
int camera_hal_read_frame(unsigned char *dst,
                          size_t dst_size,
                          int width,
                          int height,
                          camera_hal_output_format_t output_format,
                          unsigned long *out_convert_cost_ms);
int camera_hal_read_xrgb8888(unsigned char *dst, int width, int height);
void camera_hal_close(void);
void camera_hal_get_status(camera_hal_status_t *status);
void camera_hal_dump_caps(const char *dev_name);
const char *camera_hal_pixel_format_name(camera_hal_pixel_format_t format);
const char *camera_hal_output_format_name(camera_hal_output_format_t format);
size_t camera_hal_output_frame_size(int width,
                                    int height,
                                    camera_hal_output_format_t format);
int camera_hal_output_bytes_per_pixel(camera_hal_output_format_t format);

#ifdef __cplusplus
}
#endif

#endif
