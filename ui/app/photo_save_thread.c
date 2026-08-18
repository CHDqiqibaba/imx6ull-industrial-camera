#include "photo_save_thread.h"

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PHOTO_SAVE_QUEUE_SIZE 2

typedef enum {
    PHOTO_SAVE_JOB_CAPTURE = 0,
    PHOTO_SAVE_JOB_REBUILD_THUMBNAIL,
} photo_save_job_type_t;

typedef struct {
    int valid;
    photo_save_job_type_t type;
    char path[PHOTO_SAVE_PATH_MAX];
    unsigned char *data;
    size_t size;
    int width;
    int height;
    camera_hal_output_format_t output_format;
    unsigned long frame_id;
    uint64_t reserved_bytes;
} photo_save_job_t;

static pthread_t s_thread;
static pthread_mutex_t s_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t s_cond = PTHREAD_COND_INITIALIZER;
static int s_thread_created;
static int s_running;
static int s_head;
static int s_tail;
static int s_count;
static photo_save_job_t s_queue[PHOTO_SAVE_QUEUE_SIZE];
static photo_save_status_t s_status;

static unsigned long photo_save_now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long)((uint64_t)ts.tv_sec * 1000ULL +
                           (uint64_t)ts.tv_nsec / 1000000ULL);
}

static void photo_save_copy_text(char *dst, size_t dst_size, const char *src)
{
    if(dst != NULL && dst_size > 0U) {
        snprintf(dst, dst_size, "%s", src != NULL ? src : "");
    }
}

static void photo_save_reset_status_locked(void)
{
    memset(&s_status, 0, sizeof(s_status));
    s_status.last_result = PHOTO_STORE_OK;
    photo_save_copy_text(s_status.last_error,
                         sizeof(s_status.last_error),
                         "none");
}

static void photo_save_finish_capture(photo_save_job_t *job)
{
    unsigned long begin_ms = photo_save_now_ms();
    unsigned long thumb_begin_ms;
    unsigned long save_cost_ms;
    unsigned long thumbnail_cost_ms = 0U;
    int save_ret;
    int thumb_ret = -1;

    save_ret = photo_store_save_frame_bmp(job->path,
                                          job->data,
                                          job->width,
                                          job->height,
                                          job->output_format);
    save_cost_ms = photo_save_now_ms() - begin_ms;

    if(save_ret == 0) {
        thumb_begin_ms = photo_save_now_ms();
        thumb_ret = photo_store_save_thumbnail_from_frame(job->path,
                                                           job->data,
                                                           job->width,
                                                           job->height,
                                                           job->output_format);
        thumbnail_cost_ms = photo_save_now_ms() - thumb_begin_ms;
    }

    /* Publish completion only after the pending-space reservation is gone. */
    photo_store_release_reservation(job->reserved_bytes);

    pthread_mutex_lock(&s_mutex);
    s_status.last_save_cost_ms = save_cost_ms;
    s_status.last_thumbnail_cost_ms = thumbnail_cost_ms;
    s_status.last_frame_id = job->frame_id;
    photo_save_copy_text(s_status.last_path,
                         sizeof(s_status.last_path),
                         job->path);
    if(save_ret == 0) {
        s_status.saved_count++;
        s_status.last_result = PHOTO_STORE_OK;
        if(thumb_ret == 0) {
            s_status.thumbnail_saved_count++;
            photo_save_copy_text(s_status.last_error,
                                 sizeof(s_status.last_error),
                                 "none");
        }
        else {
            s_status.thumbnail_failed_count++;
            photo_save_copy_text(s_status.last_error,
                                 sizeof(s_status.last_error),
                                 "photo saved; thumbnail rebuild pending");
        }
        printf("[photo_save] saved %s frame=%lu cost=%lums thumb=%lums result=%d\n",
               job->path,
               job->frame_id,
               s_status.last_save_cost_ms,
               s_status.last_thumbnail_cost_ms,
               thumb_ret);
    }
    else {
        s_status.failed_count++;
        s_status.last_result = PHOTO_STORE_ERR_WRITE;
        photo_save_copy_text(s_status.last_error,
                             sizeof(s_status.last_error),
                             "atomic BMP save failed");
        printf("[photo_save] save failed %s frame=%lu\n",
               job->path,
               job->frame_id);
    }
    pthread_mutex_unlock(&s_mutex);
}

static void photo_save_finish_thumbnail_rebuild(photo_save_job_t *job)
{
    unsigned long begin_ms = photo_save_now_ms();
    int ret = photo_store_rebuild_thumbnail(job->path);
    unsigned long cost_ms = photo_save_now_ms() - begin_ms;

    pthread_mutex_lock(&s_mutex);
    s_status.last_thumbnail_cost_ms = cost_ms;
    photo_save_copy_text(s_status.last_path,
                         sizeof(s_status.last_path),
                         job->path);
    if(ret == 0) {
        s_status.thumbnail_rebuilt_count++;
        photo_save_copy_text(s_status.last_error,
                             sizeof(s_status.last_error),
                             "none");
        printf("[photo_save] thumbnail rebuilt %s cost=%lums\n",
               job->path,
               cost_ms);
    }
    else {
        s_status.thumbnail_failed_count++;
        photo_save_copy_text(s_status.last_error,
                             sizeof(s_status.last_error),
                             "thumbnail rebuild failed");
        printf("[photo_save] thumbnail rebuild failed %s\n", job->path);
    }
    pthread_mutex_unlock(&s_mutex);
}

static void *photo_save_thread_main(void *arg)
{
    (void)arg;
    printf("[photo_save] thread started queue=%d\n", PHOTO_SAVE_QUEUE_SIZE);

    while(1) {
        photo_save_job_t job;

        memset(&job, 0, sizeof(job));
        pthread_mutex_lock(&s_mutex);
        while(s_running && s_count == 0) {
            pthread_cond_wait(&s_cond, &s_mutex);
        }
        if(!s_running && s_count == 0) {
            pthread_mutex_unlock(&s_mutex);
            break;
        }

        job = s_queue[s_head];
        memset(&s_queue[s_head], 0, sizeof(s_queue[s_head]));
        s_head = (s_head + 1) % PHOTO_SAVE_QUEUE_SIZE;
        s_count--;
        s_status.queue_depth = (unsigned int)s_count;
        s_status.busy = 1;
        pthread_mutex_unlock(&s_mutex);

        if(job.type == PHOTO_SAVE_JOB_REBUILD_THUMBNAIL) {
            photo_save_finish_thumbnail_rebuild(&job);
        }
        else {
            photo_save_finish_capture(&job);
        }
        free(job.data);

        pthread_mutex_lock(&s_mutex);
        s_status.busy = 0;
        pthread_mutex_unlock(&s_mutex);
    }

    printf("[photo_save] thread stopped\n");
    return NULL;
}

int photo_save_thread_start(void)
{
    pthread_mutex_lock(&s_mutex);
    if(s_running) {
        pthread_mutex_unlock(&s_mutex);
        return 0;
    }
    memset(s_queue, 0, sizeof(s_queue));
    photo_save_reset_status_locked();
    s_head = 0;
    s_tail = 0;
    s_count = 0;
    s_running = 1;
    s_status.running = 1;
    pthread_mutex_unlock(&s_mutex);

    if(pthread_create(&s_thread, NULL, photo_save_thread_main, NULL) != 0) {
        pthread_mutex_lock(&s_mutex);
        s_running = 0;
        s_status.running = 0;
        photo_save_copy_text(s_status.last_error,
                             sizeof(s_status.last_error),
                             "pthread_create failed");
        pthread_mutex_unlock(&s_mutex);
        return -1;
    }
    s_thread_created = 1;
    return 0;
}

void photo_save_thread_stop(void)
{
    pthread_mutex_lock(&s_mutex);
    s_running = 0;
    s_status.running = 0;
    pthread_cond_signal(&s_cond);
    pthread_mutex_unlock(&s_mutex);

    if(s_thread_created) {
        pthread_join(s_thread, NULL);
        s_thread_created = 0;
    }

    pthread_mutex_lock(&s_mutex);
    while(s_count > 0) {
        photo_save_job_t *job = &s_queue[s_head];
        if(job->type == PHOTO_SAVE_JOB_CAPTURE) {
            photo_store_release_reservation(job->reserved_bytes);
        }
        free(job->data);
        memset(job, 0, sizeof(*job));
        s_head = (s_head + 1) % PHOTO_SAVE_QUEUE_SIZE;
        s_count--;
    }
    s_status.queue_depth = 0U;
    s_head = 0;
    s_tail = 0;
    pthread_mutex_unlock(&s_mutex);
}

int photo_save_thread_submit_bmp(const char *path,
                                 unsigned char *snapshot_data,
                                 size_t snapshot_size,
                                 int width,
                                 int height,
                                 camera_hal_output_format_t output_format,
                                 unsigned long frame_id,
                                 uint64_t reserved_bytes)
{
    photo_save_job_t *job;

    if(path == NULL || snapshot_data == NULL || snapshot_size == 0U ||
       width <= 0 || height <= 0 || reserved_bytes == 0U) {
        return -1;
    }
    if(output_format == CAMERA_HAL_OUTPUT_UNKNOWN) {
        output_format = CAMERA_HAL_OUTPUT_XRGB8888;
    }
    if(snapshot_size < camera_hal_output_frame_size(width,
                                                    height,
                                                    output_format)) {
        return -1;
    }

    pthread_mutex_lock(&s_mutex);
    if(!s_running || s_count >= PHOTO_SAVE_QUEUE_SIZE) {
        s_status.dropped_count++;
        photo_save_copy_text(s_status.last_error,
                             sizeof(s_status.last_error),
                             "save queue busy");
        pthread_mutex_unlock(&s_mutex);
        return -1;
    }

    job = &s_queue[s_tail];
    memset(job, 0, sizeof(*job));
    job->valid = 1;
    job->type = PHOTO_SAVE_JOB_CAPTURE;
    snprintf(job->path, sizeof(job->path), "%s", path);
    job->data = snapshot_data;
    job->size = snapshot_size;
    job->width = width;
    job->height = height;
    job->output_format = output_format;
    job->frame_id = frame_id;
    job->reserved_bytes = reserved_bytes;
    s_tail = (s_tail + 1) % PHOTO_SAVE_QUEUE_SIZE;
    s_count++;
    s_status.queue_depth = (unsigned int)s_count;
    s_status.queued_count++;
    pthread_cond_signal(&s_cond);
    pthread_mutex_unlock(&s_mutex);
    return 0;
}

int photo_save_thread_submit_thumbnail(const char *photo_path)
{
    photo_save_job_t *job;

    if(photo_path == NULL || photo_path[0] == '\0') {
        return -1;
    }

    pthread_mutex_lock(&s_mutex);
    if(!s_running || s_count != 0 || s_status.busy) {
        pthread_mutex_unlock(&s_mutex);
        return -1;
    }

    job = &s_queue[s_tail];
    memset(job, 0, sizeof(*job));
    job->valid = 1;
    job->type = PHOTO_SAVE_JOB_REBUILD_THUMBNAIL;
    snprintf(job->path, sizeof(job->path), "%s", photo_path);
    s_tail = (s_tail + 1) % PHOTO_SAVE_QUEUE_SIZE;
    s_count++;
    s_status.queue_depth = (unsigned int)s_count;
    pthread_cond_signal(&s_cond);
    pthread_mutex_unlock(&s_mutex);
    return 0;
}

void photo_save_thread_get_status(photo_save_status_t *status)
{
    if(status == NULL) {
        return;
    }
    pthread_mutex_lock(&s_mutex);
    *status = s_status;
    pthread_mutex_unlock(&s_mutex);
}
