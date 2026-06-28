/**
 * @file hal.h
 * Hardware Abstraction Layer interface for ColdWalletESP
 *
 * This layer initializes display and input devices.
 * Current implementation: SDL2 (desktop)
 * Future implementation: ESP32 (hardware)
 */

#ifndef HAL_H
#define HAL_H

#include "lvgl/lvgl.h"

/**
 * Initialize the HAL layer (display + input devices)
 * @param hor_res  Horizontal resolution (800)
 * @param ver_res  Vertical resolution (480)
 * @return Pointer to the created display
 */
lv_display_t* hal_init(int32_t hor_res, int32_t ver_res);

/**
 * Deinitialize the HAL layer
 */
void hal_deinit(void);

#endif /* HAL_H */
