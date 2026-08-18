#include "camera_hotplug.h"

#include <libudev.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#define CAMERA_HOTPLUG_QUEUE_SIZE 16
#define CAMERA_HOTPLUG_POLL_MS 500

static pthread_t s_thread;
static pthread_mutex_t s_mutex = PTHREAD_MUTEX_INITIALIZER;
static camera_hotplug_event_t s_queue[CAMERA_HOTPLUG_QUEUE_SIZE];
static unsigned int s_head;
static unsigned int s_tail;
static unsigned int s_count;
static int s_running;
static int s_thread_created;
static unsigned long s_sequence;
static unsigned long s_event_count;

static void camera_hotplug_copy_text(char *dst,
                                     size_t dst_size,
                                     const char *src)
{
    if(dst == NULL || dst_size == 0U) {
        return;
    }

    snprintf(dst, dst_size, "%s", src != NULL ? src : "");
}

static int camera_hotplug_should_run(void)
{
    int running;

    pthread_mutex_lock(&s_mutex);
    running = s_running;
    pthread_mutex_unlock(&s_mutex);

    return running;
}

static void camera_hotplug_publish(camera_hotplug_action_t action,
                                   const char *devnode)
{
    camera_hotplug_event_t *slot;

    pthread_mutex_lock(&s_mutex);

    if(s_count == CAMERA_HOTPLUG_QUEUE_SIZE) {
        s_head = (s_head + 1U) % CAMERA_HOTPLUG_QUEUE_SIZE;
        s_count--;
        printf("[hotplug] event queue full, drop oldest event\n");
    }

    slot = &s_queue[s_tail];
    memset(slot, 0, sizeof(*slot));
    slot->action = action;
    slot->sequence = ++s_sequence;
    camera_hotplug_copy_text(slot->devnode,
                             sizeof(slot->devnode),
                             devnode);

    s_tail = (s_tail + 1U) % CAMERA_HOTPLUG_QUEUE_SIZE;
    s_count++;
    s_event_count++;

    pthread_mutex_unlock(&s_mutex);
}

static camera_hotplug_action_t camera_hotplug_parse_action(const char *action)
{
    if(action == NULL) {
        return CAMERA_HOTPLUG_NONE;
    }
    if(strcmp(action, "add") == 0) {
        return CAMERA_HOTPLUG_ADD;
    }
    if(strcmp(action, "remove") == 0) {
        return CAMERA_HOTPLUG_REMOVE;
    }
    if(strcmp(action, "change") == 0) {
        return CAMERA_HOTPLUG_CHANGE;
    }

    return CAMERA_HOTPLUG_NONE;
}

static void *camera_hotplug_thread_main(void *arg)
{
    struct udev *udev = NULL;
    struct udev_monitor *monitor = NULL;
    int monitor_fd = -1;

    (void)arg;

    udev = udev_new();
    if(udev == NULL) {
        fprintf(stderr, "[hotplug] udev_new failed; periodic scan remains active\n");
        goto out;
    }

    monitor = udev_monitor_new_from_netlink(udev, "udev");
    if(monitor == NULL) {
        fprintf(stderr, "[hotplug] create udev monitor failed\n");
        goto out;
    }

    if(udev_monitor_filter_add_match_subsystem_devtype(
           monitor, "video4linux", NULL) < 0 ||
       udev_monitor_enable_receiving(monitor) < 0) {
        fprintf(stderr, "[hotplug] enable video4linux monitor failed\n");
        goto out;
    }

    monitor_fd = udev_monitor_get_fd(monitor);
    if(monitor_fd < 0) {
        fprintf(stderr, "[hotplug] invalid monitor fd\n");
        goto out;
    }

    printf("[hotplug] libudev video4linux monitor started\n");

    while(camera_hotplug_should_run()) {
        struct pollfd pfd;
        int ret;

        memset(&pfd, 0, sizeof(pfd));
        pfd.fd = monitor_fd;
        pfd.events = POLLIN;

        ret = poll(&pfd, 1, CAMERA_HOTPLUG_POLL_MS);
        if(ret <= 0) {
            continue;
        }

        if(pfd.revents & POLLIN) {
            struct udev_device *device =
                udev_monitor_receive_device(monitor);

            if(device != NULL) {
                const char *action_text = udev_device_get_action(device);
                const char *devnode = udev_device_get_devnode(device);
                camera_hotplug_action_t action =
                    camera_hotplug_parse_action(action_text);

                if(action != CAMERA_HOTPLUG_NONE && devnode != NULL) {
                    printf("[hotplug] action=%s node=%s\n",
                           action_text,
                           devnode);
                    camera_hotplug_publish(action, devnode);
                }

                udev_device_unref(device);
            }
        }
    }

out:
    if(monitor != NULL) {
        udev_monitor_unref(monitor);
    }
    if(udev != NULL) {
        udev_unref(udev);
    }

    pthread_mutex_lock(&s_mutex);
    s_running = 0;
    pthread_mutex_unlock(&s_mutex);

    printf("[hotplug] monitor stopped\n");
    return NULL;
}

int camera_hotplug_start(void)
{
    int ret;

    pthread_mutex_lock(&s_mutex);
    if(s_thread_created) {
        pthread_mutex_unlock(&s_mutex);
        return 0;
    }

    s_head = 0U;
    s_tail = 0U;
    s_count = 0U;
    s_sequence = 0UL;
    s_event_count = 0UL;
    s_running = 1;
    pthread_mutex_unlock(&s_mutex);

    ret = pthread_create(&s_thread, NULL, camera_hotplug_thread_main, NULL);
    if(ret != 0) {
        pthread_mutex_lock(&s_mutex);
        s_running = 0;
        pthread_mutex_unlock(&s_mutex);
        fprintf(stderr, "[hotplug] pthread_create failed: %d\n", ret);
        return -1;
    }

    pthread_mutex_lock(&s_mutex);
    s_thread_created = 1;
    pthread_mutex_unlock(&s_mutex);

    return 0;
}

void camera_hotplug_stop(void)
{
    int join_needed;

    pthread_mutex_lock(&s_mutex);
    s_running = 0;
    join_needed = s_thread_created;
    pthread_mutex_unlock(&s_mutex);

    if(join_needed) {
        pthread_join(s_thread, NULL);
    }

    pthread_mutex_lock(&s_mutex);
    s_thread_created = 0;
    s_head = 0U;
    s_tail = 0U;
    s_count = 0U;
    pthread_mutex_unlock(&s_mutex);
}

int camera_hotplug_take_event(camera_hotplug_event_t *event)
{
    if(event == NULL) {
        return 0;
    }

    pthread_mutex_lock(&s_mutex);

    if(s_count == 0U) {
        pthread_mutex_unlock(&s_mutex);
        return 0;
    }

    *event = s_queue[s_head];
    s_head = (s_head + 1U) % CAMERA_HOTPLUG_QUEUE_SIZE;
    s_count--;

    pthread_mutex_unlock(&s_mutex);
    return 1;
}

int camera_hotplug_is_running(void)
{
    return camera_hotplug_should_run();
}

unsigned long camera_hotplug_get_event_count(void)
{
    unsigned long count;

    pthread_mutex_lock(&s_mutex);
    count = s_event_count;
    pthread_mutex_unlock(&s_mutex);

    return count;
}
