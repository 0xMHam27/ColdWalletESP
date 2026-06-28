/**
 * @file comp_keypad.cpp
 * Numeric Keypad Component — 4×3 grid with absolute positions
 *
 * All button positions are hardcoded from the approved design spec.
 * No loops, no calculated offsets.
 *
 * Button centers: X = 286, 400, 514
 * Row Y: 220, 278, 336, 394
 * Button size: 76×48
 */

#include "comp_keypad.h"
#include "theme/theme_wallet.h"

#include <cstdio>
#include <cstdint>

/* Button position = center - size/2 */
#define BTN_LEFT(c)   ((c) - COMP_KEYPAD_BTN_W / 2)
#define BTN_TOP(r)    ((r) - COMP_KEYPAD_BTN_H / 2)

/* Row Y center positions */
static const int ROW_Y[COMP_KEYPAD_ROWS] = {
    COMP_KEYPAD_ROW1_Y,
    COMP_KEYPAD_ROW2_Y,
    COMP_KEYPAD_ROW3_Y,
    COMP_KEYPAD_ROW4_Y,
};

/* Column X center positions */
static const int COL_X[COMP_KEYPAD_COLS] = {
    COMP_KEYPAD_X1,
    COMP_KEYPAD_X2,
    COMP_KEYPAD_X3,
};

/* Key labels and values */
struct key_def_t {
    const char* label;
    char value;
};

static const key_def_t KEY_DEFS[COMP_KEYPAD_ROWS][COMP_KEYPAD_COLS] = {
    { {"1", '1'}, {"2", '2'}, {"3", '3'} },
    { {"4", '4'}, {"5", '5'}, {"6", '6'} },
    { {"7", '7'}, {"8", '8'}, {"9", '9'} },
    { {"DEL", 'D'}, {"0", '0'}, {"OK", 'O'} },
};

static void key_event_cb(lv_event_t* e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;

    comp_keypad_t* ctx = (comp_keypad_t*)lv_event_get_user_data(e);
    lv_obj_t* btn = (lv_obj_t*)lv_event_get_target(e);
    char key = (char)(size_t)lv_obj_get_user_data(btn);

    printf("[KEYPAD] Key pressed: %c\n", key);

    if (ctx->callback) {
        ctx->callback(key, ctx->user_data);
    }
}

comp_keypad_t comp_keypad_create(lv_obj_t* parent)
{
    comp_keypad_t ctx;
    ctx.callback = nullptr;
    ctx.user_data = nullptr;

    /* Container — invisible, sized to grid bounds */
    ctx.container = lv_obj_create(parent);
    lv_obj_set_size(ctx.container, COMP_KEYPAD_TOTAL_W, COMP_KEYPAD_TOTAL_H);
    lv_obj_set_style_bg_opa(ctx.container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ctx.container, 0, 0);
    lv_obj_set_style_pad_all(ctx.container, 0, 0);
    lv_obj_remove_flag(ctx.container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(ctx.container, LV_OBJ_FLAG_CLICKABLE);

    /* Create 12 buttons at absolute positions */
    for (int row = 0; row < COMP_KEYPAD_ROWS; row++) {
        for (int col = 0; col < COMP_KEYPAD_COLS; col++) {
            const key_def_t* kd = &KEY_DEFS[row][col];

            /* Absolute position: center - size/2 */
            int32_t x = COL_X[col] - COMP_KEYPAD_BTN_W / 2;
            int32_t y = ROW_Y[row] - COMP_KEYPAD_BTN_H / 2;

            /* Offset relative to container position on screen */
            /* Container is placed at KEYPAD_ORIGIN_X, KEYPAD_ORIGIN_Y on screen */
            /* But buttons are positioned inside container, so use 0-based coords */
            /* We need container-relative coords. Container top-left = (362, 196) */
            /* Button at screen (248, 196) → container (0, 0) */
            int32_t cx = x - (COMP_KEYPAD_X1 - COMP_KEYPAD_BTN_W / 2);
            int32_t cy = y - (COMP_KEYPAD_ROW1_Y - COMP_KEYPAD_BTN_H / 2);

            lv_obj_t* btn = lv_button_create(ctx.container);
            lv_obj_set_size(btn, COMP_KEYPAD_BTN_W, COMP_KEYPAD_BTN_H);
            lv_obj_set_pos(btn, cx, cy);

            /* Button style */
            lv_obj_set_style_bg_color(btn, THEME_COLOR_SURFACE, 0);
            lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
            lv_obj_set_style_radius(btn, 8, 0);
            lv_obj_set_style_border_color(btn, THEME_COLOR_INACTIVE, 0);
            lv_obj_set_style_border_width(btn, 1, 0);
            lv_obj_set_style_shadow_width(btn, 0, 0);

            /* Pressed style */
            lv_obj_set_style_bg_color(btn, lv_color_hex(0x2A2A2A), LV_STATE_PRESSED);
            lv_obj_set_style_border_color(btn, lv_color_hex(0x888888), LV_STATE_PRESSED);

            /* Label */
            lv_obj_t* lbl = lv_label_create(btn);
            lv_label_set_text(lbl, kd->label);
            lv_obj_center(lbl);
            lv_obj_set_style_text_color(lbl, THEME_COLOR_TEXT, 0);
            lv_obj_set_style_text_font(lbl, &lv_font_montserrat_24, 0);

            /* DEL: orange text */
            if (kd->value == 'D') {
                lv_obj_set_style_text_color(lbl, THEME_COLOR_BITCOIN, 0);
            }

            /* OK: orange text + orange border */
            if (kd->value == 'O') {
                lv_obj_set_style_text_color(lbl, THEME_COLOR_BITCOIN, 0);
                lv_obj_set_style_border_color(btn, THEME_COLOR_BITCOIN, 0);
                lv_obj_set_style_border_width(btn, 2, 0);
            }

            /* Event */
            lv_obj_add_event_cb(btn, key_event_cb, LV_EVENT_CLICKED, &ctx);
            lv_obj_set_user_data(btn, (void*)(size_t)kd->value);
        }
    }

    return ctx;
}

void comp_keypad_set_callback(comp_keypad_t* ctx, comp_keypad_cb_t cb, void* user_data)
{
    ctx->callback = cb;
    ctx->user_data = user_data;
}
