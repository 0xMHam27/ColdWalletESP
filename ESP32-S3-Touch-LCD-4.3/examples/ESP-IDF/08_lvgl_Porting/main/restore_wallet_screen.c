/*
 * restore_wallet_screen.c - Restore wallet wizard for ESP32 hardware.
 */

#include "restore_wallet_screen.h"
#include "dashboard.h"
#include "onboarding_context.h"
#include "pin.h"
#include "wallet/address_context.h"
#include "wallet/security_utils.h"
#include "wallet/wallet_state.h"
#include "wallet/seed_storage.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int mnemonic_check(const char *mnemonic);

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_ERROR         lv_color_hex(0xFFB020)
#define COLOR_SUCCESS       lv_color_hex(0x22C55E)
#define COLOR_BUTTON_DARK   lv_color_hex(0x2A2A2A)

#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define CARD_RADIUS         12
#define WORD_COUNT          12
#define WORD_MAX_LEN        15
#define MNEMONIC_BUF_LEN    256

static char s_mnemonic[MNEMONIC_BUF_LEN];
static char s_reference_address[43];
static char s_recovered_address[43];
static int s_word_index = 0;
static bool s_has_reference = false;
static bool s_verification_pass = false;
static bool s_verification_no_reference = false;
static lv_obj_t *s_input = NULL;
static lv_obj_t *s_error = NULL;
static lv_obj_t *s_keyboard = NULL;
static lv_obj_t *s_word_label = NULL;
static lv_obj_t *s_next_label = NULL;

static void show_word_screen(void);
static void show_recovery_verification_screen(void);

static void make_screen_base(lv_obj_t *scr)
{
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
}

static void add_header(lv_obj_t *scr)
{
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "RESTORE WALLET");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t *battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);
}

static lv_obj_t *create_card(lv_obj_t *parent)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_remove_style_all(card);
    lv_obj_set_size(card, SCREEN_W - 2 * MARGIN_X, 270);
    lv_obj_set_pos(card, MARGIN_X, TOP_BAR_H + 16);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, CARD_RADIUS, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    return card;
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

static void shorten_address(const char *address, char *short_address, size_t short_len)
{
    if (short_address == NULL || short_len == 0) {
        return;
    }

    if (address == NULL || strlen(address) < 42 || short_len < 14) {
        snprintf(short_address, short_len, "%s", "Unavailable");
        return;
    }

    snprintf(short_address, short_len, "%.6s...%.4s", address, address + 38);
}

static void normalize_word(char *dst, size_t dst_len, const char *src)
{
    size_t out = 0;

    if (dst_len == 0) {
        return;
    }

    while (*src != '\0' && isspace((unsigned char)*src)) {
        src++;
    }

    while (*src != '\0' && out + 1 < dst_len) {
        unsigned char ch = (unsigned char)*src++;
        if (isspace(ch)) {
            break;
        }
        dst[out++] = (char)tolower(ch);
    }

    dst[out] = '\0';
}

static void build_mnemonic(void)
{
    size_t used = 0;

    secure_memzero(s_mnemonic, sizeof(s_mnemonic));

    for (int i = 0; i < WORD_COUNT; i++) {
        int written = snprintf(s_mnemonic + used, sizeof(s_mnemonic) - used,
                               "%s%s", i == 0 ? "" : " ", g_onboarding.mnemonic[i]);
        if (written < 0 || (size_t)written >= sizeof(s_mnemonic) - used) {
            secure_memzero(s_mnemonic, sizeof(s_mnemonic));
            return;
        }
        used += (size_t)written;
    }
}

static bool current_word_valid(void)
{
    char word[WORD_MAX_LEN + 1];
    const char *text = lv_textarea_get_text(s_input);

    normalize_word(word, sizeof(word), text);
    if (word[0] == '\0') {
        return false;
    }

    strncpy(g_onboarding.mnemonic[s_word_index], word,
            sizeof(g_onboarding.mnemonic[s_word_index]) - 1);
    g_onboarding.mnemonic[s_word_index][sizeof(g_onboarding.mnemonic[s_word_index]) - 1] = '\0';
    secure_memzero(word, sizeof(word));
    return true;
}

static void save_current_word(void)
{
    char word[WORD_MAX_LEN + 1];
    const char *text = lv_textarea_get_text(s_input);

    normalize_word(word, sizeof(word), text);
    strncpy(g_onboarding.mnemonic[s_word_index], word,
            sizeof(g_onboarding.mnemonic[s_word_index]) - 1);
    g_onboarding.mnemonic[s_word_index][sizeof(g_onboarding.mnemonic[s_word_index]) - 1] = '\0';
    secure_memzero(word, sizeof(word));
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

static void focus_current_word_input(void)
{
    if (s_input == NULL) {
        return;
    }

    lv_event_send(s_input, LV_EVENT_FOCUSED, NULL);
}

static void restore_pin_success_cb(void)
{
    s_verification_pass = false;
    s_verification_no_reference = false;
    secure_memzero(s_recovered_address, sizeof(s_recovered_address));

    if (!wallet_address_prepare_from_mnemonic(g_onboarding.mnemonic) ||
        !wallet_address_get_eth(s_recovered_address)) {
        show_recovery_verification_screen();
        return;
    }

    if (s_has_reference) {
        s_verification_pass =
            (strncmp(s_reference_address, s_recovered_address, sizeof(s_reference_address)) == 0);
    } else {
        s_verification_no_reference = true;
    }

    if (!s_verification_pass && !s_verification_no_reference) {
        show_recovery_verification_screen();
        return;
    }

    if (!seed_store_encrypted_mnemonic(g_onboarding.mnemonic)) {
        return;
    }
    wallet_state_set(WALLET_STATE_READY);
    wallet_state_save();
    g_onboarding.mnemonic_confirmed = true;
    show_recovery_verification_screen();
}

static void next_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);

    if (!current_word_valid()) {
        lv_label_set_text(s_error, "Enter a recovery word");
        return;
    }

    lv_label_set_text(s_error, "");

    if (s_word_index < WORD_COUNT - 1) {
        s_word_index++;
        show_word_screen();
        return;
    }

    build_mnemonic();
    if (!mnemonic_check(s_mnemonic)) {
        lv_label_set_text(s_error, "Recovery Phrase Invalid\nPlease check your words");
        secure_memzero(s_mnemonic, sizeof(s_mnemonic));
        return;
    }
    secure_memzero(s_mnemonic, sizeof(s_mnemonic));

    pin_set_confirm_success_cb(restore_pin_success_cb);
    pin_create_mode(PIN_MODE_CREATE);
}

static void back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);

    if (s_word_index == 0) {
        return;
    }

    save_current_word();
    s_word_index--;
    show_word_screen();
}

static void continue_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    secure_memzero(g_onboarding.mnemonic, sizeof(g_onboarding.mnemonic));
    dashboard_create();
}

static void verification_continue_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);

    if (s_verification_pass || s_verification_no_reference) {
        continue_click_cb(e);
        return;
    }

    secure_memzero(g_onboarding.mnemonic, sizeof(g_onboarding.mnemonic));
    restore_wallet_screen_create();
}

static void show_word_screen(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    make_screen_base(scr);
    add_header(scr);

    lv_obj_t *card = create_card(scr);

    lv_obj_t *subtitle = lv_label_create(card);
    lv_label_set_text(subtitle, "Recover an existing wallet\nEnter your 12 recovery words");
    lv_obj_set_style_text_color(subtitle, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(subtitle, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_align(subtitle, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(subtitle, LV_ALIGN_TOP_MID, 0, 22);

    s_word_label = lv_label_create(card);
    lv_label_set_text_fmt(s_word_label, "Word %d of 12", s_word_index + 1);
    lv_obj_set_style_text_color(s_word_label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(s_word_label, &lv_font_montserrat_20, 0);
    lv_obj_align(s_word_label, LV_ALIGN_TOP_MID, 0, 84);

    s_input = lv_textarea_create(card);
    lv_obj_set_size(s_input, 420, 50);
    lv_obj_align(s_input, LV_ALIGN_TOP_MID, 0, 124);
    lv_textarea_set_one_line(s_input, true);
    lv_textarea_set_max_length(s_input, WORD_MAX_LEN);
    lv_textarea_set_accepted_chars(s_input, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ");
    lv_textarea_set_text(s_input, g_onboarding.mnemonic[s_word_index]);
    lv_obj_set_style_bg_color(s_input, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(s_input, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_input, COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(s_input, 1, 0);
    lv_obj_set_style_radius(s_input, 8, 0);
    lv_obj_set_style_text_color(s_input, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(s_input, &lv_font_montserrat_20, 0);
    lv_obj_add_event_cb(s_input, input_event_cb, LV_EVENT_ALL, NULL);

    s_error = lv_label_create(card);
    lv_label_set_text(s_error, "");
    lv_obj_set_style_text_color(s_error, COLOR_ERROR, 0);
    lv_obj_set_style_text_font(s_error, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_align(s_error, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_error, LV_ALIGN_TOP_MID, 0, 184);

    lv_obj_t *back = create_button(card, 24, 210, 180, 44, "BACK",
                                   s_word_index == 0 ? COLOR_BUTTON_DARK : COLOR_CARD_BORDER);
    lv_obj_set_style_text_opa(lv_obj_get_child(back, 0),
                              s_word_index == 0 ? LV_OPA_50 : LV_OPA_COVER, 0);
    if (s_word_index > 0) {
        lv_obj_set_style_bg_color(back, COLOR_BUTTON_DARK, 0);
        lv_obj_set_style_border_color(back, COLOR_BITCOIN, 0);
        lv_obj_set_style_border_width(back, 1, 0);
        lv_obj_add_event_cb(back, back_click_cb, LV_EVENT_CLICKED, NULL);
    }

    const char *btn_label = (s_word_index == WORD_COUNT - 1) ? "VERIFY PHRASE" : "NEXT";
    lv_obj_t *next = create_button(card, 220, 210, 524, 44, btn_label, COLOR_BITCOIN);
    lv_obj_add_event_cb(next, next_click_cb, LV_EVENT_CLICKED, NULL);
    s_next_label = lv_obj_get_child(next, 0);

    s_keyboard = NULL;
    lv_scr_load(scr);
    focus_current_word_input();
}

static void show_recovery_verification_screen(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    char original_short[16];
    char recovered_short[16];
    const char *status_text;
    lv_color_t status_color;

    make_screen_base(scr);
    add_header(scr);

    lv_obj_t *card = create_card(scr);

    lv_obj_t *title = lv_label_create(card);
    lv_label_set_text(title, "Recovery Verification");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 18);

    shorten_address(s_reference_address, original_short, sizeof(original_short));
    shorten_address(s_recovered_address, recovered_short, sizeof(recovered_short));

    if (s_verification_pass) {
        status_text = "PASS " LV_SYMBOL_OK;
        status_color = COLOR_SUCCESS;
    } else if (s_verification_no_reference) {
        status_text = "No reference address";
        status_color = COLOR_BITCOIN;
    } else {
        status_text = "FAIL " LV_SYMBOL_CLOSE;
        status_color = COLOR_ERROR;
    }

    if (s_has_reference) {
        lv_obj_t *original_label = lv_label_create(card);
        lv_label_set_text(original_label, "Original");
        lv_obj_set_style_text_color(original_label, COLOR_TEXT_DIM, 0);
        lv_obj_set_style_text_font(original_label, &lv_font_montserrat_14, 0);
        lv_obj_set_pos(original_label, 80, 70);

        lv_obj_t *original_value = lv_label_create(card);
        lv_label_set_text(original_value, original_short);
        lv_obj_set_style_text_color(original_value, COLOR_TEXT, 0);
        lv_obj_set_style_text_font(original_value, &lv_font_montserrat_20, 0);
        lv_obj_set_pos(original_value, 80, 94);

        lv_obj_t *recovered_label = lv_label_create(card);
        lv_label_set_text(recovered_label, "Recovered");
        lv_obj_set_style_text_color(recovered_label, COLOR_TEXT_DIM, 0);
        lv_obj_set_style_text_font(recovered_label, &lv_font_montserrat_14, 0);
        lv_obj_set_pos(recovered_label, 360, 70);

        lv_obj_t *recovered_value = lv_label_create(card);
        lv_label_set_text(recovered_value, recovered_short);
        lv_obj_set_style_text_color(recovered_value, COLOR_TEXT, 0);
        lv_obj_set_style_text_font(recovered_value, &lv_font_montserrat_20, 0);
        lv_obj_set_pos(recovered_value, 360, 94);
    } else {
        lv_obj_t *recovered_label = lv_label_create(card);
        lv_label_set_text(recovered_label, "Recovered Address");
        lv_obj_set_style_text_color(recovered_label, COLOR_TEXT_DIM, 0);
        lv_obj_set_style_text_font(recovered_label, &lv_font_montserrat_14, 0);
        lv_obj_align(recovered_label, LV_ALIGN_TOP_MID, 0, 76);

        lv_obj_t *recovered_value = lv_label_create(card);
        lv_label_set_text(recovered_value, recovered_short);
        lv_obj_set_style_text_color(recovered_value, COLOR_TEXT, 0);
        lv_obj_set_style_text_font(recovered_value, &lv_font_montserrat_20, 0);
        lv_obj_align(recovered_value, LV_ALIGN_TOP_MID, 0, 100);
    }

    lv_obj_t *status_label = lv_label_create(card);
    lv_label_set_text(status_label, "Status");
    lv_obj_set_style_text_color(status_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(status_label, &lv_font_montserrat_14, 0);
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 144);

    lv_obj_t *status_value = lv_label_create(card);
    lv_label_set_text(status_value, status_text);
    lv_obj_set_style_text_color(status_value, status_color, 0);
    lv_obj_set_style_text_font(status_value, &lv_font_montserrat_20, 0);
    lv_obj_align(status_value, LV_ALIGN_TOP_MID, 0, 168);

    lv_obj_t *continue_btn = create_button(card, 24, 210, 720, 44, "CONTINUE", COLOR_BITCOIN);
    lv_obj_add_event_cb(continue_btn, verification_continue_click_cb, LV_EVENT_CLICKED, NULL);

    lv_scr_load(scr);
}

void restore_wallet_screen_create(void)
{
    char current_address[43];

    secure_memzero(current_address, sizeof(current_address));
    if (!s_has_reference) {
        s_has_reference = wallet_address_get_eth(current_address);
        if (s_has_reference) {
            memcpy(s_reference_address, current_address, sizeof(s_reference_address));
        } else {
            secure_memzero(s_reference_address, sizeof(s_reference_address));
        }
    }

    onboarding_context_reset();
    g_onboarding.restore_mode = true;
    s_word_index = 0;
    s_verification_pass = false;
    s_verification_no_reference = false;
    secure_memzero(s_recovered_address, sizeof(s_recovered_address));
    s_input = NULL;
    s_error = NULL;
    s_keyboard = NULL;
    s_word_label = NULL;
    s_next_label = NULL;
    show_word_screen();
}
