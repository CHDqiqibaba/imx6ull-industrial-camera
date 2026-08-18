#ifndef CAMERA_HOTPLUG_H
#define CAMERA_HOTPLUG_H

#ifdef __cplusplus
extern "C" {
#endif

#define CAMERA_HOTPLUG_DEVICE_MAX 64

typedef enum {
    CAMERA_HOTPLUG_NONE = 0,
    CAMERA_HOTPLUG_ADD,
    CAMERA_HOTPLUG_REMOVE,
    CAMERA_HOTPLUG_CHANGE,
} camera_hotplug_action_t;

typedef struct {
    camera_hotplug_action_t action;
    char devnode[CAMERA_HOTPLUG_DEVICE_MAX];
    unsigned long sequence;
} camera_hotplug_event_t;

int camera_hotplug_start(void);
void camera_hotplug_stop(void);
int camera_hotplug_take_event(camera_hotplug_event_t *event);
int camera_hotplug_is_running(void);
unsigned long camera_hotplug_get_event_count(void);

#ifdef __cplusplus
}
#endif

#endif
