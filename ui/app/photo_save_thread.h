#ifndef PHOTO_SAVE_THREAD_H
#define PHOTO_SAVE_THREAD_H

#include <stddef.h>
#include <stdint.h>

#include "camera_hal.h"
#include "photo_store.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PHOTO_SAVE_TEXT_MAX 128
#define PHOTO_SAVE_PATH_MAX PHOTO_STORE_PATH_MAX

typedef struct {
    int running;
    int busy;
    unsigned int queue_depth;
    unsigned long queued_count;
    unsigned long saved_count;
    unsigned long failed_count;
    unsigned long dropped_count;
    unsigned long thumbnail_saved_count;
    unsigned long thumbnail_rebuilt_count;
    unsigned long thumbnail_failed_count;
    unsigned long last_frame_id;
    unsigned long last_save_cost_ms;
    unsigned long last_thumbnail_cost_ms;
    photo_store_result_t last_result;
    char last_path[PHOTO_SAVE_PATH_MAX];
    char last_error[PHOTO_SAVE_TEXT_MAX];
} photo_save_status_t;

int photo_save_thread_start(void);
void photo_save_thread_stop(void);

/*
 * Submit succeeds: the save thread owns snapshot_data and the reservation.
 * Submit fails: the caller owns both and must release/free them.
 */
int photo_save_thread_submit_bmp(const char *path,
                                 unsigned char *snapshot_data,
                                 size_t snapshot_size,
                                 int width,
                                 int height,
                                 camera_hal_output_format_t output_format,
                                 unsigned long frame_id,
                                 uint64_t reserved_bytes);

/* Queue one old-photo thumbnail rebuild only when the worker is idle. */
int photo_save_thread_submit_thumbnail(const char *photo_path);
void photo_save_thread_get_status(photo_save_status_t *status);

#ifdef __cplusplus
}
#endif

#endif
