/**
 * @file scr_pin.h
 * PIN Entry Screen — Ready state only (Phase 2.1)
 *
 * Shows Bitcoin logo, title, subtitle, 6-dot indicator, numeric keypad,
 * and footer. No PIN validation logic.
 */

#ifndef SCR_PIN_H
#define SCR_PIN_H

#include "lvgl/lvgl.h"

/**
 * Create the PIN entry screen
 * @return Screen object
 */
lv_obj_t* scr_pin_create(void);

#endif /* SCR_PIN_H */
