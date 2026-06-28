/**
 * @file scr_seed_confirm.cpp
 * Runtime-only seed mnemonic display and confirmation flow.
 */

#include "scr_seed_confirm.h"
#include "scr_onboarding_pin.h"
#include "scr_security.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <random>

extern "C" {
#include "bip39.h"
#include "memzero.h"
}

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_BACK_BTN      lv_color_hex(0xB0B0B0)
#define COLOR_RED           lv_color_hex(0xFF1744)
#define COLOR_BUTTON_BG     lv_color_hex(0x2A2A2A)
#define COLOR_SUCCESS       lv_color_hex(0x22C55E)

#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define CARD_RADIUS         12

static char g_words[12][16];
static bool g_has_mnemonic = false;
static bool g_mnemonic_confirmed = false;
static int g_question_index = 0;

static constexpr int kConfirmWordIndices[] = { 2, 6, 10 };

static void clear_runtime_mnemonic()
{
    memzero(g_words, sizeof(g_words));
    g_has_mnemonic = false;
    g_mnemonic_confirmed = false;
    g_question_index = 0;
}

static void make_screen_base(lv_obj_t* scr)
{
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
}

static void add_header(lv_obj_t* scr)
{
    lv_obj_t* back = lv_label_create(scr);
    lv_label_set_text(back, LV_SYMBOL_LEFT " BACK");
    lv_obj_set_style_text_color(back, COLOR_BACK_BTN, 0);
    lv_obj_set_style_text_font(back, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(back, MARGIN_X, 18);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, [](lv_event_t*) {
        clear_runtime_mnemonic();
        lv_obj_t* scr = scr_security_create();
        lv_scr_load(scr);
    }, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* title = lv_label_create(scr);
    lv_label_set_text(title, "CONFIRM SEED");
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
    lv_obj_set_size(card, SCREEN_W - 2 * MARGIN_X, 340);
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

static void generate_runtime_mnemonic()
{
    uint8_t entropy[16];
    std::random_device rd;
    for (uint8_t& byte : entropy) {
        byte = static_cast<uint8_t>(rd());
    }

    const char* mnemonic = mnemonic_from_data(entropy, sizeof(entropy));
    memzero(entropy, sizeof(entropy));

    if (!mnemonic) {
        clear_runtime_mnemonic();
        return;
    }

    memset(g_words, 0, sizeof(g_words));
    for (int word_index = 0; word_index < 12; word_index++) {
        int char_index = 0;
        while (*mnemonic != '\0' && *mnemonic != ' ' && char_index < 15) {
            g_words[word_index][char_index++] = *mnemonic++;
        }
        g_words[word_index][char_index] = '\0';
        if (*mnemonic == ' ') {
            mnemonic++;
        }
    }

    mnemonic_clear();
    g_has_mnemonic = true;
    g_mnemonic_confirmed = false;
    g_question_index = 0;
}

static bool word_is_selected(const char* candidate, const std::array<const char*, 4>& options, int count)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(candidate, options[i]) == 0) {
            return true;
        }
    }
    return false;
}

static std::array<const char*, 4> build_options(int word_index)
{
    std::array<const char*, 4> options {};
    std::random_device rd;
    std::mt19937 rng(rd());
    std::uniform_int_distribution<int> word_dist(0, BIP39_WORD_COUNT - 1);
    std::uniform_int_distribution<int> slot_dist(0, 3);

    int correct_slot = slot_dist(rng);
    int filled = 0;
    while (filled < 4) {
        if (filled == correct_slot) {
            options[filled++] = g_words[word_index];
            continue;
        }

        const char* candidate = BIP39_WORDLIST_ENGLISH[word_dist(rng)];
        if (strcmp(candidate, g_words[word_index]) == 0) {
            continue;
        }
        if (word_is_selected(candidate, options, filled)) {
            continue;
        }
        options[filled++] = candidate;
    }

    return options;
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
    lv_obj_set_style_border_width(btn, 0, 0);

    lv_obj_t* lbl = lv_label_create(btn);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_color(lbl, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl);
    lv_obj_add_flag(lbl, LV_OBJ_FLAG_EVENT_BUBBLE);

    return btn;
}

static void show_question_screen();
static void show_success_screen();

static void show_mnemonic_screen()
{
    lv_obj_t* scr = lv_obj_create(nullptr);
    make_screen_base(scr);
    add_header(scr);

    lv_obj_t* card = create_card(scr);

    lv_obj_t* heading = lv_label_create(card);
    lv_label_set_text(heading, "Write down these 12 words");
    lv_obj_set_style_text_color(heading, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(heading, &lv_font_montserrat_20, 0);
    lv_obj_set_pos(heading, 24, 18);

    for (int i = 0; i < 12; i++) {
        int col = i / 6;
        int row = i % 6;
        int x = 28 + col * 360;
        int y = 62 + row * 34;

        lv_obj_t* word = lv_label_create(card);
        lv_label_set_text_fmt(word, "%2d. %s", i + 1, g_words[i]);
        lv_obj_set_style_text_color(word, COLOR_TEXT, 0);
        lv_obj_set_style_text_font(word, &lv_font_montserrat_18, 0);
        lv_obj_set_pos(word, x, y);
    }

    lv_obj_t* continue_btn = create_button(card, 24, 276, 720, 46, "CONTINUE", COLOR_BITCOIN);
    lv_obj_add_event_cb(continue_btn, [](lv_event_t*) {
        scr_onboarding_pin_start();
    }, LV_EVENT_CLICKED, nullptr);

    lv_scr_load(scr);
}

static void show_question_screen()
{
    lv_obj_t* scr = lv_obj_create(nullptr);
    make_screen_base(scr);
    add_header(scr);

    lv_obj_t* card = create_card(scr);
    int word_index = kConfirmWordIndices[g_question_index];
    auto options = build_options(word_index);

    lv_obj_t* title = lv_label_create(card);
    lv_label_set_text_fmt(title, "Confirm Word #%d", word_index + 1);
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 28);

    lv_obj_t* error = lv_label_create(card);
    lv_label_set_text(error, "");
    lv_obj_set_style_text_color(error, COLOR_RED, 0);
    lv_obj_set_style_text_font(error, &lv_font_montserrat_16, 0);
    lv_obj_align(error, LV_ALIGN_BOTTOM_MID, 0, -18);

    for (int i = 0; i < 4; i++) {
        int x = 34 + (i % 2) * 370;
        int y = 96 + (i / 2) * 82;
        lv_obj_t* option = create_button(card, x, y, 330, 58, options[i], COLOR_BUTTON_BG);
        lv_obj_add_event_cb(option, [](lv_event_t* e) {
            const char* choice = (const char*)lv_event_get_user_data(e);
            int expected = kConfirmWordIndices[g_question_index];
            lv_obj_t* error_label = (lv_obj_t*)lv_obj_get_user_data((lv_obj_t*)lv_event_get_target(e));

            if (strcmp(choice, g_words[expected]) != 0) {
                lv_label_set_text(error_label, "Incorrect word. Try again.");
                return;
            }

            g_question_index++;
            if (g_question_index >= 3) {
                g_mnemonic_confirmed = true;
                show_success_screen();
                return;
            }
            show_question_screen();
        }, LV_EVENT_CLICKED, (void*)options[i]);
        lv_obj_set_user_data(option, error);
    }

    lv_scr_load(scr);
}

static void show_success_screen()
{
    lv_obj_t* scr = lv_obj_create(nullptr);
    make_screen_base(scr);
    add_header(scr);

    lv_obj_t* card = create_card(scr);

    lv_obj_t* title = lv_label_create(card);
    lv_label_set_text(title, "Recovery Verified");
    lv_obj_set_style_text_color(title, COLOR_SUCCESS, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);

    lv_obj_t* body = lv_label_create(card);
    lv_label_set_text(body, "Ready For Secure Storage Review");
    lv_obj_set_style_text_color(body, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(body, &lv_font_montserrat_20, 0);
    lv_obj_align(body, LV_ALIGN_CENTER, 0, 12);

    lv_scr_load(scr);
}

lv_obj_t* scr_seed_confirm_create(void)
{
    clear_runtime_mnemonic();
    generate_runtime_mnemonic();

    if (!g_has_mnemonic) {
        lv_obj_t* scr = lv_obj_create(nullptr);
        make_screen_base(scr);
        add_header(scr);
        lv_obj_t* card = create_card(scr);
        lv_obj_t* error = lv_label_create(card);
        lv_label_set_text(error, "Unable to generate mnemonic.");
        lv_obj_set_style_text_color(error, COLOR_RED, 0);
        lv_obj_set_style_text_font(error, &lv_font_montserrat_20, 0);
        lv_obj_center(error);
        return scr;
    }

    show_mnemonic_screen();
    return lv_scr_act();
}

bool scr_seed_confirm_is_confirmed(void)
{
    return g_mnemonic_confirmed;
}

void scr_seed_confirm_start_confirmation(void)
{
    if (!g_has_mnemonic) {
        return;
    }

    g_question_index = 0;
    show_question_screen();
}
