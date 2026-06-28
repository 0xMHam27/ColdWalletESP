#include "scr_lock.h"

#include "services/auto_lock.h"

#define SCREEN_W            800
#define SCREEN_H            480

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_BUTTON_BG     lv_color_hex(0x1E1E1E)
#define COLOR_BUTTON_BORDER lv_color_hex(0xF7931A)

static void unlock_event_cb(lv_event_t* e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) {
        return;
    }

    auto_lock_restore_previous_screen();
}

lv_obj_t* scr_lock_create(void)
{
    lv_obj_t* scr = lv_obj_create(nullptr);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* stack = lv_obj_create(scr);
    lv_obj_set_size(stack, 320, 250);
    lv_obj_center(stack);
    lv_obj_set_style_bg_opa(stack, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(stack, 0, 0);
    lv_obj_set_style_pad_all(stack, 0, 0);
    lv_obj_set_style_pad_row(stack, 24, 0);
    lv_obj_remove_flag(stack, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(stack, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(stack, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t* title = lv_label_create(stack);
    lv_label_set_text(title, "WALLET LOCKED");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_t* subtitle = lv_label_create(stack);
    lv_label_set_text(subtitle, "ColdWalletESP");
    lv_obj_set_style_text_color(subtitle, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(subtitle, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_align(subtitle, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_t* unlock = lv_button_create(stack);
    lv_obj_set_size(unlock, 180, 54);
    lv_obj_set_style_bg_color(unlock, COLOR_BUTTON_BG, 0);
    lv_obj_set_style_bg_opa(unlock, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(unlock, COLOR_BUTTON_BORDER, 0);
    lv_obj_set_style_border_width(unlock, 2, 0);
    lv_obj_set_style_radius(unlock, 8, 0);
    lv_obj_add_event_cb(unlock, unlock_event_cb, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* unlock_label = lv_label_create(unlock);
    lv_label_set_text(unlock_label, "Unlock");
    lv_obj_set_style_text_color(unlock_label, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(unlock_label, &lv_font_montserrat_18, 0);
    lv_obj_center(unlock_label);

    return scr;
}
