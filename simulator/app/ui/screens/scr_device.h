/**
 * @file scr_device.h
 * Device Screen — Phase 3.1C-A
 */
#ifndef SCR_DEVICE_H
#define SCR_DEVICE_H

#include "lvgl/lvgl.h"

lv_obj_t* scr_device_create(void);
void scr_device_set_back_to_settings(bool enabled);

#endif /* SCR_DEVICE_H */
