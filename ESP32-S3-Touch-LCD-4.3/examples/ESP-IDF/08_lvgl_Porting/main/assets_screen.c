/*
 * assets_screen.c — Assets Screen (Phase 3.1B-B)
 *
 * UI + Navigation logic. Mock data. No blockchain logic.
 *
 * Layout:
 *   Top Bar:  < BACK | ASSETS | battery
 *   List:     BTC Native, BTC.B, BNB, USDT rows
 *   Nav:      HOME | ASSETS (active) | HISTORY | SETTINGS
 */

#include "assets_screen.h"
#include "dashboard.h"
#include "device_screen.h"
#include "history_screen.h"
#include "nav_assets.h"
#include "nav_history.h"
#include "icon_settings.h"
#include "settings_screen.h"
#include "btc_logo.h"
#include "icon_bnb.h"
#include "icon_usdt.h"
#include "wallet/asset_cache.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include <stdint.h>

static const char *TAG = "assets";
#define icon_bitcoin btc_logo

/* ---- Colors ---- */
#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT           lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM       lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN        lv_color_hex(0xF7931A)
#define COLOR_NAV_INACTIVE   lv_color_hex(0x666666)
#define COLOR_BACK_BTN       lv_color_hex(0xB0B0B0)

/* ---- Layout ---- */
#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define ROW_H               80
#define ROW_PAD             14
#define ICON_SIZE           44
#define CARD_RADIUS         12
#define NAV_H               80
#define NAV_FONT            &lv_font_montserrat_14
#define MODAL_W             520
#define MODAL_H             270
#define MODAL_INPUT_W       320
#define MODAL_INPUT_H       44

/* ---- Helper ---- */
static void make_transparent(lv_obj_t *obj)
{
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_pad_left(obj, 0, 0);
    lv_obj_set_style_pad_right(obj, 0, 0);
    lv_obj_set_style_pad_top(obj, 0, 0);
    lv_obj_set_style_pad_bottom(obj, 0, 0);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

/* ---- Asset data ---- */
typedef struct {
    const char *name;
    const char *ticker;
    const char *type;
    const lv_img_dsc_t *icon;
    uint16_t zoom;          /* per-icon zoom (source size varies) */
    const char *(*balance_getter)(void);
    void (*balance_setter)(const char *v);
} asset_item_t;

static const asset_item_t assets[] = {
    { "Bitcoin Native",  "BTC",   "NATIVE", &icon_bitcoin, 85,  asset_cache_get_btc_native, asset_cache_set_btc_native },
    { "Bitcoin BEP20",   "BTC.B", "BEP20",  &icon_bitcoin, 85,  asset_cache_get_btcb,       asset_cache_set_btcb },
    { "BNB Smart Chain", "BNB",   "BEP20",  &icon_bnb,    220, asset_cache_get_bnb,        asset_cache_set_bnb },
    { "Tether USD",      "USDT",  "BEP20",  &icon_usdt,   220, asset_cache_get_usdt,       asset_cache_set_usdt },
};
#define ASSET_COUNT 4

typedef struct {
    lv_obj_t *modal;
    lv_obj_t *keyboard;
    lv_obj_t *balance_input;
    lv_obj_t *error_label;
    const asset_item_t *item;
} edit_asset_modal_ctx_t;

static edit_asset_modal_ctx_t s_modal;

static void close_edit_asset_modal(void)
{
    if (s_modal.keyboard != NULL) {
        lv_obj_del(s_modal.keyboard);
    }
    if (s_modal.modal != NULL) {
        lv_obj_del(s_modal.modal);
    }
    memset(&s_modal, 0, sizeof(s_modal));
}

static void set_modal_error(const char *message)
{
    if (s_modal.error_label != NULL) {
        lv_label_set_text(s_modal.error_label, message == NULL ? "" : message);
    }
}

static bool is_valid_balance_text(const char *text)
{
    bool seen_digit = false;
    bool seen_dot = false;

    if (text == NULL || text[0] == '\0') {
        return false;
    }

    for (size_t i = 0; text[i] != '\0'; i++) {
        if (text[i] >= '0' && text[i] <= '9') {
            seen_digit = true;
            continue;
        }
        if (text[i] == '.' && !seen_dot) {
            seen_dot = true;
            continue;
        }
        return false;
    }

    return seen_digit;
}

static void edit_asset_keyboard_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        if (s_modal.keyboard != NULL) {
            lv_obj_add_flag(s_modal.keyboard, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

static void edit_asset_input_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *target = lv_event_get_target(e);

    if (code == LV_EVENT_FOCUSED) {
        set_modal_error("");
        if (s_modal.keyboard == NULL) {
            s_modal.keyboard = lv_keyboard_create(lv_scr_act());
            lv_keyboard_set_mode(s_modal.keyboard, LV_KEYBOARD_MODE_NUMBER);
            lv_obj_set_size(s_modal.keyboard, MODAL_W, 105);
            lv_obj_align(s_modal.keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
            lv_obj_set_style_bg_color(s_modal.keyboard, lv_color_hex(0x2A2A2A), 0);
            lv_obj_set_style_bg_opa(s_modal.keyboard, LV_OPA_COVER, 0);
            lv_obj_add_event_cb(s_modal.keyboard, edit_asset_keyboard_event_cb, LV_EVENT_ALL, NULL);
        }

        lv_obj_clear_flag(s_modal.keyboard, LV_OBJ_FLAG_HIDDEN);
        lv_keyboard_set_textarea(s_modal.keyboard, target);
    }
}

static void edit_asset_cancel_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    close_edit_asset_modal();
}

static void edit_asset_save_cb(lv_event_t *e)
{
    const char *text;

    LV_UNUSED(e);

    text = lv_textarea_get_text(s_modal.balance_input);
    if (!is_valid_balance_text(text)) {
        set_modal_error("Invalid balance");
        return;
    }

    s_modal.item->balance_setter(text);
    if (!asset_cache_save()) {
        set_modal_error("Save failed");
        return;
    }

    close_edit_asset_modal();
    assets_screen_create();
}

static lv_obj_t *create_modal_button(lv_obj_t *parent, int x, const char *text,
                                     lv_color_t bg, bool primary,
                                     lv_event_cb_t cb)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 190, 46);
    lv_obj_set_pos(btn, x, 204);
    lv_obj_set_style_bg_color(btn, bg, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(btn, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(btn, primary ? 0 : 1, 0);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
    lv_obj_center(label);

    return btn;
}

static void open_edit_asset_modal(const asset_item_t *item)
{
    close_edit_asset_modal();
    s_modal.item = item;

    s_modal.modal = lv_obj_create(lv_scr_act());
    lv_obj_set_size(s_modal.modal, MODAL_W, MODAL_H);
    lv_obj_center(s_modal.modal);
    lv_obj_set_style_bg_color(s_modal.modal, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(s_modal.modal, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_modal.modal, CARD_RADIUS, 0);
    lv_obj_set_style_border_color(s_modal.modal, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(s_modal.modal, 1, 0);
    lv_obj_set_style_pad_all(s_modal.modal, 18, 0);
    lv_obj_clear_flag(s_modal.modal, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(s_modal.modal);
    lv_label_set_text(title, "Edit Asset");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 0);

    lv_obj_t *name = lv_label_create(s_modal.modal);
    lv_label_set_text(name, item->name);
    lv_obj_set_style_text_color(name, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(name, &lv_font_montserrat_16, 0);
    lv_obj_set_pos(name, 22, 48);

    lv_obj_t *ticker = lv_label_create(s_modal.modal);
    lv_label_set_text(ticker, item->ticker);
    lv_obj_set_style_text_color(ticker, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(ticker, &lv_font_montserrat_16, 0);
    lv_obj_align(ticker, LV_ALIGN_TOP_RIGHT, -22, 48);

    lv_obj_t *input_label = lv_label_create(s_modal.modal);
    lv_label_set_text(input_label, "Balance");
    lv_obj_set_style_text_color(input_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(input_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(input_label, 22, 94);

    s_modal.balance_input = lv_textarea_create(s_modal.modal);
    lv_obj_set_size(s_modal.balance_input, MODAL_INPUT_W, MODAL_INPUT_H);
    lv_obj_set_pos(s_modal.balance_input, 170, 82);
    lv_textarea_set_one_line(s_modal.balance_input, true);
    lv_textarea_set_max_length(s_modal.balance_input, 20);
    lv_textarea_set_text(s_modal.balance_input, item->balance_getter());
    lv_obj_set_style_bg_color(s_modal.balance_input, lv_color_hex(0x151515), 0);
    lv_obj_set_style_bg_opa(s_modal.balance_input, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_modal.balance_input, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(s_modal.balance_input, 1, 0);
    lv_obj_set_style_radius(s_modal.balance_input, 8, 0);
    lv_obj_set_style_text_color(s_modal.balance_input, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(s_modal.balance_input, &lv_font_montserrat_16, 0);
    lv_obj_set_style_pad_left(s_modal.balance_input, 12, 0);
    lv_obj_set_style_pad_right(s_modal.balance_input, 12, 0);
    lv_obj_add_event_cb(s_modal.balance_input, edit_asset_input_event_cb, LV_EVENT_ALL, NULL);

    s_modal.error_label = lv_label_create(s_modal.modal);
    lv_label_set_text(s_modal.error_label, "");
    lv_obj_set_style_text_color(s_modal.error_label, lv_color_hex(0xFF1744), 0);
    lv_obj_set_style_text_font(s_modal.error_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(s_modal.error_label, 170, 132);

    create_modal_button(s_modal.modal, 22, "CANCEL",
                        lv_color_hex(0x151515), false, edit_asset_cancel_cb);
    create_modal_button(s_modal.modal, MODAL_W - 18 - 190 - 18, "SAVE",
                        COLOR_BITCOIN, true, edit_asset_save_cb);
}

static void asset_row_click_cb(lv_event_t *e)
{
    const asset_item_t *item = lv_event_get_user_data(e);

    if (item != NULL) {
        open_edit_asset_modal(item);
    }
}

/* ---- HOME nav click → back to dashboard ---- */
static void nav_home_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[NAV] HOME tapped, returning to dashboard");
    dashboard_create();
}

/* ---- BACK button click → back to dashboard ---- */
static void back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[BACK] tapped, returning to dashboard");
    dashboard_create();
}

/* ---- HISTORY nav click → history screen ---- */
static void nav_history_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[NAV] HISTORY tapped");
    history_screen_create();
}

/* ---- SETTINGS nav click → settings screen ---- */
static void nav_settings_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[NAV] SETTINGS tapped");
    settings_screen_create();
}

/* ---- Create one asset row ---- */
static lv_obj_t *create_asset_row(lv_obj_t *parent, int y, const asset_item_t *item)
{
    int row_w = SCREEN_W - 2 * MARGIN_X;

    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, row_w, ROW_H);
    lv_obj_set_pos(row, MARGIN_X, y);
    lv_obj_set_style_bg_color(row, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(row, CARD_RADIUS, 0);
    lv_obj_set_style_border_color(row, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(row, 1, 0);
    lv_obj_set_style_pad_all(row, ROW_PAD, 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(row, asset_row_click_cb, LV_EVENT_CLICKED, (void *)item);

    /* Coin icon — orange circle + white logo */
    lv_obj_t *circle = lv_obj_create(row);
    lv_obj_set_size(circle, ICON_SIZE, ICON_SIZE);
    lv_obj_set_style_bg_color(circle, COLOR_BITCOIN, 0);
    lv_obj_set_style_bg_opa(circle, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(circle, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(circle, 0, 0);
    lv_obj_set_style_pad_all(circle, 0, 0);
    lv_obj_clear_flag(circle, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(circle, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_add_flag(circle, LV_OBJ_FLAG_EVENT_BUBBLE);

    lv_obj_t *icon = lv_img_create(circle);
    lv_img_set_src(icon, item->icon);
    lv_img_set_zoom(icon, item->zoom);
    lv_obj_set_style_img_recolor(icon, COLOR_TEXT, 0);
    lv_obj_set_style_img_recolor_opa(icon, LV_OPA_COVER, 0);
    lv_obj_center(icon);
    lv_obj_add_flag(icon, LV_OBJ_FLAG_EVENT_BUBBLE);

    /* Name */
    lv_obj_t *name = lv_label_create(row);
    lv_label_set_text(name, item->name);
    lv_obj_set_style_text_color(name, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(name, &lv_font_montserrat_16, 0);
    lv_obj_align(name, LV_ALIGN_TOP_LEFT, ICON_SIZE + 12, 4);
    lv_obj_add_flag(name, LV_OBJ_FLAG_EVENT_BUBBLE);

    /* Ticker text */
    lv_obj_t *ticker = lv_label_create(row);
    lv_label_set_text(ticker, item->ticker);
    lv_obj_set_style_text_color(ticker, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(ticker, &lv_font_montserrat_14, 0);
    lv_obj_align(ticker, LV_ALIGN_TOP_LEFT, ICON_SIZE + 12, 28);
    lv_obj_add_flag(ticker, LV_OBJ_FLAG_EVENT_BUBBLE);

    /* Balance — top right */
    lv_obj_t *balance = lv_label_create(row);
    lv_label_set_text(balance, item->balance_getter());
    lv_obj_set_style_text_color(balance, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(balance, &lv_font_montserrat_16, 0);
    lv_obj_align(balance, LV_ALIGN_TOP_RIGHT, -24, 4);
    lv_obj_add_flag(balance, LV_OBJ_FLAG_EVENT_BUBBLE);

    /* Asset type — below balance */
    lv_obj_t *type = lv_label_create(row);
    lv_label_set_text(type, item->type);
    lv_obj_set_style_text_color(type, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(type, &lv_font_montserrat_14, 0);
    lv_obj_align(type, LV_ALIGN_TOP_RIGHT, -24, 28);
    lv_obj_add_flag(type, LV_OBJ_FLAG_EVENT_BUBBLE);

    /* Right arrow */
    lv_obj_t *arrow = lv_label_create(row);
    lv_label_set_text(arrow, LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_color(arrow, COLOR_NAV_INACTIVE, 0);
    lv_obj_set_style_text_font(arrow, &lv_font_montserrat_16, 0);
    lv_obj_align(arrow, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_add_flag(arrow, LV_OBJ_FLAG_EVENT_BUBBLE);

    return row;
}

/* ---- Create nav bar (ASSETS active) ---- */
static void create_nav_bar(lv_obj_t *parent, int active_idx)
{
    int nav_w = SCREEN_W - 2 * MARGIN_X;
    int nav_y = SCREEN_H - NAV_H;

    lv_obj_t *nav_bar = lv_obj_create(parent);
    lv_obj_set_size(nav_bar, nav_w, NAV_H);
    lv_obj_set_pos(nav_bar, MARGIN_X, nav_y);
    lv_obj_set_style_bg_color(nav_bar, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(nav_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(nav_bar, 1, 0);
    lv_obj_set_style_border_color(nav_bar, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_side(nav_bar, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_pad_all(nav_bar, 0, 0);
    lv_obj_clear_flag(nav_bar, LV_OBJ_FLAG_SCROLLABLE);

    const char *nav_labels[] = { "HOME", "ASSETS", "HISTORY", "SETTINGS" };
    bool nav_active[] = { false, true, false, false };

    int nav_item_w = nav_w / 4;
    for (int i = 0; i < 4; i++) {
        lv_obj_t *item = lv_obj_create(nav_bar);
        lv_obj_set_size(item, nav_item_w, NAV_H);
        lv_obj_set_pos(item, nav_item_w * i, 0);
        make_transparent(item);
        lv_obj_set_flex_flow(item, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(item, LV_FLEX_ALIGN_CENTER,
                                   LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(item, 8, 0);

        /* Make clickable */
        lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE);

        /* Icon — HOME uses symbol, others use image */
        if (i == 0) {
            lv_obj_t *nicon = lv_label_create(item);
            lv_label_set_text(nicon, LV_SYMBOL_HOME);
            lv_obj_set_style_text_color(nicon,
                nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
            lv_obj_set_style_text_font(nicon, &lv_font_montserrat_24, 0);
            /* HOME click → back to dashboard */
            lv_obj_add_event_cb(item, nav_home_click_cb, LV_EVENT_CLICKED, NULL);
        } else if (i == 2) {
            lv_obj_t *nicon = lv_img_create(item);
            lv_img_set_src(nicon, &nav_history);
            lv_img_set_zoom(nicon, 299);
            lv_obj_set_style_img_recolor(nicon,
                nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
            lv_obj_set_style_img_recolor_opa(nicon, LV_OPA_COVER, 0);
        } else {
            const lv_img_dsc_t *nav_img[] = { NULL, &nav_assets, NULL, &icon_settings };
            lv_obj_t *nicon = lv_img_create(item);
            lv_img_set_src(nicon, nav_img[i]);
            lv_img_set_zoom(nicon, 192);
            lv_obj_set_style_img_recolor(nicon,
                nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
            lv_obj_set_style_img_recolor_opa(nicon, LV_OPA_COVER, 0);
        }

        /* HISTORY nav click */
        if (i == 2) {
            lv_obj_add_event_cb(item, nav_history_click_cb, LV_EVENT_CLICKED, NULL);
        }

        /* SETTINGS nav click */
        if (i == 3) {
            lv_obj_add_event_cb(item, nav_settings_click_cb, LV_EVENT_CLICKED, NULL);
        }

        /* Label */
        lv_obj_t *nlbl = lv_label_create(item);
        lv_label_set_text(nlbl, nav_labels[i]);
        lv_obj_set_style_text_color(nlbl,
            nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
        lv_obj_set_style_text_font(nlbl, NAV_FONT, 0);
    }
}

/* ============================================================
 * Assets screen creation
 * ============================================================ */
void assets_screen_create(void)
{
    ESP_LOGI(TAG, "[ASSETS] Creating assets screen");
    asset_cache_load();

    /* --- Screen --- */
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    /* --- Top Bar --- */
    lv_obj_t *back = lv_label_create(scr);
    lv_label_set_text(back, LV_SYMBOL_LEFT " BACK");
    lv_obj_set_style_text_color(back, COLOR_BACK_BTN, 0);
    lv_obj_set_style_text_font(back, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(back, MARGIN_X, 18);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, back_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "ASSETS");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t *battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);

    /* --- Asset List --- */
    int list_y = TOP_BAR_H + 10;
    for (int i = 0; i < ASSET_COUNT; i++) {
        create_asset_row(scr, list_y + i * (ROW_H + 8), &assets[i]);
    }

    /* --- Bottom Navigation (ASSETS active) --- */
    create_nav_bar(scr, 1);

    lv_scr_load(scr);

    ESP_LOGI(TAG, "[ASSETS] Screen loaded");
}
