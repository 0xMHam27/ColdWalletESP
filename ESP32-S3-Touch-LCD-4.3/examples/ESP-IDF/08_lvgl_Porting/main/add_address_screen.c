#include "add_address_screen.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "address_book_screen.h"
#include "icon_securesend.h"
#include "wallet/address_book.h"

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_BACK_BTN      lv_color_hex(0xB0B0B0)
#define COLOR_ERROR         lv_color_hex(0xFF1744)
#define COLOR_INPUT_BG      lv_color_hex(0x1E1E1E)
#define COLOR_INPUT_BORDER  lv_color_hex(0x2A2A2A)

#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define FORM_X              230
#define LABEL_X             42
#define FORM_W              520
#define INPUT_H             48
#define SAVE_Y              338

typedef struct
{
    lv_obj_t *keyboard;
    lv_obj_t *name_input;
    lv_obj_t *address_input;
    lv_obj_t *favorite_switch;
    lv_obj_t *error_label;
    lv_obj_t *toast;
} add_address_ctx_t;

static add_address_ctx_t s_ctx;

static bool validate_address_format(const char *address)
{
    return address != NULL && address[0] == '0' && address[1] == 'x';
}

static void set_error(const char *message)
{
    lv_label_set_text(s_ctx.error_label, message == NULL ? "" : message);
}

static void keyboard_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        if (s_ctx.keyboard != NULL) {
            lv_obj_add_flag(s_ctx.keyboard, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

static void input_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);

    if (code == LV_EVENT_FOCUSED) {
        set_error("");
        if (s_ctx.keyboard == NULL) {
            s_ctx.keyboard = lv_keyboard_create(lv_scr_act());
            lv_obj_set_size(s_ctx.keyboard, SCREEN_W, 190);
            lv_obj_align(s_ctx.keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
            lv_obj_set_style_bg_color(s_ctx.keyboard, lv_color_hex(0x2A2A2A), 0);
            lv_obj_set_style_bg_opa(s_ctx.keyboard, LV_OPA_COVER, 0);
            lv_obj_add_event_cb(s_ctx.keyboard, keyboard_event_cb, LV_EVENT_ALL, NULL);
        }

        lv_obj_clear_flag(s_ctx.keyboard, LV_OBJ_FLAG_HIDDEN);
        lv_keyboard_set_textarea(s_ctx.keyboard, target);
    }
}

static void return_to_address_book_cb(lv_timer_t *timer)
{
    lv_timer_del(timer);
    address_book_screen_create(address_book_screen_current_mode());
}

static void show_success_and_return(void)
{
    lv_label_set_text(s_ctx.toast, "Address saved");
    lv_obj_clear_flag(s_ctx.toast, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_ctx.toast);
    lv_timer_create(return_to_address_book_cb, 1500, NULL);
}

static void back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    address_book_screen_create(address_book_screen_current_mode());
}

static void save_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);

    const char *name = lv_textarea_get_text(s_ctx.name_input);
    const char *address = lv_textarea_get_text(s_ctx.address_input);
    uint8_t new_idx = address_book_count();
    bool favorite = lv_obj_has_state(s_ctx.favorite_switch, LV_STATE_CHECKED);

    if (name == NULL || name[0] == '\0') {
        set_error("Empty name");
        return;
    }
    if (address == NULL || !validate_address_format(address)) {
        set_error("Invalid address");
        return;
    }
    if (!address_book_add(name, address)) {
        set_error("Invalid address");
        return;
    }
    if (favorite && !address_book_set_favorite(new_idx)) {
        set_error("Invalid favorite");
        return;
    }
    if (!address_book_save()) {
        set_error("Save failed");
        return;
    }

    show_success_and_return();
}

static void create_label(lv_obj_t *parent, const char *text, int y)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
    lv_obj_set_pos(label, LABEL_X, y + 15);
}

static lv_obj_t *create_input(lv_obj_t *parent, int y, const char *placeholder, uint32_t max_len)
{
    lv_obj_t *input = lv_textarea_create(parent);
    lv_obj_set_size(input, FORM_W, INPUT_H);
    lv_obj_set_pos(input, FORM_X, y);
    lv_textarea_set_one_line(input, true);
    lv_textarea_set_placeholder_text(input, placeholder);
    lv_textarea_set_max_length(input, max_len);
    lv_obj_set_style_bg_color(input, COLOR_INPUT_BG, 0);
    lv_obj_set_style_bg_opa(input, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(input, COLOR_INPUT_BORDER, 0);
    lv_obj_set_style_border_width(input, 1, 0);
    lv_obj_set_style_radius(input, 8, 0);
    lv_obj_set_style_text_color(input, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(input, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(input, COLOR_TEXT_DIM, LV_PART_TEXTAREA_PLACEHOLDER);
    lv_obj_set_style_pad_left(input, 14, 0);
    lv_obj_set_style_pad_right(input, 14, 0);
    lv_obj_add_event_cb(input, input_event_cb, LV_EVENT_ALL, NULL);
    return input;
}

void add_address_screen_create(void)
{
    memset(&s_ctx, 0, sizeof(s_ctx));
    address_book_init();

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *back = lv_label_create(scr);
    lv_label_set_text(back, LV_SYMBOL_LEFT " BACK");
    lv_obj_set_style_text_color(back, COLOR_BACK_BTN, 0);
    lv_obj_set_style_text_font(back, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(back, MARGIN_X, 18);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, back_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "ADD NEW ADDRESS");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    create_label(scr, "Name", 86);
    s_ctx.name_input = create_input(scr, 78, "e.g. My Exchange", 31);

    create_label(scr, "Address (0x...)", 164);
    s_ctx.address_input = create_input(scr, 156, "0x1234....abcd", 42);
    lv_obj_set_style_pad_right(s_ctx.address_input, 46, 0);

    lv_obj_t *clipboard = lv_label_create(s_ctx.address_input);
    lv_label_set_text(clipboard, LV_SYMBOL_PASTE);
    lv_obj_set_style_text_color(clipboard, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(clipboard, &lv_font_montserrat_18, 0);
    lv_obj_align(clipboard, LV_ALIGN_RIGHT_MID, -14, 0);
    lv_obj_add_flag(clipboard, LV_OBJ_FLAG_EVENT_BUBBLE);

    create_label(scr, "Favorite", 242);
    s_ctx.favorite_switch = lv_switch_create(scr);
    lv_obj_set_size(s_ctx.favorite_switch, 56, 30);
    lv_obj_set_pos(s_ctx.favorite_switch, FORM_X + FORM_W - 56, 251);
    lv_obj_set_style_bg_color(s_ctx.favorite_switch, lv_color_hex(0x3A3A3A), 0);
    lv_obj_set_style_bg_color(s_ctx.favorite_switch, COLOR_BITCOIN, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(s_ctx.favorite_switch, COLOR_TEXT, LV_PART_KNOB);

    s_ctx.error_label = lv_label_create(scr);
    lv_label_set_text(s_ctx.error_label, "");
    lv_obj_set_style_text_color(s_ctx.error_label, COLOR_ERROR, 0);
    lv_obj_set_style_text_font(s_ctx.error_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(s_ctx.error_label, FORM_X, 292);

    lv_obj_t *save_btn = lv_btn_create(scr);
    lv_obj_set_size(save_btn, SCREEN_W - 2 * LABEL_X, 52);
    lv_obj_set_pos(save_btn, LABEL_X, SAVE_Y);
    lv_obj_set_style_bg_color(save_btn, COLOR_BITCOIN, 0);
    lv_obj_set_style_bg_opa(save_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(save_btn, 12, 0);
    lv_obj_set_style_border_width(save_btn, 0, 0);
    lv_obj_set_style_shadow_width(save_btn, 0, 0);
    lv_obj_set_flex_flow(save_btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(save_btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(save_btn, 10, 0);
    lv_obj_add_event_cb(save_btn, save_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *save_icon = lv_img_create(save_btn);
    lv_img_set_src(save_icon, &icon_securesend);
    lv_img_set_zoom(save_icon, 192);
    lv_obj_set_style_img_recolor(save_icon, COLOR_TEXT, 0);
    lv_obj_set_style_img_recolor_opa(save_icon, LV_OPA_COVER, 0);

    lv_obj_t *save_text = lv_label_create(save_btn);
    lv_label_set_text(save_text, "SAVE ADDRESS");
    lv_obj_set_style_text_color(save_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(save_text, &lv_font_montserrat_18, 0);

    s_ctx.toast = lv_label_create(scr);
    lv_label_set_text(s_ctx.toast, "Address saved");
    lv_obj_set_style_text_color(s_ctx.toast, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(s_ctx.toast, &lv_font_montserrat_16, 0);
    lv_obj_set_style_bg_color(s_ctx.toast, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(s_ctx.toast, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_ctx.toast, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(s_ctx.toast, 1, 0);
    lv_obj_set_style_radius(s_ctx.toast, 6, 0);
    lv_obj_set_style_pad_left(s_ctx.toast, 14, 0);
    lv_obj_set_style_pad_right(s_ctx.toast, 14, 0);
    lv_obj_set_style_pad_top(s_ctx.toast, 8, 0);
    lv_obj_set_style_pad_bottom(s_ctx.toast, 8, 0);
    lv_obj_align(s_ctx.toast, LV_ALIGN_BOTTOM_MID, 0, -32);
    lv_obj_add_flag(s_ctx.toast, LV_OBJ_FLAG_HIDDEN);

    lv_scr_load(scr);
}
