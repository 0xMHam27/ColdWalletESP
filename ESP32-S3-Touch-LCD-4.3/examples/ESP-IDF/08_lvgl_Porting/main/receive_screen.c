/*
 * receive_screen.c — Receive Screen (Phase 3.1E, Final)
 *
 * Displays wallet address + QR code.
 *
 * Layout:
 *   Top Bar:  < BACK | RECEIVE | battery
 *   Content:  Your Address | Address card + copy | QR container
 *   Nav:      HOME (active) | ASSETS | HISTORY | SETTINGS
 */

#include "receive_screen.h"
#include "dashboard.h"
#include "assets_screen.h"
#include "device_screen.h"
#include "history_screen.h"
#include "nav_assets.h"
#include "nav_history.h"
#include "icon_settings.h"
#include "settings_screen.h"
#include "wallet/address_context.h"
#include "wallet/security_utils.h"
#include "esp_log.h"
#include "extra/libs/qrcode/lv_qrcode.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "receive";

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
#define NAV_H               80
#define NAV_FONT            &lv_font_montserrat_14
#define ADDR_BOX_W          500
#define ADDR_BOX_H          60
#define ETH_ADDRESS_LEN     43

static char s_receive_address[ETH_ADDRESS_LEN];
static bool s_receive_address_ready;
static char s_copy_buffer[ETH_ADDRESS_LEN];
static bool s_copy_buffer_ready;
static lv_obj_t *s_receive_addr_label = NULL;
static lv_obj_t *s_receive_qr_img = NULL;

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

static void receive_address_text(char text[48])
{
    char address[ETH_ADDRESS_LEN];

    s_receive_address_ready = wallet_address_get_eth(address);
    if (!s_receive_address_ready) {
        snprintf(text, 48, "No wallet initialized");
        secure_memzero(s_receive_address, sizeof(s_receive_address));
        secure_memzero(s_copy_buffer, sizeof(s_copy_buffer));
        s_copy_buffer_ready = false;
        return;
    }

    memcpy(s_receive_address, address, ETH_ADDRESS_LEN);
    memcpy(text, address, 21);
    text[21] = '\n';
    memcpy(&text[22], &address[21], 21);
    text[43] = '\0';
}

void receive_screen_refresh_address(void)
{
    char address_text[48];

    receive_address_text(address_text);

    if (s_receive_addr_label != NULL) {
        lv_label_set_text(s_receive_addr_label, address_text);
    }

    if (s_receive_qr_img != NULL) {
        if (s_receive_address_ready) {
            lv_qrcode_update(s_receive_qr_img, s_receive_address, strlen(s_receive_address));
            lv_obj_clear_flag(s_receive_qr_img, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(s_receive_qr_img, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

/* ---- Toast state ---- */
static lv_obj_t *s_toast = NULL;

static void toast_hide_cb(lv_timer_t *timer)
{
    if (s_toast) {
        lv_label_set_text(s_toast, "COPY");
        lv_obj_add_flag(s_toast, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_opa(s_toast, LV_OPA_COVER, 0);
    }
    lv_timer_del(timer);
}

/* ---- Copy icon callback ---- */
static void copy_click_cb(lv_event_t *e)
{
    char address[ETH_ADDRESS_LEN];

    LV_UNUSED(e);
    ESP_LOGI(TAG, "[RECEIVE] Copy icon tapped");

    if (wallet_address_get_eth(address)) {
        memcpy(s_copy_buffer, address, ETH_ADDRESS_LEN);
        s_copy_buffer_ready = true;
    } else {
        secure_memzero(s_copy_buffer, sizeof(s_copy_buffer));
        s_copy_buffer_ready = false;
    }
    secure_memzero(address, sizeof(address));

    if (s_toast) {
        lv_label_set_text(s_toast, "COPIED " LV_SYMBOL_OK);
        lv_obj_clear_flag(s_toast, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_opa(s_toast, LV_OPA_COVER, 0);
        lv_timer_create(toast_hide_cb, 1500, NULL);
    }
}

/* ---- Navigation callbacks ---- */
static void back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[BACK] tapped, returning to dashboard");
    dashboard_create();
}

static void nav_home_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[NAV] HOME tapped");
    dashboard_create();
}

static void nav_assets_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[NAV] ASSETS tapped");
    assets_screen_create();
}

static void nav_history_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[NAV] HISTORY tapped");
    history_screen_create();
}

static void nav_settings_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    settings_screen_create();
}

/* ---- Create nav bar (HOME active) ---- */
static void create_nav_bar(lv_obj_t *parent)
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
    bool nav_active[] = { true, false, false, false };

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

        lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE);

        if (i == 0) {
            lv_obj_t *nicon = lv_label_create(item);
            lv_label_set_text(nicon, LV_SYMBOL_HOME);
            lv_obj_set_style_text_color(nicon,
                nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
            lv_obj_set_style_text_font(nicon, &lv_font_montserrat_24, 0);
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

        /* Click handlers */
        if (i == 1) {
            lv_obj_add_event_cb(item, nav_assets_click_cb, LV_EVENT_CLICKED, NULL);
        }
        if (i == 2) {
            lv_obj_add_event_cb(item, nav_history_click_cb, LV_EVENT_CLICKED, NULL);
        }
        if (i == 3) {
            lv_obj_add_event_cb(item, nav_settings_click_cb, LV_EVENT_CLICKED, NULL);
        }

        lv_obj_t *nlbl = lv_label_create(item);
        lv_label_set_text(nlbl, nav_labels[i]);
        lv_obj_set_style_text_color(nlbl,
            nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
        lv_obj_set_style_text_font(nlbl, NAV_FONT, 0);
    }
}

/* ============================================================
 * Receive screen creation
 * ============================================================ */
void receive_screen_create(void)
{
    char address_text[48];

    receive_address_text(address_text);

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
    lv_label_set_text(title, "RECEIVE");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t *battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);

    /* --- "Your Address" title --- */
    lv_obj_t *addr_title = lv_label_create(scr);
    lv_label_set_text(addr_title, "Your Address");
    lv_obj_set_style_text_color(addr_title, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(addr_title, &lv_font_montserrat_16, 0);
    lv_obj_align(addr_title, LV_ALIGN_TOP_MID, 0, TOP_BAR_H + 16);

    /* --- Address box --- */
    int addr_box_y = TOP_BAR_H + 44;
    lv_obj_t *addr_box = lv_obj_create(scr);
    lv_obj_set_size(addr_box, ADDR_BOX_W, ADDR_BOX_H);
    lv_obj_align(addr_box, LV_ALIGN_TOP_MID, 0, addr_box_y);
    lv_obj_set_style_bg_color(addr_box, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(addr_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(addr_box, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(addr_box, 1, 0);
    lv_obj_set_style_radius(addr_box, 10, 0);
    lv_obj_set_style_pad_all(addr_box, 0, 0);
    lv_obj_set_style_pad_left(addr_box, 16, 0);
    lv_obj_set_style_pad_right(addr_box, 16, 0);
    lv_obj_clear_flag(addr_box, LV_OBJ_FLAG_SCROLLABLE);

    /* Address text (centered) */
    lv_obj_t *addr_text = lv_label_create(addr_box);
    s_receive_addr_label = addr_text;
    lv_label_set_text(addr_text, address_text);
    lv_obj_set_style_text_color(addr_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(addr_text, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(addr_text, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(addr_text, LV_ALIGN_CENTER, 0, 0);

    /* Copy icon */
    lv_obj_t *copy_icon = lv_label_create(addr_box);
    lv_label_set_text(copy_icon, LV_SYMBOL_COPY);
    lv_obj_set_style_text_color(copy_icon, COLOR_BACK_BTN, 0);
    lv_obj_set_style_text_font(copy_icon, &lv_font_montserrat_20, 0);
    lv_obj_align(copy_icon, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_add_flag(copy_icon, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(copy_icon, copy_click_cb, LV_EVENT_CLICKED, NULL);

    /* Toast label (hidden) */
    s_toast = lv_label_create(scr);
    lv_label_set_text(s_toast, "COPY");
    lv_obj_set_style_text_color(s_toast, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(s_toast, &lv_font_montserrat_16, 0);
    lv_obj_align(s_toast, LV_ALIGN_TOP_MID, 0, addr_box_y + ADDR_BOX_H + 4);
    lv_obj_add_flag(s_toast, LV_OBJ_FLAG_HIDDEN);

    /* --- QR Container --- */
    int qr_container_y = addr_box_y + ADDR_BOX_H + 24;
    int qr_pad = 14;
    int qr_box_size = 180 + qr_pad * 2;  /* = 208 */

    lv_obj_t *qr_box = lv_obj_create(scr);
    lv_obj_set_size(qr_box, qr_box_size, qr_box_size);
    lv_obj_align(qr_box, LV_ALIGN_TOP_MID, 0, qr_container_y);
    lv_obj_set_style_bg_color(qr_box, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(qr_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(qr_box, COLOR_TEXT, 0);
    lv_obj_set_style_border_width(qr_box, 1, 0);
    lv_obj_set_style_radius(qr_box, 8, 0);
    lv_obj_set_style_pad_all(qr_box, 0, 0);
    lv_obj_clear_flag(qr_box, LV_OBJ_FLAG_SCROLLABLE);

    if (s_receive_address_ready) {
        lv_obj_t *qr_img = lv_qrcode_create(qr_box, 180,
                                            lv_color_hex(0x000000),
                                            lv_color_hex(0xFFFFFF));
        s_receive_qr_img = qr_img;
        lv_qrcode_update(qr_img, s_receive_address, strlen(s_receive_address));
        lv_obj_center(qr_img);
    } else {
        s_receive_qr_img = NULL;
    }

    lv_obj_t *qr_subtitle = lv_label_create(scr);
    lv_label_set_text(qr_subtitle, "Scan with MetaMask or Trust Wallet");
    lv_obj_set_style_text_color(qr_subtitle, COLOR_NAV_INACTIVE, 0);
    lv_obj_set_style_text_font(qr_subtitle, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_align(qr_subtitle, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align_to(qr_subtitle, qr_box, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);

    /* --- Bottom Navigation (HOME active) --- */
    create_nav_bar(scr);

    /* Load screen */
    lv_scr_load(scr);
}

bool receive_screen_get_copy_buffer(char address[43])
{
    if (address == NULL || !s_copy_buffer_ready) {
        return false;
    }

    memcpy(address, s_copy_buffer, ETH_ADDRESS_LEN);
    return true;
}
