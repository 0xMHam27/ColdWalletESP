#include "lock_screen.h"

#include "auto_lock.h"
#include "lvgl.h"

#define SCREEN_W            800
#define SCREEN_H            480

#define COLOR_SCREEN_BG     lv_color_hex(0x000000)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_GREEN         lv_color_hex(0x22C55E)

static void unlock_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) {
        return;
    }

    auto_lock_restore_previous_screen();
}

void lock_screen_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(scr, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(scr, unlock_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *stack = lv_obj_create(scr);
    lv_obj_set_size(stack, SCREEN_W, SCREEN_H);
    lv_obj_center(stack);
    lv_obj_set_style_bg_opa(stack, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(stack, 0, 0);
    lv_obj_set_style_pad_all(stack, 0, 0);
    lv_obj_set_style_pad_row(stack, 18, 0);
    lv_obj_clear_flag(stack, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(stack, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(stack, unlock_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_set_flex_flow(stack, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(stack, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *title = lv_label_create(stack);
    lv_label_set_text(title, "WALLET LOCKED");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_t *subtitle = lv_label_create(stack);
    lv_label_set_text(subtitle, "ColdWalletESP");
    lv_obj_set_style_text_color(subtitle, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(subtitle, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_align(subtitle, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_t *instruction = lv_label_create(stack);
    lv_label_set_text(instruction, "Tap anywhere to unlock");
    lv_obj_set_style_text_color(instruction, COLOR_GREEN, 0);
    lv_obj_set_style_text_font(instruction, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_align(instruction, LV_TEXT_ALIGN_CENTER, 0);

    lv_scr_load_anim(scr, LV_SCR_LOAD_ANIM_FADE_IN, 200, 0, false);
}

