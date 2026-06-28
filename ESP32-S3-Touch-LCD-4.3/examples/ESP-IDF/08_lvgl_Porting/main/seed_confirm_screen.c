/*
 * seed_confirm_screen.c - Runtime-only seed confirmation for ESP32 hardware.
 */

#include "seed_confirm_screen.h"
#include "dashboard.h"
#include "onboarding_context.h"
#include "wallet/address_context.h"
#include "wallet/security_utils.h"
#include "wallet/seed_storage.h"
#include "wallet/wallet_state.h"

#include "esp_random.h"

#include <stdint.h>
#include <string.h>

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_BUTTON_BG     lv_color_hex(0x2A2A2A)
#define COLOR_ERROR         lv_color_hex(0xFFB020)
#define COLOR_SUCCESS       lv_color_hex(0x22C55E)

#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define CARD_RADIUS         12

static const int CONFIRM_WORD_INDICES[3] = { 2, 6, 10 };

static const char *DISTRACTOR_POOL[] = {
    "adapt", "badge", "canyon", "deposit", "eagle", "fabric",
    "galaxy", "harbor", "island", "jacket", "kernel", "ladder",
    "machine", "napkin", "object", "paddle", "quality", "raven",
    "saddle", "talent", "umbrella", "vacuum", "walnut", "yellow"
};

static int s_question_index = 0;
static const char *s_options[4];
static lv_obj_t *s_error_label = NULL;

static void show_question_screen(void);
static void show_success_screen(void);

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
    lv_label_set_text(title, "CONFIRM SEED");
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
    lv_obj_set_size(card, SCREEN_W - 2 * MARGIN_X, 340);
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

static bool option_already_used(const char *candidate, int count)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(candidate, s_options[i]) == 0) {
            return true;
        }
    }
    return false;
}

static void build_options(int word_index)
{
    const char *correct = g_onboarding.mnemonic[word_index];
    int pool_count = (int)(sizeof(DISTRACTOR_POOL) / sizeof(DISTRACTOR_POOL[0]));
    uint32_t random_value = esp_random();
    int correct_slot = (int)(random_value % 4);
    int pool_cursor = (int)((random_value >> 2) % (uint32_t)pool_count);

    for (int i = 0; i < 4; i++) {
        s_options[i] = NULL;
    }

    for (int slot = 0; slot < 4; slot++) {
        if (slot == correct_slot) {
            s_options[slot] = correct;
            continue;
        }

        while (true) {
            const char *candidate = DISTRACTOR_POOL[pool_cursor % pool_count];
            pool_cursor++;

            if (strcmp(candidate, correct) == 0) {
                continue;
            }
            if (option_already_used(candidate, slot)) {
                continue;
            }

            s_options[slot] = candidate;
            break;
        }
    }
}

static void option_click_cb(lv_event_t *e)
{
    int selected_index = (int)(intptr_t)lv_event_get_user_data(e);
    int expected_index = CONFIRM_WORD_INDICES[s_question_index];

    if (strcmp(s_options[selected_index], g_onboarding.mnemonic[expected_index]) != 0) {
        lv_label_set_text(s_error_label, "Incorrect word. Try again.");
        return;
    }

    s_question_index++;

    if (s_question_index >= 3) {
        if (!seed_store_encrypted_mnemonic(g_onboarding.mnemonic)) {
            lv_label_set_text(s_error_label, "Unable to save wallet. Try again.");
            s_question_index--;
            return;
        }
        g_onboarding.mnemonic_confirmed = true;
        wallet_state_set(WALLET_STATE_READY);
        wallet_state_save();
        show_success_screen();
        return;
    }

    show_question_screen();
}

static void continue_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    wallet_address_prepare_from_mnemonic(g_onboarding.mnemonic);
    secure_memzero(g_onboarding.mnemonic, sizeof(g_onboarding.mnemonic));
    dashboard_create();
}

static void show_question_screen(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    make_screen_base(scr);
    add_header(scr);

    lv_obj_t *card = create_card(scr);
    int word_index = CONFIRM_WORD_INDICES[s_question_index];
    build_options(word_index);

    lv_obj_t *title = lv_label_create(card);
    lv_label_set_text_fmt(title, "Select Word #%d", word_index + 1);
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 28);

    lv_obj_t *subtitle = lv_label_create(card);
    lv_label_set_text(subtitle, "Choose the matching recovery word.");
    lv_obj_set_style_text_color(subtitle, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(subtitle, &lv_font_montserrat_16, 0);
    lv_obj_align(subtitle, LV_ALIGN_TOP_MID, 0, 62);

    s_error_label = lv_label_create(card);
    lv_label_set_text(s_error_label, "");
    lv_obj_set_style_text_color(s_error_label, COLOR_ERROR, 0);
    lv_obj_set_style_text_font(s_error_label, &lv_font_montserrat_16, 0);
    lv_obj_align(s_error_label, LV_ALIGN_BOTTOM_MID, 0, -18);

    for (int i = 0; i < 4; i++) {
        int x = 34 + (i % 2) * 370;
        int y = 112 + (i / 2) * 76;
        lv_obj_t *option = create_button(card, x, y, 330, 56, s_options[i], COLOR_BUTTON_BG);
        lv_obj_add_event_cb(option, option_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    }

    lv_scr_load(scr);
}

static void show_success_screen(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    make_screen_base(scr);
    add_header(scr);

    lv_obj_t *card = create_card(scr);

    lv_obj_t *title = lv_label_create(card);
    lv_label_set_text(title, "Wallet Created");
    lv_obj_set_style_text_color(title, COLOR_SUCCESS, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 42);

    lv_obj_t *message = lv_label_create(card);
    lv_label_set_text(message, "Wallet Created Successfully");
    lv_obj_set_style_text_color(message, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(message, &lv_font_montserrat_20, 0);
    lv_obj_align(message, LV_ALIGN_TOP_MID, 0, 90);

    lv_obj_t *check_seed = lv_label_create(card);
    lv_label_set_text(check_seed, LV_SYMBOL_OK " Seed Verified");
    lv_obj_set_style_text_color(check_seed, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(check_seed, &lv_font_montserrat_18, 0);
    lv_obj_align(check_seed, LV_ALIGN_TOP_MID, 0, 138);

    lv_obj_t *check_pin = lv_label_create(card);
    lv_label_set_text(check_pin, LV_SYMBOL_OK " PIN Configured");
    lv_obj_set_style_text_color(check_pin, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(check_pin, &lv_font_montserrat_18, 0);
    lv_obj_align(check_pin, LV_ALIGN_TOP_MID, 0, 174);

    lv_obj_t *continue_btn = create_button(card, 24, 262, 720, 50, "CONTINUE", COLOR_BITCOIN);
    lv_obj_add_event_cb(continue_btn, continue_click_cb, LV_EVENT_CLICKED, NULL);

    lv_scr_load(scr);
}

void seed_confirm_screen_create(void)
{
    s_question_index = 0;
    s_error_label = NULL;
    show_question_screen();
}
