#include "lvgl/lvgl.h"

#include <stdint.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* GUI Guider generated headers */
#include "gui_guider.h"
#include "events_init.h"
#include "custom.h"
#include "app_config.h"

lv_ui guider_ui;

static app_config_t g_app_config;
static volatile sig_atomic_t g_stop_requested;

static void app_signal_handler(int signo)
{
    (void)signo;
    g_stop_requested = 1;
}

static lv_display_t *linux_display_init(const app_config_t *cfg)
{
    const char *device = "/dev/fb0";
    lv_display_t *display;

    if(cfg != NULL && cfg->fb_device[0] != '\0') {
        device = cfg->fb_device;
    }

    display = lv_linux_fbdev_create();
    if(display == NULL) {
        fprintf(stderr, "Failed to create framebuffer display\n");
        return NULL;
    }

    lv_linux_fbdev_set_file(display, device);
    lv_display_set_default(display);

    printf("Framebuffer device: %s\n", device);

    return display;
}

static lv_indev_t *linux_touch_init(lv_display_t *display,
                                    const app_config_t *cfg)
{
#if LV_USE_EVDEV
    const char *device = "/dev/input/event1";
    lv_indev_t *touch;

    if(cfg != NULL && cfg->touch_device[0] != '\0') {
        device = cfg->touch_device;
    }

    touch = lv_evdev_create(LV_INDEV_TYPE_POINTER, device);
    if(touch == NULL) {
        fprintf(stderr,
                "Warning: failed to open touch device: %s\n",
                device);
        return NULL;
    }

    lv_indev_set_display(touch, display);

    printf("Touch device: %s\n", device);

    /*
     * If the touch X/Y axes are swapped on a new panel, enable this after
     * checking the evdev coordinate output.
     */
    /* lv_evdev_set_swap_axes(touch, true); */

    /*
     * If the touch chip reports raw coordinates instead of screen
     * coordinates, add calibration here after measuring min/max values.
     */
    /*
    lv_evdev_set_calibration(touch, 0, 0, 4095, 4095);
    */

    return touch;
#else
    (void)display;
    (void)cfg;

    return NULL;
#endif
}

int main(void)
{
    struct sigaction action;

    setvbuf(stdout, NULL, _IOLBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    memset(&action, 0, sizeof(action));
    action.sa_handler = app_signal_handler;
    sigemptyset(&action.sa_mask);
    sigaction(SIGINT, &action, NULL);
    sigaction(SIGTERM, &action, NULL);

    app_config_load(&g_app_config, NULL);

    lv_init();

    lv_display_t *display = linux_display_init(&g_app_config);
    if(display == NULL) {
        return EXIT_FAILURE;
    }

    linux_touch_init(display, &g_app_config);

    setup_ui(&guider_ui);
    events_init(&guider_ui);
    custom_init_with_config(&guider_ui, &g_app_config);

    while(!g_stop_requested) {
        uint32_t wait_time = lv_timer_handler();

        if(wait_time < 1U) {
            wait_time = 1U;
        }
        else if(wait_time > 10U) {
            wait_time = 10U;
        }

        usleep(wait_time * 1000U);
    }

    printf("[imx6ull-industrial-camera] stop requested, shutting down cleanly\n");
    custom_deinit();
    lv_deinit();

    return EXIT_SUCCESS;
}
