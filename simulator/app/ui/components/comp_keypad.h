/**
 * @file comp_keypad.h
 * Numeric Keypad Component — 4×3 grid (1-9, DEL, 0, OK)
 *
 * Fixed absolute coordinates. No flex. No calculated positions.
 *
 * Button size: 76×48
 * Button centers: X = 286, 400, 514
 * Row Y: 220, 278, 336, 394
 * Container: 188×222
 */

#ifndef COMP_KEYPAD_H
#define COMP_KEYPAD_H

#include "lvgl/lvgl.h"

#define COMP_KEYPAD_COLS    3
#define COMP_KEYPAD_ROWS    4
#define COMP_KEYPAD_BTN_W   76
#define COMP_KEYPAD_BTN_H   48

/* Grid dimensions for container sizing */
#define COMP_KEYPAD_TOTAL_W 188
#define COMP_KEYPAD_TOTAL_H 222

/* Button center X positions */
#define COMP_KEYPAD_X1  286
#define COMP_KEYPAD_X2  400
#define COMP_KEYPAD_X3  514

/* Button top Y positions (center Y - height/2) */
#define COMP_KEYPAD_ROW1_Y  220
#define COMP_KEYPAD_ROW2_Y  278
#define COMP_KEYPAD_ROW3_Y  336
#define COMP_KEYPAD_ROW4_Y  394

typedef void (*comp_keypad_cb_t)(char key, void* user_data);

typedef struct {
    lv_obj_t* container;
    comp_keypad_cb_t callback;
    void* user_data;
} comp_keypad_t;

comp_keypad_t comp_keypad_create(lv_obj_t* parent);
void comp_keypad_set_callback(comp_keypad_t* ctx, comp_keypad_cb_t cb, void* user_data);

#endif /* COMP_KEYPAD_H */
