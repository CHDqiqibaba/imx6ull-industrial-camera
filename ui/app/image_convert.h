#ifndef IMAGE_CONVERT_H
#define IMAGE_CONVERT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

int image_convert_mjpeg_to_xrgb8888(const unsigned char *jpg,
                                    size_t jpg_size,
                                    unsigned char *dst,
                                    size_t dst_size,
                                    int width,
                                    int height);

int image_convert_mjpeg_to_rgb565(const unsigned char *jpg,
                                  size_t jpg_size,
                                  unsigned char *dst,
                                  size_t dst_size,
                                  int width,
                                  int height);

#ifdef __cplusplus
}
#endif

#endif
