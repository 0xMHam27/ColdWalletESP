/*
 * recovery_phrase_screen.c - Recovery phrase display for ESP32 hardware.
 */

#include "recovery_phrase_screen.h"
#include "onboarding_context.h"
#include "pin.h"
#include "security_screen.h"
#include "wallet/seed_storage.h"
#include <stdlib.h>
#include <string.h>

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)

#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define CARD_RADIUS         12

static void add_header(lv_obj_t *scr)
{
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "RECOVERY PHRASE");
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

static lv_obj_t *s_viewer_words[12];
typedef struct {
    char mnemonic[12][16];
} recovery_phrase_session_t;

static recovery_phrase_session_t *s_viewer_session = NULL;

static void recovery_phrase_viewer_create(void);

static void clear_viewer_labels(void)
{
    for (int i = 0; i < 12; i++) {
        if (s_viewer_words[i]) {
            lv_label_set_text(s_viewer_words[i], "");
            s_viewer_words[i] = NULL;
        }
    }
}

static void wipe_viewer_session(void)
{
    if (s_viewer_session) {
        memset(s_viewer_session, 0, sizeof(*s_viewer_session));
        free(s_viewer_session);
        s_viewer_session = NULL;
    }
}

static void security_return_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    clear_viewer_labels();
    wipe_viewer_session();
    security_screen_create();
}

static void recovery_phrase_pin_success_cb(void)
{
    recovery_phrase_viewer_create();
}

static void recovery_phrase_pin_failure_cb(void)
{
    security_screen_create();
}

static void recovery_phrase_continue_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    pin_set_unlock_success_cb(recovery_phrase_pin_success_cb);
    pin_set_unlock_failure_cb(recovery_phrase_pin_failure_cb);
    pin_create_mode(PIN_MODE_UNLOCK);
}

static void hide_phrase_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    clear_viewer_labels();
    wipe_viewer_session();
    security_screen_create();
}

void recovery_phrase_warning_screen_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    add_header(scr);

    lv_obj_t *card = create_card(scr);

    lv_obj_t *title = lv_label_create(card);
    lv_label_set_text(title, "Recovery Phrase");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 54);

    lv_obj_t *message = lv_label_create(card);
    lv_label_set_text(message, "Anyone with these words\ncan access your funds.");
    lv_obj_set_style_text_color(message, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(message, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(message, LV_ALIGN_TOP_MID, 0, 112);

    lv_obj_t *cancel = create_button(card, 24, 252, 340, 52, "Cancel", COLOR_CARD_BORDER);
    lv_obj_add_event_cb(cancel, security_return_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *cont = create_button(card, 404, 252, 340, 52, "Continue", COLOR_BITCOIN);
    lv_obj_add_event_cb(cont, recovery_phrase_continue_cb, LV_EVENT_CLICKED, NULL);

    lv_scr_load(scr);
}

static void recovery_phrase_viewer_create(void)
{
    wipe_viewer_session();
    s_viewer_session = calloc(1, sizeof(*s_viewer_session));

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    add_header(scr);

    lv_obj_t *card = create_card(scr);

    lv_obj_t *heading = lv_label_create(card);
    lv_label_set_text(heading, "Recovery Phrase");
    lv_obj_set_style_text_color(heading, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(heading, &lv_font_montserrat_20, 0);
    lv_obj_set_pos(heading, 24, 18);

    if (!s_viewer_session ||
        !seed_load_encrypted_mnemonic_words(s_viewer_session->mnemonic)) {
        lv_obj_t *error = lv_label_create(card);
        lv_label_set_text(error, "Recovery phrase not available");
        lv_obj_set_style_text_color(error, COLOR_TEXT_DIM, 0);
        lv_obj_set_style_text_font(error, &lv_font_montserrat_18, 0);
        lv_obj_align(error, LV_ALIGN_CENTER, 0, -8);
    } else {
        for (int i = 0; i < 12; i++) {
            int col = i / 6;
            int row = i % 6;
            int x = 48 + col * 360;
            int y = 70 + row * 32;

            s_viewer_words[i] = lv_label_create(card);
            lv_label_set_text_fmt(s_viewer_words[i], "%d %s",
                                  i + 1, s_viewer_session->mnemonic[i]);
            lv_obj_set_style_text_color(s_viewer_words[i], COLOR_TEXT, 0);
            lv_obj_set_style_text_font(s_viewer_words[i], &lv_font_montserrat_18, 0);
            lv_obj_set_pos(s_viewer_words[i], x, y);
        }
    }

    lv_obj_t *back = create_button(card, 24, 276, 340, 46, "Back", COLOR_CARD_BORDER);
    lv_obj_add_event_cb(back, security_return_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *hide = create_button(card, 404, 276, 340, 46, "Hide", COLOR_BITCOIN);
    lv_obj_add_event_cb(hide, hide_phrase_cb, LV_EVENT_CLICKED, NULL);

    lv_scr_load(scr);
}

static void continue_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    pin_create_mode(PIN_MODE_CREATE);
}

void recovery_phrase_screen_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    add_header(scr);

    lv_obj_t *card = create_card(scr);

    lv_obj_t *heading = lv_label_create(card);
    lv_label_set_text(heading, "Write down these 12 words.");
    lv_obj_set_style_text_color(heading, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(heading, &lv_font_montserrat_20, 0);
    lv_obj_set_pos(heading, 24, 18);

    lv_obj_t *body = lv_label_create(card);
    lv_label_set_text(body, "Keep them offline. Never share them.");
    lv_obj_set_style_text_color(body, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(body, &lv_font_montserrat_16, 0);
    lv_obj_set_pos(body, 24, 48);

    for (int i = 0; i < 12; i++) {
        int col = i / 6;
        int row = i % 6;
        int x = 28 + col * 360;
        int y = 84 + row * 30;

        lv_obj_t *word = lv_label_create(card);
        lv_label_set_text_fmt(word, "%2d. %s", i + 1, g_onboarding.mnemonic[i]);
        lv_obj_set_style_text_color(word, COLOR_TEXT, 0);
        lv_obj_set_style_text_font(word, &lv_font_montserrat_18, 0);
        lv_obj_set_pos(word, x, y);
    }

    lv_obj_t *continue_btn = create_button(card, 24, 276, 720, 46, "CONTINUE", COLOR_BITCOIN);
    lv_obj_add_event_cb(continue_btn, continue_click_cb, LV_EVENT_CLICKED, NULL);

    lv_scr_load(scr);
}
