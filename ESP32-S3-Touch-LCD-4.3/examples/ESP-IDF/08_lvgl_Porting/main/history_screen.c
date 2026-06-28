#include "history_screen.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "dashboard.h"
#include "esp_log.h"
#include "lvgl.h"
#include "tx_history.h"

static const char *TAG = "history";

#define SCREEN_W        800
#define SCREEN_H        480
#define MARGIN_X        16
#define COLOR_BG        lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG   lv_color_hex(0x1E1E1E)
#define COLOR_BORDER    lv_color_hex(0x2A2A2A)
#define COLOR_TEXT      lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM  lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN   lv_color_hex(0xF7931A)
#define COLOR_EXPORTED  lv_color_hex(0x35D07F)
#define COLOR_BACK_BTN  lv_color_hex(0xB0B0B0)
#define CARD_W          728
#define CARD_H          67
#define CARD_GAP        12
#define CARD_PAD_TOP    8
#define CARD_PAD_BOTTOM 8
#define CARD_PAD_X      10
#define CARD_LINE1_Y    8
#define CARD_LINE2_Y    26
#define CARD_LINE3_Y    47

static size_t s_detail_index;

static void history_detail_create(size_t index);
static void history_raw_tx_create(size_t index);

static void style_screen(lv_obj_t *scr)
{
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
}

static void style_button(lv_obj_t *button, lv_color_t bg, lv_color_t border)
{
    lv_obj_set_style_bg_color(button, bg, 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(button, border, 0);
    lv_obj_set_style_border_width(button, 1, 0);
    lv_obj_set_style_shadow_width(button, 0, 0);
    lv_obj_set_style_radius(button, 8, 0);
    lv_obj_set_style_pad_all(button, 0, 0);
    lv_obj_clear_flag(button, LV_OBJ_FLAG_SCROLLABLE);
}

static void add_header(lv_obj_t *scr, const char *title,
                       lv_event_cb_t back_cb)
{
    lv_obj_t *back = lv_label_create(scr);
    lv_label_set_text(back, LV_SYMBOL_LEFT " BACK");
    lv_obj_set_style_text_color(back, COLOR_BACK_BTN, 0);
    lv_obj_set_style_text_font(back, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(back, MARGIN_X, 18);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *title_label = lv_label_create(scr);
    lv_label_set_text(title_label, title);
    lv_obj_set_style_text_color(title_label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_20, 0);
    lv_obj_align(title_label, LV_ALIGN_TOP_MID, 0, 14);
}

static void shorten_address(const char *address, char *out, size_t out_len)
{
    size_t len;

    if (out == NULL || out_len == 0) {
        return;
    }

    if (address == NULL) {
        out[0] = '\0';
        return;
    }

    len = strlen(address);
    if (len <= 14 || out_len < 15) {
        snprintf(out, out_len, "%s", address);
        return;
    }

    snprintf(out, out_len, "%.6s...%.4s", address, &address[len - 4U]);
}

static void dashboard_back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    dashboard_create();
}

static void list_back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    history_screen_create();
}

static void card_click_cb(lv_event_t *e)
{
    size_t index = (size_t)(uintptr_t)lv_event_get_user_data(e);

    history_detail_create(index);
}

static void show_raw_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    history_raw_tx_create(s_detail_index);
}

static void add_detail_row(lv_obj_t *parent, int y, const char *label,
                           const char *value)
{
    lv_obj_t *label_obj = lv_label_create(parent);
    lv_label_set_text(label_obj, label);
    lv_obj_set_style_text_color(label_obj, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(label_obj, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(label_obj, 0, y);

    lv_obj_t *value_obj = lv_label_create(parent);
    lv_label_set_text(value_obj, value);
    lv_obj_set_style_text_color(value_obj, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(value_obj, &lv_font_montserrat_18, 0);
    lv_label_set_long_mode(value_obj, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(value_obj, 700);
    lv_obj_set_pos(value_obj, 0, y + 22);
}

static void create_history_card(lv_obj_t *list, int y, const char *asset,
                                const char *amount, const char *address,
                                const char *nonce, bool clickable,
                                size_t index)
{
    lv_obj_t *card = lv_obj_create(list);
    lv_obj_set_size(card, CARD_W, CARD_H);
    lv_obj_set_pos(card, 0, y);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, COLOR_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, 8, 0);
    lv_obj_set_style_pad_top(card, CARD_PAD_TOP, 0);
    lv_obj_set_style_pad_bottom(card, CARD_PAD_BOTTOM, 0);
    lv_obj_set_style_pad_left(card, CARD_PAD_X, 0);
    lv_obj_set_style_pad_right(card, CARD_PAD_X, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);

    if (clickable) {
        lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(card, card_click_cb, LV_EVENT_CLICKED,
                            (void *)(uintptr_t)index);
    }

    lv_obj_t *title = lv_label_create(card);
    lv_label_set_text_fmt(title, LV_SYMBOL_UP " Sent %s", asset);
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
    lv_obj_set_pos(title, 0, CARD_LINE1_Y - CARD_PAD_TOP);

    lv_obj_t *status = lv_label_create(card);
    lv_label_set_text(status, "\xE2\x80\xA2 Exported");
    lv_obj_set_style_text_color(status, COLOR_EXPORTED, 0);
    lv_obj_set_style_text_font(status, &lv_font_montserrat_12, 0);
    lv_obj_align(status, LV_ALIGN_TOP_RIGHT, 0, CARD_LINE1_Y - CARD_PAD_TOP);

    lv_obj_t *amount_label = lv_label_create(card);
    lv_label_set_text(amount_label, amount);
    lv_obj_set_style_text_color(amount_label, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(amount_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(amount_label, 0, CARD_LINE2_Y - CARD_PAD_TOP);

    lv_obj_t *address_label = lv_label_create(card);
    lv_label_set_text(address_label, address);
    lv_obj_set_style_text_color(address_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(address_label, &lv_font_montserrat_12, 0);
    lv_obj_set_pos(address_label, 0, CARD_LINE3_Y - CARD_PAD_TOP);

    lv_obj_t *nonce_label = lv_label_create(card);
    lv_label_set_text(nonce_label, nonce);
    lv_obj_set_style_text_color(nonce_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(nonce_label, &lv_font_montserrat_12, 0);
    lv_obj_align(nonce_label, LV_ALIGN_TOP_RIGHT, 0,
                 CARD_LINE3_Y - CARD_PAD_TOP);
}

void history_screen_create(void)
{
    size_t count = tx_history_count();
    lv_obj_t *scr = lv_obj_create(NULL);

    ESP_LOGI(TAG, "[HISTORY] Creating transaction history screen");
    style_screen(scr);
    add_header(scr, "Transaction History", dashboard_back_click_cb);

    if (count == 0) {
        lv_obj_t *empty = lv_label_create(scr);
        lv_label_set_text(empty, "No transactions yet");
        lv_obj_set_style_text_color(empty, COLOR_TEXT_DIM, 0);
        lv_obj_set_style_text_font(empty, &lv_font_montserrat_24, 0);
        lv_obj_center(empty);
        lv_scr_load(scr);
        return;
    }

    lv_obj_t *list = lv_obj_create(scr);
    lv_obj_set_size(list, 752, 370);
    lv_obj_set_pos(list, 24, 78);
    lv_obj_set_style_bg_opa(list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(list, 0, 0);
    lv_obj_set_style_pad_all(list, 0, 0);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);

    for (size_t i = 0; i < count; i++) {
        const tx_history_entry_t *entry = tx_history_get_newest(i);
        char amount[40];
        char address[24];
        char nonce[32];

        if (entry == NULL) {
            continue;
        }

        snprintf(amount, sizeof(amount), "%s %s",
                 entry->amount, entry->asset_symbol);
        shorten_address(entry->recipient_address, address, sizeof(address));
        snprintf(nonce, sizeof(nonce), "Nonce %lu",
                 (unsigned long)entry->nonce);
        create_history_card(list, (int)i * (CARD_H + CARD_GAP),
                            entry->asset_symbol, amount, address, nonce,
                            true, i);
    }

    lv_scr_load(scr);
}

static void history_detail_create(size_t index)
{
    const tx_history_entry_t *entry = tx_history_get_newest(index);
    char amount[40];
    char nonce[24];
    char address[24];
    lv_obj_t *scr;
    lv_obj_t *panel;
    lv_obj_t *back_btn;
    lv_obj_t *show_raw;

    if (entry == NULL) {
        history_screen_create();
        return;
    }

    s_detail_index = index;
    snprintf(amount, sizeof(amount), "%s %s",
             entry->amount, entry->asset_symbol);
    snprintf(nonce, sizeof(nonce), "%lu", (unsigned long)entry->nonce);
    shorten_address(entry->recipient_address, address, sizeof(address));

    scr = lv_obj_create(NULL);
    style_screen(scr);
    add_header(scr, "Transaction Detail", list_back_click_cb);

    panel = lv_obj_create(scr);
    lv_obj_set_size(panel, 752, 282);
    lv_obj_set_pos(panel, 24, 78);
    lv_obj_set_style_bg_color(panel, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(panel, COLOR_BORDER, 0);
    lv_obj_set_style_border_width(panel, 1, 0);
    lv_obj_set_style_radius(panel, 8, 0);
    lv_obj_set_style_pad_all(panel, 18, 0);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);

    add_detail_row(panel, 0, "Asset", entry->asset_symbol);
    add_detail_row(panel, 64, "Amount", amount);
    add_detail_row(panel, 128, "Recipient", address);
    add_detail_row(panel, 192, "Nonce", nonce);

    lv_obj_t *fee_label = lv_label_create(panel);
    lv_label_set_text(fee_label, "Fee");
    lv_obj_set_style_text_color(fee_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(fee_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(fee_label, 360, 192);

    lv_obj_t *fee_value = lv_label_create(panel);
    lv_label_set_text(fee_value, entry->fee);
    lv_obj_set_style_text_color(fee_value, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(fee_value, &lv_font_montserrat_18, 0);
    lv_obj_set_pos(fee_value, 360, 214);

    lv_obj_t *status_label = lv_label_create(panel);
    lv_label_set_text(status_label, "Status");
    lv_obj_set_style_text_color(status_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(status_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(status_label, 520, 192);

    lv_obj_t *status_value = lv_label_create(panel);
    lv_label_set_text(status_value, entry->exported ? "Exported" : "Signed");
    lv_obj_set_style_text_color(status_value, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(status_value, &lv_font_montserrat_18, 0);
    lv_obj_set_pos(status_value, 520, 214);

    back_btn = lv_btn_create(scr);
    lv_obj_set_size(back_btn, 220, 54);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_MID, -126, -28);
    style_button(back_btn, COLOR_CARD_BG, COLOR_BITCOIN);
    lv_obj_add_event_cb(back_btn, list_back_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *back_text = lv_label_create(back_btn);
    lv_label_set_text(back_text, "Back");
    lv_obj_set_style_text_color(back_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(back_text, &lv_font_montserrat_16, 0);
    lv_obj_center(back_text);

    show_raw = lv_btn_create(scr);
    lv_obj_set_size(show_raw, 220, 54);
    lv_obj_align(show_raw, LV_ALIGN_BOTTOM_MID, 126, -28);
    style_button(show_raw, COLOR_BITCOIN, COLOR_BITCOIN);
    lv_obj_add_event_cb(show_raw, show_raw_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *raw_text = lv_label_create(show_raw);
    lv_label_set_text(raw_text, "Show Raw TX");
    lv_obj_set_style_text_color(raw_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(raw_text, &lv_font_montserrat_16, 0);
    lv_obj_center(raw_text);

    lv_scr_load(scr);
}

static void history_raw_tx_create(size_t index)
{
    const tx_history_entry_t *entry = tx_history_get_newest(index);
    lv_obj_t *scr;
    lv_obj_t *text_box;
    lv_obj_t *raw_label;
    lv_obj_t *back_btn;

    if (entry == NULL) {
        history_screen_create();
        return;
    }

    scr = lv_obj_create(NULL);
    style_screen(scr);
    add_header(scr, "Raw Transaction", list_back_click_cb);

    text_box = lv_obj_create(scr);
    lv_obj_set_size(text_box, 752, 304);
    lv_obj_set_pos(text_box, 24, 82);
    lv_obj_set_style_bg_color(text_box, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(text_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(text_box, COLOR_BORDER, 0);
    lv_obj_set_style_border_width(text_box, 1, 0);
    lv_obj_set_style_radius(text_box, 8, 0);
    lv_obj_set_style_pad_all(text_box, 18, 0);
    lv_obj_set_scroll_dir(text_box, LV_DIR_VER);

    raw_label = lv_label_create(text_box);
    lv_label_set_text(raw_label,
                      entry->raw_tx[0] != '\0' ?
                      entry->raw_tx : "Raw transaction not available");
    lv_obj_set_style_text_color(raw_label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(raw_label, &lv_font_montserrat_16, 0);
    lv_label_set_long_mode(raw_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(raw_label, 700);
    lv_obj_set_pos(raw_label, 0, 0);

    back_btn = lv_btn_create(scr);
    lv_obj_set_size(back_btn, 240, 54);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_MID, 0, -24);
    style_button(back_btn, COLOR_CARD_BG, COLOR_BITCOIN);
    lv_obj_add_event_cb(back_btn, list_back_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *back_text = lv_label_create(back_btn);
    lv_label_set_text(back_text, "Back");
    lv_obj_set_style_text_color(back_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(back_text, &lv_font_montserrat_16, 0);
    lv_obj_center(back_text);

    lv_scr_load(scr);
}
