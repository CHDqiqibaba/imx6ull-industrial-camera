#include "camera_hal.h"
#include "image_convert.h"
#include "video2lcd/convert/color.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/videodev2.h>
#include <poll.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#define CAMERA_HAL_BUFFER_COUNT 4
#define CAMERA_HAL_DEFAULT_WIDTH 800
#define CAMERA_HAL_DEFAULT_HEIGHT 600
#define CAMERA_HAL_DEFAULT_FPS 15
#define CAMERA_HAL_DEFAULT_POLL_TIMEOUT_MS 10
#define CAMERA_HAL_MAX_VIDEO_INDEX 16

struct camera_hal_buffer {
    void *start;
    size_t length;
};

static int s_fd = -1;
static int s_width = 0;
static int s_height = 0;
static int s_streaming = 0;
static camera_hal_pixel_format_t s_input_format = CAMERA_HAL_PIXEL_UNKNOWN;
static int s_poll_timeout_ms = CAMERA_HAL_DEFAULT_POLL_TIMEOUT_MS;
static struct camera_hal_buffer s_buffers[CAMERA_HAL_BUFFER_COUNT];
static unsigned int s_buffer_count = 0;
static int s_color_lut_ready = 0;
static camera_hal_status_t s_status;

static int xioctl(int fd, unsigned long request, void *arg)
{
    int ret;

    do {
        ret = ioctl(fd, request, arg);
    } while(ret == -1 && errno == EINTR);

    return ret;
}

static int camera_hal_abs_int(int value)
{
    return value < 0 ? -value : value;
}

static int camera_hal_clamp_int(int value, int min_value, int max_value)
{
    if(value < min_value) {
        return min_value;
    }
    if(value > max_value) {
        return max_value;
    }
    return value;
}

static uint64_t camera_hal_now_ms(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (uint64_t)ts.tv_sec * 1000ULL +
           (uint64_t)ts.tv_nsec / 1000000ULL;
}

static void camera_hal_copy_text(char *dst, size_t dst_size, const char *src)
{
    if(dst == NULL || dst_size == 0) {
        return;
    }

    if(src == NULL) {
        src = "";
    }

    snprintf(dst, dst_size, "%s", src);
}

static void camera_hal_reset_status(void)
{
    memset(&s_status, 0, sizeof(s_status));
    s_status.format = CAMERA_HAL_PIXEL_UNKNOWN;
}

static void camera_hal_set_error(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(s_status.last_error, sizeof(s_status.last_error), fmt, ap);
    va_end(ap);

    printf("[camera_hal] %s\n", s_status.last_error);
}

const char *camera_hal_pixel_format_name(camera_hal_pixel_format_t format)
{
    switch(format) {
    case CAMERA_HAL_PIXEL_AUTO:
        return "AUTO";
    case CAMERA_HAL_PIXEL_YUYV:
        return "YUYV";
    case CAMERA_HAL_PIXEL_MJPEG:
        return "MJPEG";
    case CAMERA_HAL_PIXEL_RGB565:
        return "RGB565";
    default:
        return "UNKNOWN";
    }
}

const char *camera_hal_output_format_name(camera_hal_output_format_t format)
{
    switch(format) {
    case CAMERA_HAL_OUTPUT_XRGB8888:
        return "XRGB8888";
    case CAMERA_HAL_OUTPUT_RGB565:
        return "RGB565";
    default:
        return "UNKNOWN";
    }
}

int camera_hal_output_bytes_per_pixel(camera_hal_output_format_t format)
{
    switch(format) {
    case CAMERA_HAL_OUTPUT_RGB565:
        return 2;
    case CAMERA_HAL_OUTPUT_XRGB8888:
        return 4;
    default:
        return 0;
    }
}

size_t camera_hal_output_frame_size(int width,
                                    int height,
                                    camera_hal_output_format_t format)
{
    int bpp = camera_hal_output_bytes_per_pixel(format);

    if(width <= 0 || height <= 0 || bpp <= 0) {
        return 0U;
    }

    return (size_t)width * (size_t)height * (size_t)bpp;
}

static uint32_t camera_hal_pixel_format_to_fourcc(camera_hal_pixel_format_t format)
{
    switch(format) {
    case CAMERA_HAL_PIXEL_YUYV:
        return V4L2_PIX_FMT_YUYV;
    case CAMERA_HAL_PIXEL_MJPEG:
        return V4L2_PIX_FMT_MJPEG;
    case CAMERA_HAL_PIXEL_RGB565:
        return V4L2_PIX_FMT_RGB565;
    default:
        return V4L2_PIX_FMT_YUYV;
    }
}

static camera_hal_pixel_format_t camera_hal_fourcc_to_pixel_format(uint32_t fourcc)
{
    switch(fourcc) {
    case V4L2_PIX_FMT_YUYV:
        return CAMERA_HAL_PIXEL_YUYV;
    case V4L2_PIX_FMT_MJPEG:
        return CAMERA_HAL_PIXEL_MJPEG;
    case V4L2_PIX_FMT_RGB565:
        return CAMERA_HAL_PIXEL_RGB565;
    default:
        return CAMERA_HAL_PIXEL_UNKNOWN;
    }
}

static const char *camera_hal_fourcc_name(uint32_t fourcc, char out[5])
{
    out[0] = (char)(fourcc & 0xffU);
    out[1] = (char)((fourcc >> 8) & 0xffU);
    out[2] = (char)((fourcc >> 16) & 0xffU);
    out[3] = (char)((fourcc >> 24) & 0xffU);
    out[4] = '\0';
    return out;
}

static unsigned int camera_hal_effective_caps(const struct v4l2_capability *cap)
{
    if(cap == NULL) {
        return 0;
    }

    if(cap->capabilities & V4L2_CAP_DEVICE_CAPS) {
        return cap->device_caps;
    }

    return cap->capabilities;
}

static int camera_hal_query_capture_device(int fd,
                                           struct v4l2_capability *out_cap)
{
    struct v4l2_capability cap;
    unsigned int caps;

    memset(&cap, 0, sizeof(cap));
    if(xioctl(fd, VIDIOC_QUERYCAP, &cap) < 0) {
        return 0;
    }

    caps = camera_hal_effective_caps(&cap);
    if((caps & V4L2_CAP_VIDEO_CAPTURE) == 0) {
        return 0;
    }
    if((caps & V4L2_CAP_STREAMING) == 0) {
        return 0;
    }

    if(out_cap != NULL) {
        *out_cap = cap;
    }

    return 1;
}

static int camera_hal_is_format_supported(int fd, uint32_t fourcc)
{
    struct v4l2_fmtdesc fmtdesc;
    int enum_seen = 0;

    memset(&fmtdesc, 0, sizeof(fmtdesc));
    fmtdesc.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    for(fmtdesc.index = 0;
        xioctl(fd, VIDIOC_ENUM_FMT, &fmtdesc) == 0;
        fmtdesc.index++) {
        enum_seen = 1;
        if(fmtdesc.pixelformat == fourcc) {
            return 1;
        }
    }

    return enum_seen ? 0 : 1;
}

static int camera_hal_add_format(camera_hal_pixel_format_t *formats,
                                 int max_formats,
                                 int *count,
                                 camera_hal_pixel_format_t format)
{
    if(formats == NULL || count == NULL || *count >= max_formats ||
       format == CAMERA_HAL_PIXEL_UNKNOWN ||
       format == CAMERA_HAL_PIXEL_AUTO) {
        return -1;
    }

    for(int i = 0; i < *count; i++) {
        if(formats[i] == format) {
            return 0;
        }
    }

    formats[*count] = format;
    (*count)++;

    return 0;
}

static int camera_hal_build_format_order(const camera_hal_config_t *cfg,
                                         camera_hal_pixel_format_t *formats,
                                         int max_formats)
{
    int count = 0;
    camera_hal_pixel_format_t req = CAMERA_HAL_PIXEL_AUTO;

    if(cfg != NULL) {
        req = cfg->req_format;
    }

    if(req != CAMERA_HAL_PIXEL_UNKNOWN && req != CAMERA_HAL_PIXEL_AUTO) {
        camera_hal_add_format(formats, max_formats, &count, req);
    }

    camera_hal_add_format(formats, max_formats, &count, CAMERA_HAL_PIXEL_YUYV);
    camera_hal_add_format(formats, max_formats, &count, CAMERA_HAL_PIXEL_MJPEG);
    camera_hal_add_format(formats, max_formats, &count, CAMERA_HAL_PIXEL_RGB565);

    return count;
}

static int camera_hal_select_supported_format(int fd,
                                              const camera_hal_config_t *cfg,
                                              camera_hal_pixel_format_t *out_format)
{
    camera_hal_pixel_format_t formats[4];
    int count;

    count = camera_hal_build_format_order(cfg,
                                          formats,
                                          (int)(sizeof(formats) /
                                                sizeof(formats[0])));

    for(int i = 0; i < count; i++) {
        uint32_t fourcc = camera_hal_pixel_format_to_fourcc(formats[i]);

        if(camera_hal_is_format_supported(fd, fourcc)) {
            if(out_format != NULL) {
                *out_format = formats[i];
            }
            return 0;
        }
    }

    return -1;
}

static int camera_hal_find_device(const camera_hal_config_t *cfg,
                                  char *out_path,
                                  size_t out_size,
                                  camera_hal_pixel_format_t *out_format)
{
    for(int i = 0; i < CAMERA_HAL_MAX_VIDEO_INDEX; i++) {
        char path[32];
        int fd;
        int ok;
        camera_hal_pixel_format_t format = CAMERA_HAL_PIXEL_UNKNOWN;

        snprintf(path, sizeof(path), "/dev/video%d", i);
        fd = open(path, O_RDWR | O_NONBLOCK);
        if(fd < 0) {
            continue;
        }

        ok = camera_hal_query_capture_device(fd, NULL) &&
             camera_hal_select_supported_format(fd, cfg, &format) == 0;
        close(fd);

        if(ok) {
            camera_hal_copy_text(out_path, out_size, path);
            if(out_format != NULL) {
                *out_format = format;
            }
            return 0;
        }
    }

    return -1;
}

int camera_hal_find_usable_device(const camera_hal_config_t *cfg,
                                  char *out_path,
                                  size_t out_size)
{
    camera_hal_config_t local_cfg;
    camera_hal_pixel_format_t format = CAMERA_HAL_PIXEL_UNKNOWN;

    if(out_path == NULL || out_size == 0U) {
        return -1;
    }

    memset(&local_cfg, 0, sizeof(local_cfg));
    if(cfg != NULL) {
        local_cfg = *cfg;
    }
    if(local_cfg.req_format == CAMERA_HAL_PIXEL_UNKNOWN) {
        local_cfg.req_format = CAMERA_HAL_PIXEL_AUTO;
    }

    out_path[0] = '\0';

    if(local_cfg.device[0] != '\0') {
        int fd = open(local_cfg.device, O_RDWR | O_NONBLOCK);
        int ok = 0;

        if(fd >= 0) {
            ok = camera_hal_query_capture_device(fd, NULL) &&
                 camera_hal_select_supported_format(fd,
                                                    &local_cfg,
                                                    &format) == 0;
            close(fd);
        }

        if(!ok) {
            return -1;
        }

        camera_hal_copy_text(out_path, out_size, local_cfg.device);
        return 0;
    }

    return camera_hal_find_device(&local_cfg,
                                  out_path,
                                  out_size,
                                  &format);
}

static double camera_hal_interval_to_fps(struct v4l2_fract interval)
{
    if(interval.numerator == 0) {
        return 0.0;
    }

    return (double)interval.denominator / (double)interval.numerator;
}

static void camera_hal_print_frame_intervals(int fd,
                                             uint32_t fourcc,
                                             int width,
                                             int height)
{
    struct v4l2_frmivalenum fival;

    memset(&fival, 0, sizeof(fival));
    fival.pixel_format = fourcc;
    fival.width = (uint32_t)width;
    fival.height = (uint32_t)height;

    for(fival.index = 0;
        xioctl(fd, VIDIOC_ENUM_FRAMEINTERVALS, &fival) == 0;
        fival.index++) {
        if(fival.type == V4L2_FRMIVAL_TYPE_DISCRETE) {
            printf("[camera_hal]       fps %.1f\n",
                   camera_hal_interval_to_fps(fival.discrete));
        }
        else if(fival.type == V4L2_FRMIVAL_TYPE_STEPWISE ||
                fival.type == V4L2_FRMIVAL_TYPE_CONTINUOUS) {
            printf("[camera_hal]       fps stepwise/continuous %.1f - %.1f\n",
                   camera_hal_interval_to_fps(fival.stepwise.max),
                   camera_hal_interval_to_fps(fival.stepwise.min));
            break;
        }
    }
}

static void camera_hal_print_frame_sizes(int fd, uint32_t fourcc)
{
    struct v4l2_frmsizeenum fsize;

    memset(&fsize, 0, sizeof(fsize));
    fsize.pixel_format = fourcc;

    for(fsize.index = 0;
        xioctl(fd, VIDIOC_ENUM_FRAMESIZES, &fsize) == 0;
        fsize.index++) {
        if(fsize.type == V4L2_FRMSIZE_TYPE_DISCRETE) {
            printf("[camera_hal]     size %ux%u\n",
                   fsize.discrete.width,
                   fsize.discrete.height);
            camera_hal_print_frame_intervals(fd,
                                             fourcc,
                                             (int)fsize.discrete.width,
                                             (int)fsize.discrete.height);
        }
        else if(fsize.type == V4L2_FRMSIZE_TYPE_STEPWISE ||
                fsize.type == V4L2_FRMSIZE_TYPE_CONTINUOUS) {
            printf("[camera_hal]     size stepwise/continuous %ux%u - %ux%u step %ux%u\n",
                   fsize.stepwise.min_width,
                   fsize.stepwise.min_height,
                   fsize.stepwise.max_width,
                   fsize.stepwise.max_height,
                   fsize.stepwise.step_width,
                   fsize.stepwise.step_height);
            break;
        }
    }
}

static void camera_hal_dump_caps_fd(int fd, const char *path)
{
    struct v4l2_capability cap;
    struct v4l2_fmtdesc fmtdesc;

    memset(&cap, 0, sizeof(cap));
    if(xioctl(fd, VIDIOC_QUERYCAP, &cap) < 0) {
        printf("[camera_hal] VIDIOC_QUERYCAP failed on %s: %s\n",
               path, strerror(errno));
        return;
    }

    printf("[camera_hal] device=%s driver=%s card=%s bus=%s\n",
           path,
           cap.driver,
           cap.card,
           cap.bus_info);

    memset(&fmtdesc, 0, sizeof(fmtdesc));
    fmtdesc.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    for(fmtdesc.index = 0;
        xioctl(fd, VIDIOC_ENUM_FMT, &fmtdesc) == 0;
        fmtdesc.index++) {
        char fourcc[5];
        printf("[camera_hal]   fmt[%u] %s %s\n",
               fmtdesc.index,
               camera_hal_fourcc_name(fmtdesc.pixelformat, fourcc),
               fmtdesc.description);
        camera_hal_print_frame_sizes(fd, fmtdesc.pixelformat);
    }
}

void camera_hal_dump_caps(const char *dev_name)
{
    char selected_device[CAMERA_HAL_DEVICE_MAX];
    const char *path = dev_name;
    int fd;

    if(path == NULL || path[0] == '\0') {
        camera_hal_config_t cfg;

        memset(&cfg, 0, sizeof(cfg));
        cfg.req_format = CAMERA_HAL_PIXEL_AUTO;

        if(camera_hal_find_device(&cfg,
                                  selected_device,
                                  sizeof(selected_device),
                                  NULL) != 0) {
            printf("[camera_hal] no usable /dev/video* device found\n");
            return;
        }
        path = selected_device;
    }

    fd = open(path, O_RDWR | O_NONBLOCK);
    if(fd < 0) {
        printf("[camera_hal] open %s failed: %s\n", path, strerror(errno));
        return;
    }

    camera_hal_dump_caps_fd(fd, path);
    close(fd);
}

static int camera_hal_step_value(int target,
                                 unsigned int min_value,
                                 unsigned int max_value,
                                 unsigned int step)
{
    int value;

    if(step == 0) {
        step = 1;
    }

    value = camera_hal_clamp_int(target, (int)min_value, (int)max_value);
    value = (int)min_value + ((value - (int)min_value) / (int)step) * (int)step;

    return camera_hal_clamp_int(value, (int)min_value, (int)max_value);
}

static int camera_hal_choose_size(int fd,
                                  uint32_t fourcc,
                                  int req_width,
                                  int req_height,
                                  int *out_width,
                                  int *out_height)
{
    struct v4l2_frmsizeenum fsize;
    int best_width = req_width;
    int best_height = req_height;
    int best_score = INT_MAX;
    int have_size = 0;

    memset(&fsize, 0, sizeof(fsize));
    fsize.pixel_format = fourcc;

    for(fsize.index = 0;
        xioctl(fd, VIDIOC_ENUM_FRAMESIZES, &fsize) == 0;
        fsize.index++) {
        int width;
        int height;
        int score;

        if(fsize.type == V4L2_FRMSIZE_TYPE_DISCRETE) {
            width = (int)fsize.discrete.width;
            height = (int)fsize.discrete.height;
        }
        else if(fsize.type == V4L2_FRMSIZE_TYPE_STEPWISE ||
                fsize.type == V4L2_FRMSIZE_TYPE_CONTINUOUS) {
            width = camera_hal_step_value(req_width,
                                          fsize.stepwise.min_width,
                                          fsize.stepwise.max_width,
                                          fsize.stepwise.step_width);
            height = camera_hal_step_value(req_height,
                                           fsize.stepwise.min_height,
                                           fsize.stepwise.max_height,
                                           fsize.stepwise.step_height);
        }
        else {
            continue;
        }

        score = camera_hal_abs_int(width - req_width) +
                camera_hal_abs_int(height - req_height);
        if(width > req_width || height > req_height) {
            score += 1000000;
        }

        if(!have_size || score < best_score) {
            best_width = width;
            best_height = height;
            best_score = score;
            have_size = 1;
        }

        if(fsize.type != V4L2_FRMSIZE_TYPE_DISCRETE) {
            break;
        }
    }

    if(out_width != NULL) {
        *out_width = best_width;
    }
    if(out_height != NULL) {
        *out_height = best_height;
    }

    return have_size ? 0 : -1;
}

static int camera_hal_choose_fps(int fd,
                                 uint32_t fourcc,
                                 int width,
                                 int height,
                                 int req_fps)
{
    struct v4l2_frmivalenum fival;
    int best_fps = req_fps;
    int best_score = INT_MAX;
    int have_fps = 0;

    memset(&fival, 0, sizeof(fival));
    fival.pixel_format = fourcc;
    fival.width = (uint32_t)width;
    fival.height = (uint32_t)height;

    for(fival.index = 0;
        xioctl(fd, VIDIOC_ENUM_FRAMEINTERVALS, &fival) == 0;
        fival.index++) {
        int fps;
        int score;

        if(fival.type == V4L2_FRMIVAL_TYPE_DISCRETE) {
            if(fival.discrete.numerator == 0) {
                continue;
            }
            fps = (int)(fival.discrete.denominator / fival.discrete.numerator);
        }
        else {
            break;
        }

        score = camera_hal_abs_int(fps - req_fps);
        if(fps > req_fps) {
            score += 1000;
        }

        if(!have_fps || score < best_score) {
            best_fps = fps;
            best_score = score;
            have_fps = 1;
        }
    }

    return have_fps ? best_fps : req_fps;
}

static int camera_hal_get_actual_fps(int fd, int fallback_fps)
{
    struct v4l2_streamparm parm;
    struct v4l2_fract tpf;

    memset(&parm, 0, sizeof(parm));
    parm.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if(xioctl(fd, VIDIOC_G_PARM, &parm) < 0) {
        return fallback_fps;
    }

    tpf = parm.parm.capture.timeperframe;
    if(tpf.numerator == 0) {
        return fallback_fps;
    }

    return (int)(tpf.denominator / tpf.numerator);
}

static void yuyv_pair_to_xrgb8888(const unsigned char *src, unsigned char *dst)
{
    unsigned char y0 = src[0];
    unsigned char u = src[1];
    unsigned char y1 = src[2];
    unsigned char v = src[3];

    dst[0] = B_FROMYU(y0, u);
    dst[1] = G_FROMYUV(y0, u, v);
    dst[2] = R_FROMYV(y0, v);
    dst[3] = 0xff;

    dst[4] = B_FROMYU(y1, u);
    dst[5] = G_FROMYUV(y1, u, v);
    dst[6] = R_FROMYV(y1, v);
    dst[7] = 0xff;
}

static void yuyv_to_xrgb8888(const unsigned char *src,
                             unsigned char *dst,
                             int width,
                             int height)
{
    int pair_count = width * height / 2;

    for(int i = 0; i < pair_count; i++) {
        yuyv_pair_to_xrgb8888(src + i * 4, dst + i * 8);
    }
}

static unsigned short rgb_to_rgb565(unsigned char r,
                                    unsigned char g,
                                    unsigned char b)
{
    return (unsigned short)((((unsigned int)r >> 3) << 11) |
                            (((unsigned int)g >> 2) << 5) |
                            ((unsigned int)b >> 3));
}

static void yuyv_pair_to_rgb565(const unsigned char *src, unsigned char *dst)
{
    unsigned char y0 = src[0];
    unsigned char u = src[1];
    unsigned char y1 = src[2];
    unsigned char v = src[3];
    unsigned short c0;
    unsigned short c1;

    c0 = rgb_to_rgb565(R_FROMYV(y0, v),
                       G_FROMYUV(y0, u, v),
                       B_FROMYU(y0, u));
    c1 = rgb_to_rgb565(R_FROMYV(y1, v),
                       G_FROMYUV(y1, u, v),
                       B_FROMYU(y1, u));

    dst[0] = (unsigned char)(c0 & 0xffU);
    dst[1] = (unsigned char)((c0 >> 8) & 0xffU);
    dst[2] = (unsigned char)(c1 & 0xffU);
    dst[3] = (unsigned char)((c1 >> 8) & 0xffU);
}

static void yuyv_to_rgb565(const unsigned char *src,
                           unsigned char *dst,
                           int width,
                           int height)
{
    int pair_count = width * height / 2;

    for(int i = 0; i < pair_count; i++) {
        yuyv_pair_to_rgb565(src + i * 4, dst + i * 4);
    }
}

static void rgb565_to_xrgb8888(const unsigned char *src,
                               unsigned char *dst,
                               int width,
                               int height)
{
    int pixel_count = width * height;

    for(int i = 0; i < pixel_count; i++) {
        unsigned int color = (unsigned int)src[i * 2] |
                             ((unsigned int)src[i * 2 + 1] << 8);
        unsigned char r = (unsigned char)((color >> 11) & 0x1fU);
        unsigned char g = (unsigned char)((color >> 5) & 0x3fU);
        unsigned char b = (unsigned char)(color & 0x1fU);

        dst[i * 4 + 0] = (unsigned char)((b << 3) | (b >> 2));
        dst[i * 4 + 1] = (unsigned char)((g << 2) | (g >> 4));
        dst[i * 4 + 2] = (unsigned char)((r << 3) | (r >> 2));
        dst[i * 4 + 3] = 0xffU;
    }
}

static void camera_hal_release_buffers(void)
{
    for(unsigned int i = 0; i < s_buffer_count; i++) {
        if(s_buffers[i].start != NULL && s_buffers[i].start != MAP_FAILED) {
            munmap(s_buffers[i].start, s_buffers[i].length);
        }
        s_buffers[i].start = NULL;
        s_buffers[i].length = 0;
    }
    s_buffer_count = 0;
}

int camera_hal_open(const char *dev_name, int width, int height, int fps)
{
    camera_hal_config_t cfg;

    memset(&cfg, 0, sizeof(cfg));
    if(dev_name != NULL) {
        camera_hal_copy_text(cfg.device, sizeof(cfg.device), dev_name);
    }
    cfg.req_width = width;
    cfg.req_height = height;
    cfg.req_fps = fps;
    cfg.poll_timeout_ms = CAMERA_HAL_DEFAULT_POLL_TIMEOUT_MS;
    cfg.req_format = CAMERA_HAL_PIXEL_AUTO;
    cfg.output_format = CAMERA_HAL_OUTPUT_XRGB8888;

    return camera_hal_open_ex(&cfg);
}

int camera_hal_open_ex(const camera_hal_config_t *cfg)
{
    camera_hal_config_t local_cfg;
    struct v4l2_capability cap;
    struct v4l2_format fmt;
    struct v4l2_streamparm parm;
    struct v4l2_requestbuffers req;
    enum v4l2_buf_type type;
    char selected_device[CAMERA_HAL_DEVICE_MAX];
    uint32_t fourcc;
    camera_hal_pixel_format_t selected_format = CAMERA_HAL_PIXEL_UNKNOWN;
    camera_hal_pixel_format_t actual_format = CAMERA_HAL_PIXEL_UNKNOWN;
    int chosen_width;
    int chosen_height;
    int chosen_fps;
    int actual_fps;

    memset(&local_cfg, 0, sizeof(local_cfg));
    if(cfg != NULL) {
        local_cfg = *cfg;
    }

    if(local_cfg.req_width <= 0) {
        local_cfg.req_width = CAMERA_HAL_DEFAULT_WIDTH;
    }
    if(local_cfg.req_height <= 0) {
        local_cfg.req_height = CAMERA_HAL_DEFAULT_HEIGHT;
    }
    if(local_cfg.req_fps <= 0) {
        local_cfg.req_fps = CAMERA_HAL_DEFAULT_FPS;
    }
    if(local_cfg.poll_timeout_ms <= 0) {
        local_cfg.poll_timeout_ms = CAMERA_HAL_DEFAULT_POLL_TIMEOUT_MS;
    }
    if(local_cfg.req_format == CAMERA_HAL_PIXEL_UNKNOWN) {
        local_cfg.req_format = CAMERA_HAL_PIXEL_AUTO;
    }
    if(local_cfg.output_format == CAMERA_HAL_OUTPUT_UNKNOWN) {
        local_cfg.output_format = CAMERA_HAL_OUTPUT_XRGB8888;
    }

    camera_hal_close();
    camera_hal_reset_status();
    s_input_format = CAMERA_HAL_PIXEL_UNKNOWN;

    s_poll_timeout_ms = local_cfg.poll_timeout_ms;
    memset(selected_device, 0, sizeof(selected_device));

    if(local_cfg.device[0] != '\0') {
        camera_hal_copy_text(selected_device,
                             sizeof(selected_device),
                             local_cfg.device);
    }
    else {
        const char *env_device = getenv("CAMERA_VIDEO_DEVICE");
        if(env_device != NULL && env_device[0] != '\0') {
            camera_hal_copy_text(selected_device,
                                 sizeof(selected_device),
                                 env_device);
        }
        else if(camera_hal_find_device(&local_cfg,
                                       selected_device,
                                       sizeof(selected_device),
                                       &selected_format) != 0) {
            camera_hal_set_error("no usable /dev/video* capture device found");
            return -1;
        }
    }

    if(selected_format == CAMERA_HAL_PIXEL_UNKNOWN) {
        /*
         * Explicit device path: query it after open and select the best format
         * from the requested order.
         */
        selected_format = local_cfg.req_format;
    }

    initLut();
    s_color_lut_ready = 1;

    s_fd = open(selected_device, O_RDWR | O_NONBLOCK);
    if(s_fd < 0) {
        camera_hal_set_error("open %s failed: %s",
                             selected_device,
                             strerror(errno));
        camera_hal_close();
        return -1;
    }

    memset(&cap, 0, sizeof(cap));
    if(!camera_hal_query_capture_device(s_fd, &cap)) {
        camera_hal_set_error("%s is not a streaming video capture device",
                             selected_device);
        camera_hal_close();
        return -1;
    }

    camera_hal_copy_text(s_status.device,
                         sizeof(s_status.device),
                         selected_device);
    camera_hal_copy_text(s_status.driver,
                         sizeof(s_status.driver),
                         (const char *)cap.driver);
    camera_hal_copy_text(s_status.card,
                         sizeof(s_status.card),
                         (const char *)cap.card);

    camera_hal_dump_caps_fd(s_fd, selected_device);

    if(camera_hal_select_supported_format(s_fd,
                                          &local_cfg,
                                          &selected_format) != 0) {
        camera_hal_set_error("%s does not support YUYV/MJPEG/RGB565",
                             selected_device);
        camera_hal_close();
        return -1;
    }

    fourcc = camera_hal_pixel_format_to_fourcc(selected_format);
    printf("[camera_hal] selected input format candidate: %s\n",
           camera_hal_pixel_format_name(selected_format));

    chosen_width = local_cfg.req_width;
    chosen_height = local_cfg.req_height;
    camera_hal_choose_size(s_fd,
                           fourcc,
                           local_cfg.req_width,
                           local_cfg.req_height,
                           &chosen_width,
                           &chosen_height);
    chosen_fps = camera_hal_choose_fps(s_fd,
                                       fourcc,
                                       chosen_width,
                                       chosen_height,
                                       local_cfg.req_fps);

    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = (unsigned int)chosen_width;
    fmt.fmt.pix.height = (unsigned int)chosen_height;
    fmt.fmt.pix.pixelformat = fourcc;
    fmt.fmt.pix.field = V4L2_FIELD_ANY;

    if(xioctl(s_fd, VIDIOC_S_FMT, &fmt) < 0) {
        char fourcc_text[5];
        camera_hal_set_error("VIDIOC_S_FMT %s %dx%d failed: %s",
                             camera_hal_fourcc_name(fourcc, fourcc_text),
                             chosen_width,
                             chosen_height,
                             strerror(errno));
        camera_hal_close();
        return -1;
    }

    actual_format = camera_hal_fourcc_to_pixel_format(fmt.fmt.pix.pixelformat);
    if(actual_format == CAMERA_HAL_PIXEL_UNKNOWN) {
        char want[5];
        char got[5];
        camera_hal_set_error("camera changed format from %s to unsupported %s",
                             camera_hal_fourcc_name(fourcc, want),
                             camera_hal_fourcc_name(fmt.fmt.pix.pixelformat, got));
        camera_hal_close();
        return -1;
    }
    if(fmt.fmt.pix.pixelformat != fourcc) {
        char want[5];
        char got[5];
        printf("[camera_hal] camera adjusted format from %s to %s\n",
               camera_hal_fourcc_name(fourcc, want),
               camera_hal_fourcc_name(fmt.fmt.pix.pixelformat, got));
        fourcc = fmt.fmt.pix.pixelformat;
        selected_format = actual_format;
    }

    s_width = (int)fmt.fmt.pix.width;
    s_height = (int)fmt.fmt.pix.height;

    memset(&parm, 0, sizeof(parm));
    parm.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    parm.parm.capture.timeperframe.numerator = 1;
    parm.parm.capture.timeperframe.denominator = (unsigned int)chosen_fps;

    if(xioctl(s_fd, VIDIOC_S_PARM, &parm) < 0) {
        camera_hal_set_error("VIDIOC_S_PARM %d fps failed: %s",
                             chosen_fps,
                             strerror(errno));
    }
    actual_fps = camera_hal_get_actual_fps(s_fd, chosen_fps);

    memset(&req, 0, sizeof(req));
    req.count = CAMERA_HAL_BUFFER_COUNT;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;

    if(xioctl(s_fd, VIDIOC_REQBUFS, &req) < 0) {
        camera_hal_set_error("VIDIOC_REQBUFS failed: %s", strerror(errno));
        camera_hal_close();
        return -1;
    }

    if(req.count < 2) {
        camera_hal_set_error("insufficient mmap buffers: %u", req.count);
        camera_hal_close();
        return -1;
    }

    s_buffer_count = req.count;
    if(s_buffer_count > CAMERA_HAL_BUFFER_COUNT) {
        s_buffer_count = CAMERA_HAL_BUFFER_COUNT;
    }

    for(unsigned int i = 0; i < s_buffer_count; i++) {
        struct v4l2_buffer buf;

        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;

        if(xioctl(s_fd, VIDIOC_QUERYBUF, &buf) < 0) {
            camera_hal_set_error("VIDIOC_QUERYBUF failed: %s", strerror(errno));
            camera_hal_close();
            return -1;
        }

        s_buffers[i].length = buf.length;
        s_buffers[i].start = mmap(NULL, buf.length, PROT_READ | PROT_WRITE,
                                  MAP_SHARED, s_fd, buf.m.offset);
        if(s_buffers[i].start == MAP_FAILED) {
            camera_hal_set_error("mmap failed: %s", strerror(errno));
            camera_hal_close();
            return -1;
        }
    }

    for(unsigned int i = 0; i < s_buffer_count; i++) {
        struct v4l2_buffer buf;

        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;

        if(xioctl(s_fd, VIDIOC_QBUF, &buf) < 0) {
            camera_hal_set_error("VIDIOC_QBUF failed: %s", strerror(errno));
            camera_hal_close();
            return -1;
        }
    }

    type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if(xioctl(s_fd, VIDIOC_STREAMON, &type) < 0) {
        camera_hal_set_error("VIDIOC_STREAMON failed: %s", strerror(errno));
        camera_hal_close();
        return -1;
    }

    s_streaming = 1;
    s_input_format = selected_format;
    s_status.format = selected_format;
    s_status.width = s_width;
    s_status.height = s_height;
    s_status.fps = actual_fps;
    s_status.streaming = 1;

    printf("[camera_hal] opened %s %s %dx%d fps=%d poll=%dms buffers=%u\n",
           s_status.device,
           camera_hal_pixel_format_name(s_status.format),
           s_status.width,
           s_status.height,
           s_status.fps,
           s_poll_timeout_ms,
           s_buffer_count);

    return 0;
}

static int camera_hal_convert_frame(const unsigned char *src,
                                    size_t src_size,
                                    unsigned char *dst,
                                    size_t dst_size,
                                    int width,
                                    int height,
                                    camera_hal_pixel_format_t input_format,
                                    camera_hal_output_format_t output_format)
{
    size_t expected_raw_bytes;

    if(src == NULL || dst == NULL || width <= 0 || height <= 0) {
        return -1;
    }

    switch(input_format) {
    case CAMERA_HAL_PIXEL_YUYV:
        expected_raw_bytes = (size_t)width * (size_t)height * 2U;
        if(src_size < expected_raw_bytes) {
            return -1;
        }
        if(output_format == CAMERA_HAL_OUTPUT_RGB565) {
            if(dst_size < camera_hal_output_frame_size(width,
                                                       height,
                                                       output_format)) {
                return -1;
            }
            yuyv_to_rgb565(src, dst, width, height);
            return 0;
        }
        if(output_format == CAMERA_HAL_OUTPUT_XRGB8888) {
            if(dst_size < camera_hal_output_frame_size(width,
                                                       height,
                                                       output_format)) {
                return -1;
            }
            yuyv_to_xrgb8888(src, dst, width, height);
            return 0;
        }
        break;

    case CAMERA_HAL_PIXEL_MJPEG:
        if(src_size == 0U) {
            return -1;
        }
        if(output_format == CAMERA_HAL_OUTPUT_RGB565) {
            return image_convert_mjpeg_to_rgb565(src,
                                                 src_size,
                                                 dst,
                                                 dst_size,
                                                 width,
                                                 height);
        }
        if(output_format == CAMERA_HAL_OUTPUT_XRGB8888) {
            return image_convert_mjpeg_to_xrgb8888(src,
                                                   src_size,
                                                   dst,
                                                   dst_size,
                                                   width,
                                                   height);
        }
        break;

    case CAMERA_HAL_PIXEL_RGB565:
        expected_raw_bytes = (size_t)width * (size_t)height * 2U;
        if(src_size < expected_raw_bytes) {
            return -1;
        }
        if(output_format == CAMERA_HAL_OUTPUT_RGB565) {
            if(dst_size < expected_raw_bytes) {
                return -1;
            }
            memcpy(dst, src, expected_raw_bytes);
            return 0;
        }
        if(output_format == CAMERA_HAL_OUTPUT_XRGB8888) {
            if(dst_size < camera_hal_output_frame_size(width,
                                                       height,
                                                       output_format)) {
                return -1;
            }
            rgb565_to_xrgb8888(src, dst, width, height);
            return 0;
        }
        break;

    default:
        break;
    }

    return -1;
}

int camera_hal_read_frame(unsigned char *dst,
                          size_t dst_size,
                          int width,
                          int height,
                          camera_hal_output_format_t output_format,
                          unsigned long *out_convert_cost_ms)
{
    struct pollfd pfd;
    struct v4l2_buffer buf;
    int ret;
    int result = CAMERA_HAL_READ_ERROR;
    int need_requeue = 0;
    size_t expected_bytes;
    size_t min_bytes;
    uint64_t convert_begin_ms;
    uint64_t convert_end_ms;

    if(out_convert_cost_ms != NULL) {
        *out_convert_cost_ms = 0UL;
    }

    if(output_format == CAMERA_HAL_OUTPUT_UNKNOWN) {
        output_format = CAMERA_HAL_OUTPUT_XRGB8888;
    }

    if(dst == NULL || width <= 0 || height <= 0) {
        return CAMERA_HAL_READ_ERROR;
    }

    min_bytes = camera_hal_output_frame_size(width, height, output_format);
    if(min_bytes == 0U || dst_size < min_bytes) {
        camera_hal_set_error("dst buffer too small: dst=%lu expected=%lu output=%s",
                             (unsigned long)dst_size,
                             (unsigned long)min_bytes,
                             camera_hal_output_format_name(output_format));
        return CAMERA_HAL_READ_ERROR;
    }

    if(s_fd < 0 || !s_streaming) {
        return CAMERA_HAL_READ_ERROR;
    }

    if(width != s_width || height != s_height) {
        camera_hal_set_error("read size mismatch: dst=%dx%d camera=%dx%d",
                             width,
                             height,
                             s_width,
                             s_height);
        return CAMERA_HAL_READ_ERROR;
    }

    memset(&pfd, 0, sizeof(pfd));
    pfd.fd = s_fd;
    pfd.events = POLLIN;

    ret = poll(&pfd, 1, s_poll_timeout_ms);
    if(ret == 0) {
        s_status.timeout_count++;
        return CAMERA_HAL_READ_TIMEOUT;
    }
    if(ret < 0) {
        int saved_errno = errno;

        if(saved_errno == EINTR) {
            s_status.timeout_count++;
            return CAMERA_HAL_READ_TIMEOUT;
        }
        s_status.dqbuf_error_count++;
        camera_hal_set_error("poll failed: %s", strerror(saved_errno));
        return (saved_errno == ENODEV || saved_errno == ENXIO) ?
               CAMERA_HAL_READ_DISCONNECTED : CAMERA_HAL_READ_ERROR;
    }

    if(pfd.revents & (POLLHUP | POLLNVAL)) {
        s_status.dqbuf_error_count++;
        camera_hal_set_error("camera disconnected, poll revents=0x%x",
                             pfd.revents);
        return CAMERA_HAL_READ_DISCONNECTED;
    }

    if(pfd.revents & POLLERR) {
        s_status.dqbuf_error_count++;
        camera_hal_set_error("camera poll error, revents=0x%x", pfd.revents);
        return CAMERA_HAL_READ_ERROR;
    }

    if((pfd.revents & POLLIN) == 0) {
        s_status.timeout_count++;
        return CAMERA_HAL_READ_TIMEOUT;
    }

    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;

    if(xioctl(s_fd, VIDIOC_DQBUF, &buf) < 0) {
        int saved_errno = errno;

        if(saved_errno == EAGAIN || saved_errno == EINTR) {
            s_status.timeout_count++;
            return CAMERA_HAL_READ_TIMEOUT;
        }
        s_status.dqbuf_error_count++;
        camera_hal_set_error("VIDIOC_DQBUF failed: %s",
                             strerror(saved_errno));
        return (saved_errno == ENODEV || saved_errno == ENXIO) ?
               CAMERA_HAL_READ_DISCONNECTED : CAMERA_HAL_READ_ERROR;
    }

    need_requeue = 1;

    if(buf.index >= s_buffer_count) {
        s_status.drop_count++;
        camera_hal_set_error("invalid buffer index %u", buf.index);
        result = CAMERA_HAL_READ_DROPPED;
        goto out_requeue;
    }

    s_status.last_bytesused = buf.bytesused;

    if(s_input_format == CAMERA_HAL_PIXEL_MJPEG) {
        expected_bytes = 1U;
    }
    else {
        expected_bytes = (size_t)s_width * (size_t)s_height * 2U;
    }

    if(buf.bytesused < expected_bytes ||
       (size_t)buf.bytesused > s_buffers[buf.index].length) {
        s_status.short_frame_count++;
        s_status.drop_count++;
        camera_hal_set_error("bad frame: bytesused=%u expected>=%lu mmap=%lu",
                             buf.bytesused,
                             (unsigned long)expected_bytes,
                             (unsigned long)s_buffers[buf.index].length);
        result = CAMERA_HAL_READ_DROPPED;
        goto out_requeue;
    }

    convert_begin_ms = camera_hal_now_ms();
    if(camera_hal_convert_frame((const unsigned char *)s_buffers[buf.index].start,
                                (size_t)buf.bytesused,
                                dst,
                                dst_size,
                                s_width,
                                s_height,
                                s_input_format,
                                output_format) != 0) {
        s_status.convert_error_count++;
        s_status.drop_count++;
        camera_hal_set_error("convert %s to %s failed",
                             camera_hal_pixel_format_name(s_input_format),
                             camera_hal_output_format_name(output_format));
        result = CAMERA_HAL_READ_DROPPED;
        goto out_requeue;
    }
    convert_end_ms = camera_hal_now_ms();

    s_status.last_convert_cost_ms =
        (unsigned long)(convert_end_ms - convert_begin_ms);
    if(out_convert_cost_ms != NULL) {
        *out_convert_cost_ms = s_status.last_convert_cost_ms;
    }

    s_status.frame_count++;
    result = CAMERA_HAL_READ_OK;

out_requeue:
    if(need_requeue) {
        if(xioctl(s_fd, VIDIOC_QBUF, &buf) < 0) {
            int saved_errno = errno;

            s_status.qbuf_error_count++;
            camera_hal_set_error("VIDIOC_QBUF failed after read: %s",
                                 strerror(saved_errno));
            result = (saved_errno == ENODEV || saved_errno == ENXIO) ?
                     CAMERA_HAL_READ_DISCONNECTED : CAMERA_HAL_READ_ERROR;
        }
    }

    return result;
}

int camera_hal_read_xrgb8888(unsigned char *dst, int width, int height)
{
    return camera_hal_read_frame(dst,
                                 camera_hal_output_frame_size(width,
                                                              height,
                                                              CAMERA_HAL_OUTPUT_XRGB8888),
                                 width,
                                 height,
                                 CAMERA_HAL_OUTPUT_XRGB8888,
                                 NULL);
}

void camera_hal_close(void)
{
    if(s_fd >= 0 && s_streaming) {
        enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        if(xioctl(s_fd, VIDIOC_STREAMOFF, &type) < 0) {
            camera_hal_set_error("VIDIOC_STREAMOFF failed: %s",
                                 strerror(errno));
        }
        s_streaming = 0;
        s_status.streaming = 0;
    }

    camera_hal_release_buffers();

    if(s_fd >= 0) {
        close(s_fd);
        s_fd = -1;
    }

    if(s_color_lut_ready) {
        freeLut();
        s_color_lut_ready = 0;
    }

    s_width = 0;
    s_height = 0;
    s_input_format = CAMERA_HAL_PIXEL_UNKNOWN;
}

void camera_hal_get_status(camera_hal_status_t *status)
{
    if(status == NULL) {
        return;
    }

    *status = s_status;
}
