#include "image_convert.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lvgl/src/libs/tjpgd/tjpgd.h"

#define IMAGE_CONVERT_TJPGD_WORKBUF_SIZE 4096U

typedef enum {
    IMAGE_CONVERT_OUTPUT_XRGB8888 = 0,
    IMAGE_CONVERT_OUTPUT_RGB565,
} image_convert_output_t;

typedef struct {
    const unsigned char *jpg;
    size_t jpg_size;
    size_t pos;
    unsigned char *dst;
    size_t dst_size;
    int width;
    int height;
    image_convert_output_t output;
} image_convert_mjpeg_ctx_t;

static size_t image_convert_mjpeg_input(JDEC *jd, uint8_t *buff, size_t ndata)
{
    image_convert_mjpeg_ctx_t *ctx = (image_convert_mjpeg_ctx_t *)jd->device;
    size_t remain;
    size_t ncopy;

    if(ctx == NULL || ctx->jpg == NULL || ctx->pos > ctx->jpg_size) {
        return 0;
    }

    remain = ctx->jpg_size - ctx->pos;
    ncopy = ndata < remain ? ndata : remain;

    if(buff != NULL && ncopy > 0U) {
        memcpy(buff, ctx->jpg + ctx->pos, ncopy);
    }

    ctx->pos += ncopy;
    return ncopy;
}

static unsigned short image_convert_rgb565(unsigned char r,
                                           unsigned char g,
                                           unsigned char b)
{
    return (unsigned short)((((unsigned int)r >> 3) << 11) |
                            (((unsigned int)g >> 2) << 5) |
                            ((unsigned int)b >> 3));
}

static int image_convert_mjpeg_output(JDEC *jd, void *bitmap, JRECT *rect)
{
    image_convert_mjpeg_ctx_t *ctx = (image_convert_mjpeg_ctx_t *)jd->device;
    const unsigned char *src = (const unsigned char *)bitmap;
    int rect_w;
    int rect_h;

    if(ctx == NULL || bitmap == NULL || rect == NULL || ctx->dst == NULL) {
        return 0;
    }

    rect_w = (int)rect->right - (int)rect->left + 1;
    rect_h = (int)rect->bottom - (int)rect->top + 1;
    if(rect_w <= 0 || rect_h <= 0) {
        return 1;
    }

    for(int y = 0; y < rect_h; y++) {
        int dy = (int)rect->top + y;

        if(dy < 0 || dy >= ctx->height) {
            src += (size_t)rect_w * 3U;
            continue;
        }

        for(int x = 0; x < rect_w; x++) {
            int dx = (int)rect->left + x;
            unsigned char r = src[0];
            unsigned char g = src[1];
            unsigned char b = src[2];

            if(dx >= 0 && dx < ctx->width) {
                if(ctx->output == IMAGE_CONVERT_OUTPUT_XRGB8888) {
                    size_t off = ((size_t)dy * (size_t)ctx->width +
                                  (size_t)dx) * 4U;
                    if(off + 4U <= ctx->dst_size) {
                        ctx->dst[off + 0U] = b;
                        ctx->dst[off + 1U] = g;
                        ctx->dst[off + 2U] = r;
                        ctx->dst[off + 3U] = 0xffU;
                    }
                }
                else {
                    size_t off = ((size_t)dy * (size_t)ctx->width +
                                  (size_t)dx) * 2U;
                    if(off + 2U <= ctx->dst_size) {
                        unsigned short rgb565 = image_convert_rgb565(r, g, b);
                        ctx->dst[off + 0U] = (unsigned char)(rgb565 & 0xffU);
                        ctx->dst[off + 1U] = (unsigned char)((rgb565 >> 8) & 0xffU);
                    }
                }
            }

            src += 3U;
        }
    }

    return 1;
}

static int image_convert_mjpeg_decode(const unsigned char *jpg,
                                      size_t jpg_size,
                                      unsigned char *dst,
                                      size_t dst_size,
                                      int width,
                                      int height,
                                      image_convert_output_t output)
{
#if LV_USE_TJPGD
    JDEC jd;
    JRESULT result;
    unsigned char *workbuf;
    image_convert_mjpeg_ctx_t ctx;
    size_t need_size;

    if(jpg == NULL || jpg_size == 0U || dst == NULL ||
       width <= 0 || height <= 0) {
        return -1;
    }

    need_size = (size_t)width * (size_t)height *
                (output == IMAGE_CONVERT_OUTPUT_XRGB8888 ? 4U : 2U);
    if(dst_size < need_size) {
        return -1;
    }

    workbuf = (unsigned char *)malloc(IMAGE_CONVERT_TJPGD_WORKBUF_SIZE);
    if(workbuf == NULL) {
        return -1;
    }

    memset(&ctx, 0, sizeof(ctx));
    ctx.jpg = jpg;
    ctx.jpg_size = jpg_size;
    ctx.dst = dst;
    ctx.dst_size = dst_size;
    ctx.width = width;
    ctx.height = height;
    ctx.output = output;

    result = jd_prepare(&jd,
                        image_convert_mjpeg_input,
                        workbuf,
                        IMAGE_CONVERT_TJPGD_WORKBUF_SIZE,
                        &ctx);
    if(result != JDR_OK) {
        printf("[image_convert] jd_prepare failed: %d\n", result);
        free(workbuf);
        return -1;
    }

    memset(dst, 0, need_size);

    if(jd.width != (uint16_t)width || jd.height != (uint16_t)height) {
        printf("[image_convert] jpeg size %ux%u differs from dst %dx%d, clipped copy\n",
               jd.width,
               jd.height,
               width,
               height);
    }

    result = jd_decomp(&jd, image_convert_mjpeg_output, 0);
    free(workbuf);

    if(result != JDR_OK) {
        printf("[image_convert] jd_decomp failed: %d\n", result);
        return -1;
    }

    return 0;
#else
    (void)jpg;
    (void)jpg_size;
    (void)dst;
    (void)dst_size;
    (void)width;
    (void)height;
    (void)output;
    return -1;
#endif
}

int image_convert_mjpeg_to_xrgb8888(const unsigned char *jpg,
                                    size_t jpg_size,
                                    unsigned char *dst,
                                    size_t dst_size,
                                    int width,
                                    int height)
{
    return image_convert_mjpeg_decode(jpg,
                                      jpg_size,
                                      dst,
                                      dst_size,
                                      width,
                                      height,
                                      IMAGE_CONVERT_OUTPUT_XRGB8888);
}

int image_convert_mjpeg_to_rgb565(const unsigned char *jpg,
                                  size_t jpg_size,
                                  unsigned char *dst,
                                  size_t dst_size,
                                  int width,
                                  int height)
{
    return image_convert_mjpeg_decode(jpg,
                                      jpg_size,
                                      dst,
                                      dst_size,
                                      width,
                                      height,
                                      IMAGE_CONVERT_OUTPUT_RGB565);
}
