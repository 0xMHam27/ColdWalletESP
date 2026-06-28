/**
 * @file scr_onboarding_pin.cpp
 * Simulator-only onboarding PIN creation flow.
 */

#include "scr_onboarding_pin.h"
#include "scr_seed_confirm.h"
#include "theme/theme_wallet.h"

#include <cstring>

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_BUTTON_BG     lv_color_hex(0x2A2A2A)
#define COLOR_SUCCESS       lv_color_hex(0x22C55E)

#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define CARD_RADIUS         12
#define PIN_LEN             4

struct onboarding_pin_ctx_t {
    lv_obj_t* dots[PIN_LEN];
    lv_obj_t* status;
    lv_obj_t* ok_btn;
    char first_pin[PIN_LEN + 1];
    char current_pin[PIN_LEN + 1];
    int current_len;
    bool confirming;
};

static onboarding_pin_ctx_t s_ctx;

static void show_pin_screen(bool confirming);

static void make_screen_base(lv_obj_t* scr)
{
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
}

static void add_header(lv_obj_t* scr, bool confirming)
{
    lv_obj_t* title = lv_label_create(scr);
    lv_label_set_text(title, confirming ? "CONFIRM PIN" : "CREATE PIN");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t* battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);
}

static lv_obj_t* create_card(lv_obj_t* parent)
{
    lv_obj_t* card = lv_obj_create(parent);
    lv_obj_remove_style_all(card);
    lv_obj_set_size(card, SCREEN_W - 2 * MARGIN_X, 380);
    lv_obj_set_pos(card, MARGIN_X, TOP_BAR_H + 16);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, CARD_RADIUS, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    return card;
}

static lv_obj_t* create_button(lv_obj_t* parent, int x, int y, int w, int h,
                               const char* text, lv_color_t bg)
{
    lv_obj_t* btn = lv_button_create(parent);
    lv_obj_set_size(btn, w, h);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_style_bg_color(btn, bg, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_border_color(btn, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x333333), LV_STATE_PRESSED);

    lv_obj_t* lbl = lv_label_create(btn);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_color(lbl, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_20, 0);
    lv_obj_center(lbl);
    lv_obj_add_flag(lbl, LV_OBJ_FLAG_EVENT_BUBBLE);

    return btn;
}

static void refresh_dots()
{
    for (int i = 0; i < PIN_LEN; i++) {
        lv_color_t fill = (i < s_ctx.current_len) ? COLOR_BITCOIN : COLOR_SCREEN_BG;
        lv_obj_set_style_bg_color(s_ctx.dots[i], fill, 0);
    }

    if (s_ctx.ok_btn) {
        if (s_ctx.current_len == PIN_LEN) {
            lv_obj_remove_state(s_ctx.ok_btn, LV_STATE_DISABLED);
        } else {
            lv_obj_add_state(s_ctx.ok_btn, LV_STATE_DISABLED);
        }
    }
}

static void reset_entry()
{
    s_ctx.current_len = 0;
    s_ctx.current_pin[0] = '\0';
    refresh_dots();
}

static void complete_pin_entry()
{
    if (!s_ctx.confirming) {
        memcpy(s_ctx.first_pin, s_ctx.current_pin, sizeof(s_ctx.first_pin));
        show_pin_screen(true);
        return;
    }

    if (strcmp(s_ctx.first_pin, s_ctx.current_pin) != 0) {
        lv_label_set_text(s_ctx.status, "PINs do not match. Enter again.");
        lv_obj_set_style_text_color(s_ctx.status, THEME_COLOR_WARNING, 0);
        reset_entry();
        return;
    }

    scr_seed_confirm_start_confirmation();
}

static void on_key_clicked(lv_event_t* e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;

    char key = (char)(size_t)lv_obj_get_user_data((lv_obj_t*)lv_event_get_target(e));

    if (key == 'D') {
        if (s_ctx.current_len > 0) {
            s_ctx.current_len--;
            s_ctx.current_pin[s_ctx.current_len] = '\0';
            refresh_dots();
        }
        return;
    }

    if (key == 'O') {
        if (s_ctx.current_len == PIN_LEN) {
            complete_pin_entry();
        }
        return;
    }

    if (key >= '0' && key <= '9' && s_ctx.current_len < PIN_LEN) {
        s_ctx.current_pin[s_ctx.current_len++] = key;
        s_ctx.current_pin[s_ctx.current_len] = '\0';
        refresh_dots();

        if (s_ctx.current_len == PIN_LEN) {
            lv_label_set_text(s_ctx.status, "Press OK to continue.");
            lv_obj_set_style_text_color(s_ctx.status, COLOR_SUCCESS, 0);
        }
    }
}

static void add_keypad(lv_obj_t* card)
{
    static const char* labels[4][3] = {
        { "1", "2", "3" },
        { "4", "5", "6" },
        { "7", "8", "9" },
        { LV_SYMBOL_BACKSPACE, "0", "OK" },
    };
    static const char values[4][3] = {
        { '1', '2', '3' },
        { '4', '5', '6' },
        { '7', '8', '9' },
        { 'D', '0', 'O' },
    };

    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 3; col++) {
            lv_obj_t* btn = create_button(card,
                                          248 + col * 114,
                                          152 + row * 52,
                                          76,
                                          42,
                                          labels[row][col],
                                          COLOR_BUTTON_BG);
            if (values[row][col] == 'D' || values[row][col] == 'O') {
                lv_obj_set_style_border_color(btn, COLOR_BITCOIN, 0);
            }
            if (values[row][col] == 'O') {
                s_ctx.ok_btn = btn;
                lv_obj_add_state(btn, LV_STATE_DISABLED);
                lv_obj_set_style_bg_color(btn, lv_color_hex(0x171717), LV_STATE_DISABLED);
                lv_obj_set_style_border_color(btn, COLOR_CARD_BORDER, LV_STATE_DISABLED);
                lv_obj_set_style_text_opa(btn, LV_OPA_50, LV_STATE_DISABLED);
            }
            lv_obj_set_user_data(btn, (void*)(size_t)values[row][col]);
            lv_obj_add_event_cb(btn, on_key_clicked, LV_EVENT_CLICKED, nullptr);
        }
    }
}

static void show_pin_screen(bool confirming)
{
    s_ctx.confirming = confirming;
    s_ctx.current_len = 0;
    s_ctx.current_pin[0] = '\0';
    s_ctx.ok_btn = nullptr;

    lv_obj_t* scr = lv_obj_create(nullptr);
    make_screen_base(scr);
    add_header(scr, confirming);

    lv_obj_t* card = create_card(scr);

    lv_obj_t* step = lv_label_create(card);
    lv_label_set_text(step, confirming ? "STEP 4 OF 7" : "STEP 3 OF 7");
    lv_obj_set_style_text_color(step, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(step, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(step, 26, 20);

    lv_obj_t* title = lv_label_create(card);
    lv_label_set_text(title, confirming ? "Confirm device PIN" : "Create device PIN");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_set_pos(title, 24, 52);

    lv_obj_t* body = lv_label_create(card);
    lv_label_set_text(body, confirming ? "Re-enter the same 4-digit PIN before seed confirmation."
                                       : "Choose a 4-digit PIN for the onboarding simulator review.");
    lv_obj_set_width(body, 690);
    lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(body, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(body, &lv_font_montserrat_16, 0);
    lv_obj_set_pos(body, 24, 94);

    lv_obj_t* dots = lv_obj_create(card);
    lv_obj_remove_style_all(dots);
    lv_obj_set_size(dots, 260, 24);
    lv_obj_set_pos(dots, 270, 124);
    lv_obj_set_style_pad_all(dots, 0, 0);
    lv_obj_set_style_pad_column(dots, 16, 0);
    lv_obj_set_flex_flow(dots, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(dots, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(dots, LV_OBJ_FLAG_SCROLLABLE);

    for (int i = 0; i < PIN_LEN; i++) {
        s_ctx.dots[i] = lv_obj_create(dots);
        lv_obj_set_size(s_ctx.dots[i], 14, 14);
        lv_obj_set_style_radius(s_ctx.dots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(s_ctx.dots[i], COLOR_SCREEN_BG, 0);
        lv_obj_set_style_bg_opa(s_ctx.dots[i], LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(s_ctx.dots[i], COLOR_CARD_BORDER, 0);
        lv_obj_set_style_border_width(s_ctx.dots[i], 2, 0);
        lv_obj_set_style_pad_all(s_ctx.dots[i], 0, 0);
        lv_obj_remove_flag(s_ctx.dots[i], LV_OBJ_FLAG_SCROLLABLE);
    }

    add_keypad(card);

    s_ctx.status = lv_label_create(card);
    lv_label_set_text(s_ctx.status, confirming ? "Confirm PIN." : "Enter 4 digits.");
    lv_obj_set_style_text_color(s_ctx.status, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(s_ctx.status, &lv_font_montserrat_16, 0);
    lv_obj_align(s_ctx.status, LV_ALIGN_BOTTOM_MID, 0, -18);

    lv_scr_load(scr);
}

void scr_onboarding_pin_start(void)
{
    memset(&s_ctx, 0, sizeof(s_ctx));
    show_pin_screen(false);
}
