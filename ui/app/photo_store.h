#ifndef PHOTO_STORE_H
#define PHOTO_STORE_H

#include <stddef.h>
#include <stdint.h>

#include "camera_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PHOTO_STORE_PATH_MAX 256

typedef enum {
    PHOTO_STORE_OK = 0,
    PHOTO_STORE_ERR_ARGUMENT = -1,
    PHOTO_STORE_ERR_NO_SPACE = -2,
    PHOTO_STORE_ERR_COUNT_LIMIT = -3,
    PHOTO_STORE_ERR_DIR_LIMIT = -4,
    PHOTO_STORE_ERR_READ_ONLY = -5,
    PHOTO_STORE_ERR_OPEN = -6,
    PHOTO_STORE_ERR_WRITE = -7,
    PHOTO_STORE_ERR_FLUSH = -8,
    PHOTO_STORE_ERR_SYNC = -9,
    PHOTO_STORE_ERR_CLOSE = -10,
    PHOTO_STORE_ERR_RENAME = -11,
    PHOTO_STORE_ERR_THUMBNAIL = -12,
    PHOTO_STORE_ERR_MEMORY = -13,
    PHOTO_STORE_ERR_NAME_COLLISION = -14,
    PHOTO_STORE_ERR_TIME = -15,
    PHOTO_STORE_ERR_STAT = -16,
} photo_store_result_t;

typedef struct {
    size_t max_photo_count;
    uint64_t max_directory_bytes;
    uint64_t reserve_free_bytes;
    uint64_t warning_free_bytes;
    int thumbnail_width;
    int thumbnail_height;
} photo_store_config_t;

typedef struct {
    size_t photo_count;
    uint64_t original_bytes;
    uint64_t thumbnail_bytes;
    uint64_t directory_bytes;
    uint64_t fs_total_bytes;
    uint64_t fs_available_bytes;
    uint64_t pending_reserved_bytes;
    unsigned int pending_count;
    int warning;
    photo_store_result_t block_reason;
} photo_store_stats_t;

int photo_store_init(const char *dir_path);
int photo_store_init_ex(const char *dir_path,
                        const photo_store_config_t *config);
void photo_store_deinit(void);

const char *photo_store_directory(void);
const char *photo_store_thumbnail_directory(void);
const char *photo_store_result_text(photo_store_result_t result);

int photo_store_make_path(char *path,
                          size_t path_size,
                          unsigned long frame_id);
int photo_store_thumbnail_path(const char *photo_path,
                               char *thumbnail_path,
                               size_t path_size);

photo_store_result_t photo_store_prepare_capture(
    int width,
    int height,
    camera_hal_output_format_t output_format,
    uint64_t *reserved_bytes,
    photo_store_stats_t *stats);
void photo_store_release_reservation(uint64_t reserved_bytes);
int photo_store_get_stats(photo_store_stats_t *stats);

int photo_store_save_xrgb8888_bmp(const char *path,
                                  const unsigned char *xrgb,
                                  int width,
                                  int height);
int photo_store_save_rgb565_bmp(const char *path,
                                const unsigned char *rgb565,
                                int width,
                                int height);
int photo_store_save_frame_bmp(const char *path,
                               const unsigned char *data,
                               int width,
                               int height,
                               camera_hal_output_format_t output_format);
int photo_store_save_thumbnail_from_frame(
    const char *photo_path,
    const unsigned char *data,
    int width,
    int height,
    camera_hal_output_format_t output_format);
int photo_store_rebuild_thumbnail(const char *photo_path);
int photo_store_delete_pair(const char *photo_path);

#ifdef __cplusplus
}
#endif

#endif
