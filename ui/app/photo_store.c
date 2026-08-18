#include "photo_store.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <time.h>
#include <unistd.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#define fsync _commit
#define lstat stat
#endif

#ifndef O_DIRECTORY
#define O_DIRECTORY 0
#endif

#define PHOTO_STORE_DEFAULT_DIR "/mnt/data/photos"
#define PHOTO_STORE_THUMB_DIR ".thumbnails"
#define PHOTO_STORE_BMP_HEADER_SIZE 54U
#define PHOTO_STORE_WRITE_MARGIN (1024ULL * 1024ULL)

typedef struct {
    size_t count;
    uint64_t original_bytes;
    uint64_t thumbnail_bytes;
} photo_store_usage_t;

static char s_dir[PHOTO_STORE_PATH_MAX] = PHOTO_STORE_DEFAULT_DIR;
static char s_thumbnail_dir[PHOTO_STORE_PATH_MAX];
static photo_store_config_t s_config;
static pthread_mutex_t s_store_mutex = PTHREAD_MUTEX_INITIALIZER;
static uint64_t s_pending_reserved_bytes;
static unsigned int s_pending_count;

static int photo_store_has_suffix(const char *name, const char *suffix)
{
    size_t name_len;
    size_t suffix_len;

    if(name == NULL || suffix == NULL) {
        return 0;
    }

    name_len = strlen(name);
    suffix_len = strlen(suffix);
    if(name_len < suffix_len) {
        return 0;
    }

    return strcmp(name + name_len - suffix_len, suffix) == 0;
}

static int photo_store_has_bmp_suffix(const char *name)
{
    return photo_store_has_suffix(name, ".bmp") ||
           photo_store_has_suffix(name, ".BMP");
}

static int photo_store_mkdir(const char *path)
{
#ifdef _WIN32
    return mkdir(path);
#else
    return mkdir(path, 0755);
#endif
}

static void photo_store_localtime(const time_t *now, struct tm *tm_now)
{
#ifdef _WIN32
    localtime_s(tm_now, now);
#else
    localtime_r(now, tm_now);
#endif
}

static int photo_store_ensure_dir_once(const char *path)
{
    struct stat st;

    if(path == NULL || path[0] == '\0') {
        return -1;
    }

    if(stat(path, &st) == 0) {
        return S_ISDIR(st.st_mode) ? 0 : -1;
    }

    if(photo_store_mkdir(path) == 0 || errno == EEXIST) {
        return 0;
    }

    return -1;
}

static int photo_store_ensure_dir_recursive(const char *path)
{
    char tmp[PHOTO_STORE_PATH_MAX];
    size_t len;
    char *p;

    if(path == NULL || path[0] == '\0') {
        return -1;
    }

    len = strlen(path);
    if(len >= sizeof(tmp)) {
        return -1;
    }

    snprintf(tmp, sizeof(tmp), "%s", path);
    while(len > 1U && (tmp[len - 1U] == '/' || tmp[len - 1U] == '\\')) {
        tmp[--len] = '\0';
    }

    p = tmp;
    if(*p == '/' || *p == '\\') {
        p++;
    }

    for(; *p != '\0'; p++) {
        if(*p == '/' || *p == '\\') {
            char saved = *p;
            *p = '\0';
            if(tmp[0] != '\0' && photo_store_ensure_dir_once(tmp) != 0) {
                *p = saved;
                return -1;
            }
            *p = saved;
        }
    }

    return photo_store_ensure_dir_once(tmp);
}

static int photo_store_ensure_writable(const char *path)
{
    if(photo_store_ensure_dir_recursive(path) != 0) {
        return -1;
    }
    return access(path, W_OK) == 0 ? 0 : -1;
}

static void photo_store_set_default_config(photo_store_config_t *config)
{
    memset(config, 0, sizeof(*config));
    config->max_photo_count = 1000U;
    config->max_directory_bytes = 1024ULL * 1024ULL * 1024ULL;
    config->reserve_free_bytes = 256ULL * 1024ULL * 1024ULL;
    config->warning_free_bytes = 512ULL * 1024ULL * 1024ULL;
    config->thumbnail_width = 220;
    config->thumbnail_height = 165;
}

static int photo_store_is_regular_file(const char *path, uint64_t *size)
{
    struct stat st;

    if(lstat(path, &st) != 0 || !S_ISREG(st.st_mode)) {
        return 0;
    }

    if(size != NULL) {
        *size = st.st_size > 0 ? (uint64_t)st.st_size : 0U;
    }
    return 1;
}

static int photo_store_scan_dir_usage(const char *path,
                                      int count_photos,
                                      photo_store_usage_t *usage)
{
    DIR *dir;
    struct dirent *ent;

    dir = opendir(path);
    if(dir == NULL) {
        return -1;
    }

    while((ent = readdir(dir)) != NULL) {
        char full_path[PHOTO_STORE_PATH_MAX];
        uint64_t size = 0U;
        int written;

        if(ent->d_name[0] == '.' &&
           (ent->d_name[1] == '\0' ||
            (ent->d_name[1] == '.' && ent->d_name[2] == '\0'))) {
            continue;
        }
        if(!photo_store_has_bmp_suffix(ent->d_name)) {
            continue;
        }

        written = snprintf(full_path, sizeof(full_path), "%s/%s", path, ent->d_name);
        if(written < 0 || (size_t)written >= sizeof(full_path) ||
           !photo_store_is_regular_file(full_path, &size)) {
            continue;
        }

        if(count_photos) {
            usage->count++;
            usage->original_bytes += size;
        }
        else {
            usage->thumbnail_bytes += size;
        }
    }

    closedir(dir);
    return 0;
}

static int photo_store_read_usage(photo_store_usage_t *usage)
{
    memset(usage, 0, sizeof(*usage));

    if(photo_store_scan_dir_usage(s_dir, 1, usage) != 0) {
        return -1;
    }
    if(photo_store_scan_dir_usage(s_thumbnail_dir, 0, usage) != 0) {
        return -1;
    }
    return 0;
}

static void photo_store_cleanup_tmp_in_dir(const char *path)
{
    DIR *dir = opendir(path);
    struct dirent *ent;

    if(dir == NULL) {
        return;
    }

    while((ent = readdir(dir)) != NULL) {
        char full_path[PHOTO_STORE_PATH_MAX];
        int written;

        if(!photo_store_has_suffix(ent->d_name, ".tmp")) {
            continue;
        }
        written = snprintf(full_path, sizeof(full_path), "%s/%s", path, ent->d_name);
        if(written >= 0 && (size_t)written < sizeof(full_path) &&
           photo_store_is_regular_file(full_path, NULL)) {
            if(unlink(full_path) == 0) {
                printf("[photo_store] removed stale tmp: %s\n", full_path);
            }
        }
    }

    closedir(dir);
}

int photo_store_init(const char *dir_path)
{
    photo_store_config_t config;
    photo_store_set_default_config(&config);
    return photo_store_init_ex(dir_path, &config);
}

int photo_store_init_ex(const char *dir_path,
                        const photo_store_config_t *config)
{
    int written;

    if(dir_path != NULL && dir_path[0] != '\0') {
        written = snprintf(s_dir, sizeof(s_dir), "%s", dir_path);
        if(written < 0 || (size_t)written >= sizeof(s_dir)) {
            return -1;
        }
    }

    if(config != NULL) {
        s_config = *config;
    }
    else {
        photo_store_set_default_config(&s_config);
    }

    written = snprintf(s_thumbnail_dir,
                       sizeof(s_thumbnail_dir),
                       "%s/%s",
                       s_dir,
                       PHOTO_STORE_THUMB_DIR);
    if(written < 0 || (size_t)written >= sizeof(s_thumbnail_dir)) {
        return -1;
    }

    if(photo_store_ensure_writable(s_dir) != 0 ||
       photo_store_ensure_writable(s_thumbnail_dir) != 0) {
        perror("photo directory");
        return -1;
    }

    pthread_mutex_lock(&s_store_mutex);
    s_pending_reserved_bytes = 0U;
    s_pending_count = 0U;
    pthread_mutex_unlock(&s_store_mutex);

    photo_store_cleanup_tmp_in_dir(s_dir);
    photo_store_cleanup_tmp_in_dir(s_thumbnail_dir);
    return 0;
}

void photo_store_deinit(void)
{
    pthread_mutex_lock(&s_store_mutex);
    s_pending_reserved_bytes = 0U;
    s_pending_count = 0U;
    pthread_mutex_unlock(&s_store_mutex);
}

const char *photo_store_directory(void)
{
    return s_dir;
}

const char *photo_store_thumbnail_directory(void)
{
    return s_thumbnail_dir;
}

const char *photo_store_result_text(photo_store_result_t result)
{
    switch(result) {
    case PHOTO_STORE_OK: return "ok";
    case PHOTO_STORE_ERR_ARGUMENT: return "invalid argument";
    case PHOTO_STORE_ERR_NO_SPACE: return "filesystem free space is below the safety limit";
    case PHOTO_STORE_ERR_COUNT_LIMIT: return "photo count limit reached";
    case PHOTO_STORE_ERR_DIR_LIMIT: return "photo directory size limit reached";
    case PHOTO_STORE_ERR_READ_ONLY: return "photo directory is read-only";
    case PHOTO_STORE_ERR_OPEN: return "open temporary file failed";
    case PHOTO_STORE_ERR_WRITE: return "write file failed";
    case PHOTO_STORE_ERR_FLUSH: return "flush file failed";
    case PHOTO_STORE_ERR_SYNC: return "sync file failed";
    case PHOTO_STORE_ERR_CLOSE: return "close file failed";
    case PHOTO_STORE_ERR_RENAME: return "commit file failed";
    case PHOTO_STORE_ERR_THUMBNAIL: return "thumbnail failed";
    case PHOTO_STORE_ERR_MEMORY: return "out of memory";
    case PHOTO_STORE_ERR_NAME_COLLISION: return "photo name collision";
    case PHOTO_STORE_ERR_TIME: return "read realtime clock failed";
    case PHOTO_STORE_ERR_STAT: return "read storage status failed";
    default: return "unknown photo store error";
    }
}

int photo_store_make_path(char *path,
                          size_t path_size,
                          unsigned long frame_id)
{
    struct timespec ts;
    struct tm tm_now;

    if(path == NULL || path_size == 0U) {
        return PHOTO_STORE_ERR_ARGUMENT;
    }
    if(clock_gettime(CLOCK_REALTIME, &ts) != 0) {
        return PHOTO_STORE_ERR_TIME;
    }

    photo_store_localtime(&ts.tv_sec, &tm_now);
    for(unsigned int collision = 0U; collision < 1000U; collision++) {
        int written = snprintf(
            path,
            path_size,
            "%s/photo_%04d%02d%02d_%02d%02d%02d_%03ld_f%08lu_%03u.bmp",
            s_dir,
            tm_now.tm_year + 1900,
            tm_now.tm_mon + 1,
            tm_now.tm_mday,
            tm_now.tm_hour,
            tm_now.tm_min,
            tm_now.tm_sec,
            ts.tv_nsec / 1000000L,
            frame_id,
            collision);

        if(written < 0 || (size_t)written >= path_size) {
            return PHOTO_STORE_ERR_ARGUMENT;
        }
        if(access(path, F_OK) != 0 && errno == ENOENT) {
            return PHOTO_STORE_OK;
        }
    }

    return PHOTO_STORE_ERR_NAME_COLLISION;
}

int photo_store_thumbnail_path(const char *photo_path,
                               char *thumbnail_path,
                               size_t path_size)
{
    const char *base;
    int written;

    if(photo_path == NULL || thumbnail_path == NULL || path_size == 0U) {
        return -1;
    }

    base = strrchr(photo_path, '/');
    base = base != NULL ? base + 1 : photo_path;
    written = snprintf(thumbnail_path,
                       path_size,
                       "%s/%s",
                       s_thumbnail_dir,
                       base);
    return written >= 0 && (size_t)written < path_size ? 0 : -1;
}

static uint64_t photo_store_bmp_size(int width, int height)
{
    uint64_t row_stride;

    if(width <= 0 || height <= 0) {
        return 0U;
    }
    row_stride = ((uint64_t)width * 3ULL + 3ULL) & ~3ULL;
    return PHOTO_STORE_BMP_HEADER_SIZE + row_stride * (uint64_t)height;
}

static int photo_store_fill_stats_locked(photo_store_stats_t *stats)
{
    photo_store_usage_t usage;
    struct statvfs vfs;

    if(stats == NULL || photo_store_read_usage(&usage) != 0 ||
       statvfs(s_dir, &vfs) != 0) {
        return -1;
    }

    memset(stats, 0, sizeof(*stats));
    stats->photo_count = usage.count;
    stats->original_bytes = usage.original_bytes;
    stats->thumbnail_bytes = usage.thumbnail_bytes;
    stats->directory_bytes = usage.original_bytes + usage.thumbnail_bytes;
    stats->fs_total_bytes = (uint64_t)vfs.f_blocks * (uint64_t)vfs.f_frsize;
    stats->fs_available_bytes = (uint64_t)vfs.f_bavail * (uint64_t)vfs.f_frsize;
    stats->pending_reserved_bytes = s_pending_reserved_bytes;
    stats->pending_count = s_pending_count;
    stats->warning = stats->fs_available_bytes < s_config.warning_free_bytes;
    stats->block_reason = PHOTO_STORE_OK;
    return 0;
}

int photo_store_get_stats(photo_store_stats_t *stats)
{
    int ret;

    pthread_mutex_lock(&s_store_mutex);
    ret = photo_store_fill_stats_locked(stats);
    pthread_mutex_unlock(&s_store_mutex);
    return ret;
}

photo_store_result_t photo_store_prepare_capture(
    int width,
    int height,
    camera_hal_output_format_t output_format,
    uint64_t *reserved_bytes,
    photo_store_stats_t *stats)
{
    photo_store_stats_t local_stats;
    uint64_t estimate;
    photo_store_result_t result = PHOTO_STORE_OK;

    (void)output_format;
    memset(&local_stats, 0, sizeof(local_stats));
    if(width <= 0 || height <= 0 || reserved_bytes == NULL) {
        return PHOTO_STORE_ERR_ARGUMENT;
    }

    estimate = photo_store_bmp_size(width, height) +
               photo_store_bmp_size(s_config.thumbnail_width,
                                    s_config.thumbnail_height) +
               PHOTO_STORE_WRITE_MARGIN;

    pthread_mutex_lock(&s_store_mutex);
    if(photo_store_fill_stats_locked(&local_stats) != 0) {
        result = PHOTO_STORE_ERR_STAT;
    }
    else if(access(s_dir, W_OK) != 0) {
        result = PHOTO_STORE_ERR_READ_ONLY;
    }
    else if(local_stats.photo_count + local_stats.pending_count >=
            s_config.max_photo_count) {
        result = PHOTO_STORE_ERR_COUNT_LIMIT;
    }
    else if(local_stats.directory_bytes +
                local_stats.pending_reserved_bytes + estimate >
            s_config.max_directory_bytes) {
        result = PHOTO_STORE_ERR_DIR_LIMIT;
    }
    else if(local_stats.fs_available_bytes <
            s_config.reserve_free_bytes +
                local_stats.pending_reserved_bytes + estimate) {
        result = PHOTO_STORE_ERR_NO_SPACE;
    }

    local_stats.block_reason = result;
    if(result == PHOTO_STORE_OK) {
        s_pending_reserved_bytes += estimate;
        s_pending_count++;
        local_stats.pending_reserved_bytes = s_pending_reserved_bytes;
        local_stats.pending_count = s_pending_count;
        *reserved_bytes = estimate;
    }
    else {
        *reserved_bytes = 0U;
    }
    pthread_mutex_unlock(&s_store_mutex);

    if(stats != NULL) {
        *stats = local_stats;
    }
    return result;
}

void photo_store_release_reservation(uint64_t reserved_bytes)
{
    pthread_mutex_lock(&s_store_mutex);
    if(reserved_bytes >= s_pending_reserved_bytes) {
        s_pending_reserved_bytes = 0U;
    }
    else {
        s_pending_reserved_bytes -= reserved_bytes;
    }
    if(s_pending_count > 0U) {
        s_pending_count--;
    }
    pthread_mutex_unlock(&s_store_mutex);
}

static void photo_store_write_u16_le(FILE *fp, unsigned int value)
{
    fputc((int)(value & 0xffU), fp);
    fputc((int)((value >> 8) & 0xffU), fp);
}

static void photo_store_write_u32_le(FILE *fp, uint32_t value)
{
    fputc((int)(value & 0xffU), fp);
    fputc((int)((value >> 8) & 0xffU), fp);
    fputc((int)((value >> 16) & 0xffU), fp);
    fputc((int)((value >> 24) & 0xffU), fp);
}

static int photo_store_write_bmp_header(FILE *fp,
                                        int width,
                                        int height,
                                        int row_stride)
{
    uint32_t image_size = (uint32_t)((uint64_t)row_stride * (uint64_t)height);
    uint32_t file_size = PHOTO_STORE_BMP_HEADER_SIZE + image_size;

    fputc('B', fp);
    fputc('M', fp);
    photo_store_write_u32_le(fp, file_size);
    photo_store_write_u16_le(fp, 0U);
    photo_store_write_u16_le(fp, 0U);
    photo_store_write_u32_le(fp, PHOTO_STORE_BMP_HEADER_SIZE);
    photo_store_write_u32_le(fp, 40U);
    photo_store_write_u32_le(fp, (uint32_t)width);
    photo_store_write_u32_le(fp, (uint32_t)height);
    photo_store_write_u16_le(fp, 1U);
    photo_store_write_u16_le(fp, 24U);
    photo_store_write_u32_le(fp, 0U);
    photo_store_write_u32_le(fp, image_size);
    photo_store_write_u32_le(fp, 0U);
    photo_store_write_u32_le(fp, 0U);
    photo_store_write_u32_le(fp, 0U);
    photo_store_write_u32_le(fp, 0U);
    return ferror(fp) ? -1 : 0;
}

static void photo_store_source_rgb(const unsigned char *data,
                                   int width,
                                   int x,
                                   int y,
                                   camera_hal_output_format_t format,
                                   unsigned char *r,
                                   unsigned char *g,
                                   unsigned char *b)
{
    if(format == CAMERA_HAL_OUTPUT_RGB565) {
        const unsigned char *p = data +
            (((size_t)y * (size_t)width + (size_t)x) * 2U);
        unsigned int color = (unsigned int)p[0] | ((unsigned int)p[1] << 8);
        unsigned char r5 = (unsigned char)((color >> 11) & 0x1fU);
        unsigned char g6 = (unsigned char)((color >> 5) & 0x3fU);
        unsigned char b5 = (unsigned char)(color & 0x1fU);
        *r = (unsigned char)((r5 << 3) | (r5 >> 2));
        *g = (unsigned char)((g6 << 2) | (g6 >> 4));
        *b = (unsigned char)((b5 << 3) | (b5 >> 2));
    }
    else {
        const unsigned char *p = data +
            (((size_t)y * (size_t)width + (size_t)x) * 4U);
        *b = p[0];
        *g = p[1];
        *r = p[2];
    }
}

static int photo_store_write_scaled_frame(FILE *fp,
                                          const unsigned char *data,
                                          int source_width,
                                          int source_height,
                                          camera_hal_output_format_t format,
                                          int output_width,
                                          int output_height)
{
    int row_stride;
    unsigned char *row;

    row_stride = (output_width * 3 + 3) & ~3;
    row = malloc((size_t)row_stride);
    if(row == NULL) {
        return -1;
    }

    if(photo_store_write_bmp_header(fp,
                                    output_width,
                                    output_height,
                                    row_stride) != 0) {
        free(row);
        return -1;
    }

    for(int dy = output_height - 1; dy >= 0; dy--) {
        int sy = (int)(((int64_t)dy * source_height) / output_height);
        memset(row, 0, (size_t)row_stride);

        for(int dx = 0; dx < output_width; dx++) {
            int sx = (int)(((int64_t)dx * source_width) / output_width);
            unsigned char r;
            unsigned char g;
            unsigned char b;
            photo_store_source_rgb(data,
                                   source_width,
                                   sx,
                                   sy,
                                   format,
                                   &r,
                                   &g,
                                   &b);
            row[dx * 3 + 0] = b;
            row[dx * 3 + 1] = g;
            row[dx * 3 + 2] = r;
        }

        if(fwrite(row, 1U, (size_t)row_stride, fp) != (size_t)row_stride) {
            free(row);
            return -1;
        }
    }

    free(row);
    return 0;
}

static int photo_store_sync_parent_dir(const char *path)
{
#ifndef _WIN32
    char parent[PHOTO_STORE_PATH_MAX];
    char *slash;
    int fd;

    snprintf(parent, sizeof(parent), "%s", path);
    slash = strrchr(parent, '/');
    if(slash == NULL) {
        return 0;
    }
    *slash = '\0';
    fd = open(parent, O_RDONLY | O_DIRECTORY);
    if(fd < 0) {
        return -1;
    }
    if(fsync(fd) != 0) {
        close(fd);
        return -1;
    }
    return close(fd);
#else
    (void)path;
    return 0;
#endif
}

static int photo_store_atomic_scaled_frame(
    const char *final_path,
    const unsigned char *data,
    int source_width,
    int source_height,
    camera_hal_output_format_t format,
    int output_width,
    int output_height)
{
    char tmp_path[PHOTO_STORE_PATH_MAX + 8];
    int fd = -1;
    FILE *fp = NULL;
    int result = -1;
    int written;

    written = snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", final_path);
    if(written < 0 || (size_t)written >= sizeof(tmp_path)) {
        return -1;
    }

    fd = open(tmp_path, O_WRONLY | O_CREAT | O_EXCL, 0644);
    if(fd < 0) {
        perror("open photo tmp");
        return -1;
    }

    fp = fdopen(fd, "wb");
    if(fp == NULL) {
        close(fd);
        unlink(tmp_path);
        return -1;
    }
    fd = -1;

    if(photo_store_write_scaled_frame(fp,
                                      data,
                                      source_width,
                                      source_height,
                                      format,
                                      output_width,
                                      output_height) != 0) {
        goto out;
    }
    if(fflush(fp) != 0 || fsync(fileno(fp)) != 0) {
        goto out;
    }
    if(fclose(fp) != 0) {
        fp = NULL;
        goto out;
    }
    fp = NULL;

    if(access(final_path, F_OK) == 0 ||
       rename(tmp_path, final_path) != 0) {
        goto out;
    }
    if(photo_store_sync_parent_dir(final_path) != 0) {
        fprintf(stderr, "[photo_store] warning: parent directory fsync failed: %s\n",
                final_path);
    }

    result = 0;

out:
    if(fp != NULL) {
        fclose(fp);
    }
    if(result != 0) {
        int saved_errno = errno;
        unlink(tmp_path);
        errno = saved_errno;
        perror("save bmp atomic");
    }
    return result;
}

int photo_store_save_xrgb8888_bmp(const char *path,
                                  const unsigned char *xrgb,
                                  int width,
                                  int height)
{
    return photo_store_atomic_scaled_frame(path,
                                           xrgb,
                                           width,
                                           height,
                                           CAMERA_HAL_OUTPUT_XRGB8888,
                                           width,
                                           height);
}

int photo_store_save_rgb565_bmp(const char *path,
                                const unsigned char *rgb565,
                                int width,
                                int height)
{
    return photo_store_atomic_scaled_frame(path,
                                           rgb565,
                                           width,
                                           height,
                                           CAMERA_HAL_OUTPUT_RGB565,
                                           width,
                                           height);
}

int photo_store_save_frame_bmp(const char *path,
                               const unsigned char *data,
                               int width,
                               int height,
                               camera_hal_output_format_t output_format)
{
    if(path == NULL || data == NULL || width <= 0 || height <= 0) {
        return -1;
    }
    if(output_format != CAMERA_HAL_OUTPUT_RGB565) {
        output_format = CAMERA_HAL_OUTPUT_XRGB8888;
    }
    return photo_store_atomic_scaled_frame(path,
                                           data,
                                           width,
                                           height,
                                           output_format,
                                           width,
                                           height);
}

int photo_store_save_thumbnail_from_frame(
    const char *photo_path,
    const unsigned char *data,
    int width,
    int height,
    camera_hal_output_format_t output_format)
{
    char thumbnail_path[PHOTO_STORE_PATH_MAX];

    if(photo_store_thumbnail_path(photo_path,
                                  thumbnail_path,
                                  sizeof(thumbnail_path)) != 0) {
        return -1;
    }
    if(output_format != CAMERA_HAL_OUTPUT_RGB565) {
        output_format = CAMERA_HAL_OUTPUT_XRGB8888;
    }
    return photo_store_atomic_scaled_frame(thumbnail_path,
                                           data,
                                           width,
                                           height,
                                           output_format,
                                           s_config.thumbnail_width,
                                           s_config.thumbnail_height);
}

static uint16_t photo_store_read_u16_le(const unsigned char *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t photo_store_read_u32_le(const unsigned char *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

int photo_store_rebuild_thumbnail(const char *photo_path)
{
    unsigned char header[PHOTO_STORE_BMP_HEADER_SIZE];
    char thumbnail_path[PHOTO_STORE_PATH_MAX];
    unsigned char *source = NULL;
    FILE *fp = NULL;
    uint32_t pixel_offset;
    int width;
    int height;
    int row_stride;
    size_t source_size;
    int result = -1;

    if(photo_path == NULL ||
       photo_store_thumbnail_path(photo_path,
                                  thumbnail_path,
                                  sizeof(thumbnail_path)) != 0) {
        return -1;
    }
    if(access(thumbnail_path, F_OK) == 0) {
        return 0;
    }

    fp = fopen(photo_path, "rb");
    if(fp == NULL ||
       fread(header, 1U, sizeof(header), fp) != sizeof(header) ||
       header[0] != 'B' || header[1] != 'M' ||
       photo_store_read_u16_le(header + 28) != 24U ||
       photo_store_read_u32_le(header + 30) != 0U) {
        goto out;
    }

    pixel_offset = photo_store_read_u32_le(header + 10);
    width = (int)photo_store_read_u32_le(header + 18);
    height = (int)photo_store_read_u32_le(header + 22);
    if(width <= 0 || height <= 0 || width > 8192 || height > 8192) {
        goto out;
    }

    row_stride = (width * 3 + 3) & ~3;
    source_size = (size_t)width * (size_t)height * 4U;
    source = malloc(source_size);
    if(source == NULL) {
        goto out;
    }

    for(int file_row = 0; file_row < height; file_row++) {
        unsigned char *row = malloc((size_t)row_stride);
        int y = height - 1 - file_row;

        if(row == NULL ||
           fseek(fp, (long)(pixel_offset + (uint32_t)file_row *
                            (uint32_t)row_stride), SEEK_SET) != 0 ||
           fread(row, 1U, (size_t)row_stride, fp) != (size_t)row_stride) {
            free(row);
            goto out;
        }

        for(int x = 0; x < width; x++) {
            unsigned char *dst = source +
                (((size_t)y * (size_t)width + (size_t)x) * 4U);
            dst[0] = row[x * 3 + 0];
            dst[1] = row[x * 3 + 1];
            dst[2] = row[x * 3 + 2];
            dst[3] = 0xffU;
        }
        free(row);
    }

    result = photo_store_atomic_scaled_frame(
        thumbnail_path,
        source,
        width,
        height,
        CAMERA_HAL_OUTPUT_XRGB8888,
        s_config.thumbnail_width,
        s_config.thumbnail_height);

out:
    free(source);
    if(fp != NULL) {
        fclose(fp);
    }
    return result;
}

int photo_store_delete_pair(const char *photo_path)
{
    char thumbnail_path[PHOTO_STORE_PATH_MAX];

    if(photo_path == NULL || photo_path[0] == '\0') {
        return -1;
    }
    if(photo_store_thumbnail_path(photo_path,
                                  thumbnail_path,
                                  sizeof(thumbnail_path)) == 0 &&
       unlink(thumbnail_path) != 0 && errno != ENOENT) {
        perror("delete thumbnail");
    }

    if(unlink(photo_path) != 0) {
        perror("delete photo");
        return -1;
    }
    return 0;
}
