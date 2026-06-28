/**
 * @file hal_sdl.cpp
 * SDL2 HAL implementation for ColdWalletESP Desktop Simulator
 *
 * Responsibilities:
 * - Create SDL2 window (800x480)
 * - Register LVGL display driver
 * - Register LVGL input devices (mouse, keyboard)
 */

#include "hal.h"
#include "app/ui/services/auto_lock.h"

static void touch_activity_event_cb(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSED ||
        code == LV_EVENT_PRESSING ||
        code == LV_EVENT_CLICKED ||
        code == LV_EVENT_RELEASED) {
        auto_lock_note_activity();
    }
}

lv_display_t* hal_init(int32_t hor_res, int32_t ver_res)
{
    /* Create default input device group */
    lv_group_t* g = lv_group_create();
    lv_group_set_default(g);

    /* Create SDL2 window with display driver */
    lv_display_t* disp = lv_sdl_window_create(hor_res, ver_res);
    lv_display_set_default(disp);

    /* Create mouse input device */
    lv_indev_t* mouse = lv_sdl_mouse_create();
    lv_indev_set_display(mouse, disp);
    lv_indev_set_group(mouse, g);
    lv_indev_add_event_cb(mouse, touch_activity_event_cb, LV_EVENT_ALL, nullptr);

    /* Create mousewheel input device */
    lv_indev_t* mousewheel = lv_sdl_mousewheel_create();
    lv_indev_set_display(mousewheel, disp);

    /* Create keyboard input device */
    lv_indev_t* keyboard = lv_sdl_keyboard_create();
    lv_indev_set_display(keyboard, disp);
    lv_indev_set_group(keyboard, g);

    return disp;
}

void hal_deinit(void)
{
    /* SDL2 cleanup is handled by LVGL internally */
}
