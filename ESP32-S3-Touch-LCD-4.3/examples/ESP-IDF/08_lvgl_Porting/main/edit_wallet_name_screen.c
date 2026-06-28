#include "edit_wallet_name_screen.h"

#include <string.h>

#include "dashboard.h"
#include "wallet/wallet_profile.h"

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
#define BUTTON_Y            252

typedef struct
{
    lv_obj_t *keyboard;
    lv_obj_t *name_input;
    lv_obj_t *error_label;
} edit_wallet_name_ctx_t;

static edit_wallet_name_ctx_t s_ctx;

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

static void cancel_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    dashboard_create();
}

static void save_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);

    const char *name = lv_textarea_get_text(s_ctx.name_input);

    if (name == NULL || name[0] == '\0') {
        set_error("Empty name");
        return;
    }

    wallet_profile_set_name(name);
    if (!wallet_profile_save()) {
        set_error("Save failed");
        return;
    }

    dashboard_create();
}

static void create_label(lv_obj_t *parent, const char *text, int y)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
    lv_obj_set_pos(label, LABEL_X, y + 15);
}

static lv_obj_t *create_input(lv_obj_t *parent, int y, const char *text)
{
    lv_obj_t *input = lv_textarea_create(parent);
    lv_obj_set_size(input, FORM_W, INPUT_H);
    lv_obj_set_pos(input, FORM_X, y);
    lv_textarea_set_one_line(input, true);
    lv_textarea_set_max_length(input, WALLET_PROFILE_NAME_LEN - 1);
    lv_textarea_set_text(input, text);
    lv_obj_set_style_bg_color(input, COLOR_INPUT_BG, 0);
    lv_obj_set_style_bg_opa(input, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(input, COLOR_INPUT_BORDER, 0);
    lv_obj_set_style_border_width(input, 1, 0);
    lv_obj_set_style_radius(input, 8, 0);
    lv_obj_set_style_text_color(input, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(input, &lv_font_montserrat_16, 0);
    lv_obj_set_style_pad_left(input, 14, 0);
    lv_obj_set_style_pad_right(input, 14, 0);
    lv_obj_add_event_cb(input, input_event_cb, LV_EVENT_ALL, NULL);
    return input;
}

void edit_wallet_name_screen_create(void)
{
    memset(&s_ctx, 0, sizeof(s_ctx));
    wallet_profile_load();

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
    lv_obj_add_event_cb(back, cancel_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "EDIT WALLET NAME");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    create_label(scr, "Wallet Name", 104);
    s_ctx.name_input = create_input(scr, 96, wallet_profile_get_name());

    s_ctx.error_label = lv_label_create(scr);
    lv_label_set_text(s_ctx.error_label, "");
    lv_obj_set_style_text_color(s_ctx.error_label, COLOR_ERROR, 0);
    lv_obj_set_style_text_font(s_ctx.error_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(s_ctx.error_label, FORM_X, 158);

    lv_obj_t *cancel_btn = lv_btn_create(scr);
    lv_obj_set_size(cancel_btn, 205, 52);
    lv_obj_set_pos(cancel_btn, LABEL_X, BUTTON_Y);
    lv_obj_set_style_bg_color(cancel_btn, lv_color_hex(0x151515), 0);
    lv_obj_set_style_bg_opa(cancel_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(cancel_btn, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(cancel_btn, 1, 0);
    lv_obj_set_style_radius(cancel_btn, 8, 0);
    lv_obj_set_style_shadow_width(cancel_btn, 0, 0);
    lv_obj_add_event_cb(cancel_btn, cancel_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *cancel_text = lv_label_create(cancel_btn);
    lv_label_set_text(cancel_text, "CANCEL");
    lv_obj_set_style_text_color(cancel_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(cancel_text, &lv_font_montserrat_16, 0);
    lv_obj_center(cancel_text);

    lv_obj_t *save_btn = lv_btn_create(scr);
    lv_obj_set_size(save_btn, 330, 52);
    lv_obj_set_pos(save_btn, SCREEN_W - LABEL_X - 330, BUTTON_Y);
    lv_obj_set_style_bg_color(save_btn, COLOR_BITCOIN, 0);
    lv_obj_set_style_bg_opa(save_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(save_btn, 8, 0);
    lv_obj_set_style_border_width(save_btn, 0, 0);
    lv_obj_set_style_shadow_width(save_btn, 0, 0);
    lv_obj_set_flex_flow(save_btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(save_btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(save_btn, 10, 0);
    lv_obj_add_event_cb(save_btn, save_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *save_icon = lv_label_create(save_btn);
    lv_label_set_text(save_icon, LV_SYMBOL_SAVE);
    lv_obj_set_style_text_color(save_icon, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(save_icon, &lv_font_montserrat_20, 0);

    lv_obj_t *save_text = lv_label_create(save_btn);
    lv_label_set_text(save_text, "SAVE");
    lv_obj_set_style_text_color(save_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(save_text, &lv_font_montserrat_18, 0);

    lv_scr_load(scr);
}
