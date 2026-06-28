/*
 * passphrase_screen.c - RAM-only BIP39 passphrase settings screen.
 */

#include "passphrase_screen.h"

#include "dashboard.h"
#include "receive_screen.h"
#include "security_screen.h"
#include "auto_lock.h"
#include "session_wipe.h"
#include "wallet/passphrase.h"
#include "wallet/account_manager.h"
#include "wallet/seed_storage.h"

#include "esp_log.h"

#include <stdbool.h>

static const char *TAG = "passphrase";

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_BUTTON_DARK   lv_color_hex(0x2A2A2A)
#define COLOR_SUCCESS       lv_color_hex(0x22C55E)
#define COLOR_ERROR         lv_color_hex(0xFFB020)
#define COLOR_BACK_BTN      lv_color_hex(0xB0B0B0)

#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define CARD_RADIUS         12

static lv_obj_t *s_status = NULL;
static lv_obj_t *s_input = NULL;
static lv_obj_t *s_message = NULL;
static lv_obj_t *s_keyboard = NULL;
static bool s_entry_enabled = false;

static void render_passphrase_screen(void);

static void make_screen_base(lv_obj_t *scr)
{
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
}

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

static void update_status(void)
{
    if (s_status == NULL) {
        return;
    }

    lv_label_set_text(s_status,
        wallet_passphrase_is_enabled() ? "Enabled" : "Disabled");
    lv_obj_set_style_text_color(s_status,
        wallet_passphrase_is_enabled() ? COLOR_SUCCESS : COLOR_BITCOIN, 0);
}

static void keyboard_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        lv_obj_add_flag((lv_obj_t *)lv_event_get_target(e), LV_OBJ_FLAG_HIDDEN);
    }
}

static void input_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *ta = (lv_obj_t *)lv_event_get_target(e);

    if (code == LV_EVENT_FOCUSED) {
        if (s_keyboard == NULL) {
            s_keyboard = lv_keyboard_create(lv_scr_act());
            lv_obj_set_size(s_keyboard, SCREEN_W, 150);
            lv_obj_align(s_keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
            lv_obj_set_style_bg_color(s_keyboard, COLOR_BUTTON_DARK, 0);
            lv_obj_set_style_bg_opa(s_keyboard, LV_OPA_COVER, 0);
            lv_obj_add_event_cb(s_keyboard, keyboard_event_cb, LV_EVENT_ALL, NULL);
        }
        lv_keyboard_set_textarea(s_keyboard, ta);
        lv_obj_clear_flag(s_keyboard, LV_OBJ_FLAG_HIDDEN);
    }
}

static bool rederive_wallet_address(void)
{
    bool ok = seed_load_encrypted_mnemonic();

    if (ok) {
        account_manager_load();
        dashboard_refresh_address();
        receive_screen_refresh_address();
    }

    return ok;
}

static void enable_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    s_entry_enabled = true;
    render_passphrase_screen();
}

static void disable_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);

    wallet_passphrase_session_wipe();
    s_entry_enabled = false;
    if (s_message) {
        lv_label_set_text(s_message, "Session wiped");
        lv_obj_set_style_text_color(s_message, COLOR_SUCCESS, 0);
    }
    update_status();
    auto_lock_request_lock();
}

static void apply_click_cb(lv_event_t *e)
{
    const char *text;

    LV_UNUSED(e);

    if (s_input == NULL) {
        return;
    }

    text = lv_textarea_get_text(s_input);
    if (!wallet_passphrase_set(text)) {
        lv_label_set_text(s_message, "Apply failed");
        lv_obj_set_style_text_color(s_message, COLOR_ERROR, 0);
        return;
    }

    if (rederive_wallet_address()) {
        lv_label_set_text(s_message, "Passphrase applied");
        lv_obj_set_style_text_color(s_message, COLOR_SUCCESS, 0);
    } else {
        lv_label_set_text(s_message, "Wallet reload failed");
        lv_obj_set_style_text_color(s_message, COLOR_ERROR, 0);
    }
    update_status();
}

static void cancel_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    security_screen_create();
}

static void render_passphrase_screen(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    make_screen_base(scr);

    lv_obj_t *back = lv_label_create(scr);
    lv_label_set_text(back, LV_SYMBOL_LEFT " BACK");
    lv_obj_set_style_text_color(back, COLOR_BACK_BTN, 0);
    lv_obj_set_style_text_font(back, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(back, MARGIN_X, 18);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, cancel_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "Passphrase");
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

    lv_obj_t *status_label = lv_label_create(card);
    lv_label_set_text(status_label, "Status");
    lv_obj_set_style_text_color(status_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(status_label, &lv_font_montserrat_16, 0);
    lv_obj_set_pos(status_label, 36, 30);

    s_status = lv_label_create(card);
    lv_obj_set_style_text_font(s_status, &lv_font_montserrat_20, 0);
    lv_obj_align(s_status, LV_ALIGN_TOP_RIGHT, -36, 26);
    update_status();

    lv_obj_t *enable = create_button(card, 36, 78, 336, 44, "Enable", COLOR_BITCOIN);
    lv_obj_add_event_cb(enable, enable_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *disable = create_button(card, 396, 78, 336, 44, "Disable", COLOR_BUTTON_DARK);
    lv_obj_set_style_border_color(disable, COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(disable, 1, 0);
    lv_obj_add_event_cb(disable, disable_click_cb, LV_EVENT_CLICKED, NULL);

    if (s_entry_enabled || wallet_passphrase_is_enabled()) {
        s_input = lv_textarea_create(card);
        lv_obj_set_size(s_input, 696, 48);
        lv_obj_set_pos(s_input, 36, 148);
        lv_textarea_set_one_line(s_input, true);
        lv_textarea_set_password_mode(s_input, true);
        lv_textarea_set_max_length(s_input, WALLET_PASSPHRASE_MAX_LEN);
        lv_textarea_set_placeholder_text(s_input, "************");
        lv_obj_set_style_bg_color(s_input, COLOR_SCREEN_BG, 0);
        lv_obj_set_style_bg_opa(s_input, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(s_input, COLOR_BITCOIN, 0);
        lv_obj_set_style_border_width(s_input, 1, 0);
        lv_obj_set_style_radius(s_input, 8, 0);
        lv_obj_set_style_text_color(s_input, COLOR_TEXT, 0);
        lv_obj_set_style_text_font(s_input, &lv_font_montserrat_18, 0);
        lv_obj_add_event_cb(s_input, input_event_cb, LV_EVENT_ALL, NULL);
    } else {
        s_input = NULL;
    }

    s_message = lv_label_create(card);
    lv_label_set_text(s_message, "");
    lv_obj_set_style_text_color(s_message, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(s_message, &lv_font_montserrat_14, 0);
    lv_obj_align(s_message, LV_ALIGN_TOP_MID, 0, 214);

    lv_obj_t *apply = create_button(card, 36, 258, 336, 44, "Apply", COLOR_BITCOIN);
    lv_obj_add_event_cb(apply, apply_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *cancel = create_button(card, 396, 258, 336, 44, "Cancel", COLOR_BUTTON_DARK);
    lv_obj_set_style_border_color(cancel, COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(cancel, 1, 0);
    lv_obj_add_event_cb(cancel, cancel_click_cb, LV_EVENT_CLICKED, NULL);

    s_keyboard = NULL;
    lv_scr_load(scr);
}

void passphrase_screen_create(void)
{
    ESP_LOGI(TAG, "[PASSPHRASE] Creating passphrase screen");
    s_entry_enabled = wallet_passphrase_is_enabled();
    render_passphrase_screen();
}
