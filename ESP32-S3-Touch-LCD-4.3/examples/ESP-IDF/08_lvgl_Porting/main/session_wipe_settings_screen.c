/*
 * session_wipe_settings_screen.c - RAM-only Session Wipe settings screen.
 */

#include "session_wipe_settings_screen.h"

#include "security_screen.h"
#include "session_wipe.h"

#include <stdint.h>

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_BUTTON_DARK   lv_color_hex(0x2A2A2A)
#define COLOR_BACK_BTN      lv_color_hex(0xB0B0B0)

#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define CARD_RADIUS         12

static session_wipe_mode_t s_selected_mode = SESSION_WIPE_MINIMAL;
static lv_obj_t *s_current_value = NULL;
static lv_obj_t *s_options[3] = { NULL, NULL, NULL };

static lv_obj_t *create_button(lv_obj_t *parent, int x, int y, int w, int h,
                               const char *text, lv_color_t bg)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, w, h);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_style_bg_color(btn, bg, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_color(lbl, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl);
    lv_obj_add_flag(lbl, LV_OBJ_FLAG_EVENT_BUBBLE);

    return btn;
}

static void update_option_state(void)
{
    for (int i = 0; i < 3; i++) {
        if (s_options[i] == NULL) {
            continue;
        }

        if (i == (int)s_selected_mode) {
            lv_obj_add_state(s_options[i], LV_STATE_CHECKED);
        } else {
            lv_obj_clear_state(s_options[i], LV_STATE_CHECKED);
        }
    }

    if (s_current_value) {
        switch (s_selected_mode) {
            case SESSION_WIPE_RELAXED:
                lv_label_set_text(s_current_value, "Relaxed");
                break;
            case SESSION_WIPE_AGGRESSIVE:
                lv_label_set_text(s_current_value, "Aggressive");
                break;
            case SESSION_WIPE_MINIMAL:
            default:
                lv_label_set_text(s_current_value, "Minimal");
                break;
        }
    }
}

static void option_click_cb(lv_event_t *e)
{
    s_selected_mode = (session_wipe_mode_t)(intptr_t)lv_event_get_user_data(e);
    update_option_state();
}

static void apply_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    session_wipe_set_mode(s_selected_mode);
    security_screen_create();
}

static void cancel_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    security_screen_create();
}

static lv_obj_t *create_option(lv_obj_t *parent, int y, const char *text,
                               session_wipe_mode_t mode)
{
    lv_obj_t *option = lv_checkbox_create(parent);
    lv_checkbox_set_text(option, text);
    lv_obj_set_pos(option, 36, y);
    lv_obj_set_style_text_color(option, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(option, &lv_font_montserrat_20, 0);
    lv_obj_set_style_bg_color(option, COLOR_CARD_BG, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(option, COLOR_BITCOIN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_border_color(option, COLOR_BITCOIN, LV_PART_INDICATOR);
    lv_obj_set_style_border_width(option, 2, LV_PART_INDICATOR);
    lv_obj_set_style_radius(option, 12, LV_PART_INDICATOR);
    lv_obj_add_event_cb(option, option_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)mode);
    return option;
}

void session_wipe_settings_screen_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    s_selected_mode = session_wipe_get_mode();
    s_current_value = NULL;
    for (int i = 0; i < 3; i++) {
        s_options[i] = NULL;
    }

    lv_obj_t *back = lv_label_create(scr);
    lv_label_set_text(back, LV_SYMBOL_LEFT " BACK");
    lv_obj_set_style_text_color(back, COLOR_BACK_BTN, 0);
    lv_obj_set_style_text_font(back, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(back, MARGIN_X, 18);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, cancel_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "Session Wipe");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t *card = lv_obj_create(scr);
    lv_obj_remove_style_all(card);
    lv_obj_set_size(card, SCREEN_W - 2 * MARGIN_X, 330);
    lv_obj_set_pos(card, MARGIN_X, TOP_BAR_H + 18);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, CARD_RADIUS, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *current_label = lv_label_create(card);
    lv_label_set_text(current_label, "Current Mode");
    lv_obj_set_style_text_color(current_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(current_label, &lv_font_montserrat_16, 0);
    lv_obj_set_pos(current_label, 36, 30);

    s_current_value = lv_label_create(card);
    lv_obj_set_style_text_color(s_current_value, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(s_current_value, &lv_font_montserrat_20, 0);
    lv_obj_set_pos(s_current_value, 36, 56);

    s_options[SESSION_WIPE_MINIMAL] = create_option(card, 108, "Minimal", SESSION_WIPE_MINIMAL);
    s_options[SESSION_WIPE_RELAXED] = create_option(card, 154, "Relaxed", SESSION_WIPE_RELAXED);
    s_options[SESSION_WIPE_AGGRESSIVE] = create_option(card, 200, "Aggressive", SESSION_WIPE_AGGRESSIVE);
    update_option_state();

    lv_obj_t *cancel = create_button(card, 36, 260, 320, 46, "Cancel", COLOR_BUTTON_DARK);
    lv_obj_add_event_cb(cancel, cancel_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *apply = create_button(card, 412, 260, 320, 46, "Apply", COLOR_BITCOIN);
    lv_obj_add_event_cb(apply, apply_click_cb, LV_EVENT_CLICKED, NULL);

    lv_scr_load(scr);
}
