/*
 * dashboard.c — Dashboard Home Screen (Phase 3.1A-HW1 Rev)
 *
 * HW1 Revision:
 *   - BTC logo +10% (ring 64px)
 *   - Wallet icon +15% (zoom 294)
 *   - Card contrast: screen #0A0A0A, cards #1E1E1E
 *   - Graph width +10% (315px)
 *   - Action buttons: taller (110px), icon rings, larger icons
 *   - Bottom nav h=80, bigger icons/labels
 *   - Nav integrated (no extra card styling)
 *
 * Root: 768px at x=16 (centered on 800px).
 */

#include "dashboard.h"
#include "assets_screen.h"
#include "device_screen.h"
#include "history_screen.h"
#include "send_screen.h"
#include "receive_screen.h"
#include "settings_screen.h"
#include "edit_wallet_name_screen.h"
#include "select_account_modal.h"
#include "auto_lock.h"
#include "btc_logo_pin.h"
#include "icon_wallet.h"
#include "icon_receive.h"
#include "icon_send.h"
#include "icon_settings.h"
#include "nav_history.h"
#include "nav_assets.h"
#include "wallet/address_context.h"
#include "wallet/account_manager.h"
#include "wallet/asset_cache.h"
#include "wallet/wallet_profile.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "dashboard";

#define ETH_ADDRESS_LEN 43

static lv_obj_t *s_dashboard_addr_text = NULL;
static lv_obj_t *s_dashboard_network_text = NULL;

/* ---- Colors — HW1 Rev: stronger card contrast ---- */
#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT           lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM       lv_color_hex(0xA0A0A0)
#define COLOR_GREEN          lv_color_hex(0x22C55E)
#define COLOR_BITCOIN        lv_color_hex(0xF7931A)
#define COLOR_NAV_INACTIVE   lv_color_hex(0x666666)
#define COLOR_ICON_LIGHT     lv_color_hex(0xD0D0D0)

/* ---- Layout constants ---- */
#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define CARD_RADIUS         12
#define CARD_PAD            14

/* Header (LOCKED) */
#define HEADER_Y            12
#define HEADER_FONT         &lv_font_montserrat_14

/* Wallet card */
#define WALLET_CARD_Y       44
#define WALLET_CARD_H       90
#define WALLET_CARD_W       (SCREEN_W - 2 * MARGIN_X)
#define BTC_RING_SIZE       64

/* Asset row */
#define ASSET_ROW_Y         148
#define ASSET_ROW_H         100
#define ASSET_LABEL_FONT    &lv_font_montserrat_12
#define ASSET_VALUE_FONT    &lv_font_montserrat_28
#define ASSET_CHANGE_FONT   &lv_font_montserrat_14
#define GRAPH_W             315

/* Action buttons — HW1 Rev: taller, icon rings */
#define ACTION_Y            262
#define ACTION_CARD_W       180
#define ACTION_CARD_H       110
#define ACTION_ICON_ZOOM    224
#define ACTION_RING_SIZE    52
#define ACTION_LABEL_FONT   &lv_font_montserrat_14
#define ACTION_BORDER_W     2
#define ACTION_GAP          20

/* Bottom nav — HW1 Rev: h=80, integrated */
#define NAV_H               80
#define NAV_Y               (SCREEN_H - NAV_H)
#define NAV_ICON_FONT       &lv_font_montserrat_20
#define NAV_FONT            &lv_font_montserrat_14
#ifndef LV_SYMBOL_LOCK
#define LV_SYMBOL_LOCK      LV_SYMBOL_EYE_CLOSE
#endif
#ifndef LV_SYMBOL_UNLOCK
#define LV_SYMBOL_UNLOCK    LV_SYMBOL_EYE_OPEN
#endif

/* ============================================================
 * Helper: strip ALL default-theme styles
 * ============================================================ */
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

static bool dashboard_short_address(char text[24])
{
    const char *address;

    address = account_manager_get_address();
    if (address == NULL || address[0] == '\0') {
        snprintf(text, 24, "No wallet initialized");
        return false;
    }

    size_t len = strlen(address);
    if (len < 10 || strcmp(address, "No wallet initialized") == 0) {
        snprintf(text, 24, "%s", address);
        return false;
    }

    snprintf(text, 24, "%c%c%c%c%c%c...%c%c%c%c",
             address[0], address[1], address[2],
             address[3], address[4], address[5],
             address[len - 4], address[len - 3],
             address[len - 2], address[len - 1]);
    return true;
}

void dashboard_destroy(void)
{
}

void dashboard_refresh_address(void)
{
    char wallet_address_text[24];
    bool has_address;

    has_address = dashboard_short_address(wallet_address_text);

    if (s_dashboard_addr_text != NULL) {
        lv_label_set_text(s_dashboard_addr_text, wallet_address_text);
    }
    if (s_dashboard_network_text != NULL) {
        if (has_address) {
            lv_label_set_text(s_dashboard_network_text, account_manager_get_network_name());
            lv_obj_clear_flag(s_dashboard_network_text, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_label_set_text(s_dashboard_network_text, "");
            lv_obj_add_flag(s_dashboard_network_text, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

/* ============================================================
 * Helper: create a card background
 * ============================================================ */
static lv_obj_t *create_card(lv_obj_t *parent, int x, int y, int w, int h)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_size(card, w, h);
    lv_obj_set_pos(card, x, y);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(card, CARD_RADIUS, 0);
    lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_pad_all(card, CARD_PAD, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    return card;
}

/* ============================================================
 * Draw simple line graph
 * ============================================================ */
static void draw_graph(lv_obj_t *parent, int x, int y, int w, int h)
{
    lv_obj_t *graph = lv_obj_create(parent);
    lv_obj_set_size(graph, w, h);
    lv_obj_set_pos(graph, x, y);
    lv_obj_set_style_bg_color(graph, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(graph, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(graph, CARD_RADIUS, 0);
    lv_obj_set_style_border_color(graph, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(graph, 1, 0);
    lv_obj_set_style_pad_all(graph, 10, 0);
    lv_obj_clear_flag(graph, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *label = lv_label_create(graph);
    lv_label_set_text(label, "24H GRAPH");
    lv_obj_set_style_text_color(label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_align(label, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *canvas_bg = lv_obj_create(graph);
    lv_obj_set_size(canvas_bg, w - 24, h - 40);
    lv_obj_align(canvas_bg, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(canvas_bg, lv_color_hex(0x141414), 0);
    lv_obj_set_style_bg_opa(canvas_bg, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(canvas_bg, 6, 0);
    lv_obj_set_style_border_width(canvas_bg, 0, 0);
    lv_obj_set_style_pad_all(canvas_bg, 0, 0);
    lv_obj_clear_flag(canvas_bg, LV_OBJ_FLAG_SCROLLABLE);

    static lv_point_t points[] = {
        {0, 40}, {20, 35}, {40, 38}, {60, 30},
        {80, 32}, {100, 25}, {120, 22}, {140, 28},
        {160, 18}, {180, 20}, {200, 12}, {220, 15}
    };

    lv_obj_t *line = lv_line_create(canvas_bg);
    lv_line_set_points(line, points, 12);
    lv_obj_set_style_line_color(line, COLOR_BITCOIN, 0);
    lv_obj_set_style_line_width(line, 2, 0);
    lv_obj_set_style_line_rounded(line, true, 0);
    lv_obj_align(line, LV_ALIGN_BOTTOM_LEFT, 4, -4);
}

/* ============================================================
 * Nav click callback — navigate to Assets Screen
 * ============================================================ */
static void nav_assets_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[NAV] ASSETS tapped, loading assets screen");
    assets_screen_create();
}

/* ============================================================
 * Nav click callback — navigate to History Screen
 * ============================================================ */
static void nav_history_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[NAV] HISTORY tapped, loading history screen");
    history_screen_create();
}

/* ============================================================
 * Action click callback — navigate to Send Screen
 * ============================================================ */
static void nav_send_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    send_screen_create();
}

static void nav_receive_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    receive_screen_create();
}

static void nav_settings_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    settings_screen_create();
}

static void edit_wallet_name_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    edit_wallet_name_screen_create();
}

static void select_account_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    select_account_modal_create();
}

static void close_lock_modal_cb(lv_event_t *e)
{
    lv_obj_t *overlay = (lv_obj_t *)lv_event_get_user_data(e);
    if (overlay) {
        lv_obj_del(overlay);
    }
}

static void confirm_lock_cb(lv_event_t *e)
{
    lv_obj_t *overlay = (lv_obj_t *)lv_event_get_user_data(e);
    if (overlay) {
        lv_obj_del(overlay);
    }
    auto_lock_request_lock();
}

static void lock_icon_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);

    lv_obj_t *overlay = lv_obj_create(lv_scr_act());
    lv_obj_set_size(overlay, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(overlay, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(overlay, LV_OPA_70, 0);
    lv_obj_set_style_border_width(overlay, 0, 0);
    lv_obj_set_style_pad_all(overlay, 0, 0);
    lv_obj_clear_flag(overlay, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *modal = lv_obj_create(overlay);
    lv_obj_set_size(modal, 300, 160);
    lv_obj_center(modal);
    lv_obj_set_style_bg_color(modal, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(modal, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(modal, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(modal, 1, 0);
    lv_obj_set_style_radius(modal, 12, 0);
    lv_obj_set_style_pad_all(modal, 16, 0);
    lv_obj_clear_flag(modal, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(modal);
    lv_label_set_text(title, "Lock Wallet?");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 6);

    lv_obj_t *cancel = lv_btn_create(modal);
    lv_obj_set_size(cancel, 110, 44);
    lv_obj_align(cancel, LV_ALIGN_BOTTOM_LEFT, 10, -8);
    lv_obj_set_style_bg_color(cancel, lv_color_hex(0x2A2A2A), 0);
    lv_obj_add_event_cb(cancel, close_lock_modal_cb, LV_EVENT_CLICKED, overlay);
    lv_obj_t *cancel_text = lv_label_create(cancel);
    lv_label_set_text(cancel_text, "Cancel");
    lv_obj_center(cancel_text);

    lv_obj_t *lock = lv_btn_create(modal);
    lv_obj_set_size(lock, 110, 44);
    lv_obj_align(lock, LV_ALIGN_BOTTOM_RIGHT, -10, -8);
    lv_obj_set_style_bg_color(lock, COLOR_BITCOIN, 0);
    lv_obj_add_event_cb(lock, confirm_lock_cb, LV_EVENT_CLICKED, overlay);
    lv_obj_t *lock_text = lv_label_create(lock);
    lv_label_set_text(lock_text, "Lock");
    lv_obj_center(lock_text);
}

/* ============================================================
 * Dashboard screen creation
 * ============================================================ */
void dashboard_create(void)
{
    char wallet_address_text[24];
    bool has_address;

    ESP_LOGI(TAG, "[DASHBOARD] Creating dashboard (HW1 Rev)");
    account_manager_load();
    has_address = dashboard_short_address(wallet_address_text);
    wallet_profile_load();
    asset_cache_load();

    /* --- Screen --- */
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    /* --- Dashboard root: centered 768px container --- */
    lv_obj_t *main = lv_obj_create(scr);
    lv_obj_set_size(main, WALLET_CARD_W, SCREEN_H);
    make_transparent(main);
    lv_obj_set_pos(main, MARGIN_X, 0);

    /* ============================================================
     * HEADER (LOCKED)
     * ============================================================ */
    lv_obj_t *header_title = lv_label_create(scr);
    lv_label_set_text(header_title, "Cold Wallet S3");
    lv_obj_set_style_text_color(header_title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(header_title, HEADER_FONT, 0);
    lv_obj_set_pos(header_title, MARGIN_X, HEADER_Y);

    lv_obj_t *battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, HEADER_FONT, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, HEADER_Y);

    lv_obj_t *lock_btn = lv_obj_create(scr);
    lv_obj_set_size(lock_btn, 34, 30);
    lv_obj_align(lock_btn, LV_ALIGN_TOP_RIGHT, -82, 6);
    make_transparent(lock_btn);
    lv_obj_add_flag(lock_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(lock_btn, lock_icon_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *lock_icon = lv_label_create(lock_btn);
    lv_label_set_text(lock_icon, auto_lock_get_status_symbol());
    lv_obj_set_style_text_color(lock_icon, COLOR_GREEN, 0);
    lv_obj_set_style_text_font(lock_icon, &lv_font_montserrat_20, 0);
    lv_obj_center(lock_icon);

    /* ============================================================
     * WALLET CARD — HW1 Rev: ring 64, contrast bg
     * ============================================================ */
    lv_obj_t *wallet_card = create_card(main, 0, WALLET_CARD_Y,
                                         WALLET_CARD_W, WALLET_CARD_H);

    /* BTC Logo with orange ring — HW1 Rev: 64px ring */
    lv_obj_t *ring = lv_obj_create(wallet_card);
    lv_obj_set_size(ring, BTC_RING_SIZE, BTC_RING_SIZE);
    lv_obj_set_style_bg_opa(ring, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(ring, COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(ring, 2, 0);
    lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(ring, 0, 0);
    lv_obj_clear_flag(ring, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(ring, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *logo = lv_img_create(ring);
    lv_img_set_src(logo, &btc_logo_pin);
    /* Scale 22x35 logo to fit 64x64 ring (zoom = 256 * 64/52 ≈ 315) */
    lv_img_set_zoom(logo, 315);
    lv_obj_align(logo, LV_ALIGN_CENTER, 0, 0);

    /* Wallet name — font 20 */
    lv_obj_t *wallet_name_row = lv_obj_create(wallet_card);
    lv_obj_set_size(wallet_name_row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    make_transparent(wallet_name_row);
    lv_obj_set_flex_flow(wallet_name_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(wallet_name_row, LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(wallet_name_row, 6, 0);
    lv_obj_align(wallet_name_row, LV_ALIGN_TOP_LEFT, BTC_RING_SIZE + 14, 10);

    lv_obj_t *wallet_name = lv_label_create(wallet_name_row);
    lv_label_set_text(wallet_name, wallet_profile_get_name());
    lv_obj_set_style_text_color(wallet_name, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(wallet_name, &lv_font_montserrat_20, 0);

    lv_obj_t *edit_name = lv_obj_create(wallet_name_row);
    lv_obj_set_size(edit_name, 18, 18);
    make_transparent(edit_name);
    lv_obj_add_flag(edit_name, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(edit_name, edit_wallet_name_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *edit_icon = lv_label_create(edit_name);
    lv_label_set_text(edit_icon, LV_SYMBOL_EDIT);
    lv_obj_set_style_text_color(edit_icon, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(edit_icon, &lv_font_montserrat_14, 0);
    lv_obj_center(edit_icon);
    lv_obj_add_flag(edit_icon, LV_OBJ_FLAG_EVENT_BUBBLE);

    /* Address row — font 16 */
    lv_obj_t *addr_row = lv_obj_create(wallet_card);
    lv_obj_set_size(addr_row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    make_transparent(addr_row);
    lv_obj_set_flex_flow(addr_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(addr_row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(addr_row, 6, 0);
    lv_obj_align(addr_row, LV_ALIGN_TOP_LEFT, BTC_RING_SIZE + 14, 40);

    lv_obj_t *addr_text = lv_label_create(addr_row);
    s_dashboard_addr_text = addr_text;
    lv_label_set_text(addr_text, wallet_address_text);
    lv_obj_set_style_text_color(addr_text, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(addr_text, &lv_font_montserrat_16, 0);

    if (has_address) {
        lv_obj_t *network_text = lv_label_create(addr_row);
        s_dashboard_network_text = network_text;
        lv_label_set_text(network_text, account_manager_get_network_name());
        lv_obj_set_style_text_color(network_text, COLOR_TEXT_DIM, 0);
        lv_obj_set_style_text_font(network_text, &lv_font_montserrat_14, 0);
    } else {
        s_dashboard_network_text = NULL;
    }

    /* Wallet icon — HW1 Rev: larger (zoom 294) */
    lv_obj_t *wallet_icon = lv_img_create(wallet_card);
    lv_img_set_src(wallet_icon, &icon_wallet);
    lv_img_set_zoom(wallet_icon, 356);
    lv_obj_set_style_img_recolor(wallet_icon, lv_color_hex(0xB0B0B0), 0);
    lv_obj_set_style_img_recolor_opa(wallet_icon, LV_OPA_COVER, 0);
    lv_obj_align(wallet_icon, LV_ALIGN_RIGHT_MID, -12, 0);
    lv_obj_add_flag(wallet_icon, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(wallet_icon, select_account_click_cb, LV_EVENT_CLICKED, NULL);

    /* ============================================================
     * TOTAL ASSET + GRAPH — HW1 Rev: graph wider (315px)
     * ============================================================ */
    int asset_w = WALLET_CARD_W - GRAPH_W - 10;

    lv_obj_t *asset_card = create_card(main, 0, ASSET_ROW_Y,
                                        asset_w, ASSET_ROW_H);

    lv_obj_t *total_label = lv_label_create(asset_card);
    lv_label_set_text(total_label, "TOTAL ASSET");
    lv_obj_set_style_text_color(total_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(total_label, ASSET_LABEL_FONT, 0);
    lv_obj_align(total_label, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *value = lv_label_create(asset_card);
    lv_label_set_text(value, account_manager_get_active() == ACCOUNT_BNB ?
                      asset_cache_get_bnb() : asset_cache_get_btc_native());
    lv_obj_set_style_text_color(value, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(value, ASSET_VALUE_FONT, 0);
    lv_obj_align(value, LV_ALIGN_TOP_LEFT, 0, 22);

    lv_obj_t *change = lv_label_create(asset_card);
    lv_label_set_text(change, account_manager_get_network_name());
    lv_obj_set_style_text_color(change, COLOR_GREEN, 0);
    lv_obj_set_style_text_font(change, ASSET_CHANGE_FONT, 0);
    lv_obj_align(change, LV_ALIGN_TOP_LEFT, 0, 58);

    draw_graph(main, asset_w + 10, ASSET_ROW_Y, GRAPH_W, ASSET_ROW_H);

    /* ============================================================
     * ACTION BUTTONS — HW1 Rev: taller cards, icon rings
     *
     *  ┌──────────┐  ┌──────────┐  ┌──────────┐
     *  │  ╭───╮   │  │  ╭───╮   │  │  ╭───╮   │
     *  │  │ ◉ │   │  │  │ ◉ │   │  │  │ ⚙ │   │
     *  │  ╰───╯   │  │  ╰───╯   │  │  ╰───╯   │
     *  │ Receive   │  │   Send   │  │ Settings  │
     *  └──────────┘  └──────────┘  └──────────┘
     * ============================================================ */
    int total_action_w = 3 * ACTION_CARD_W + 2 * ACTION_GAP;
    int action_start_x = (WALLET_CARD_W - total_action_w) / 2;

    const lv_img_dsc_t *action_icons[3] = { &icon_receive, &icon_send, &icon_settings };
    const char *action_labels[3] = { "Receive", "Send", "Settings" };

    for (int i = 0; i < 3; i++) {
        int card_x = action_start_x + i * (ACTION_CARD_W + ACTION_GAP);

        /* Card container */
        lv_obj_t *card = lv_obj_create(main);
        lv_obj_set_size(card, ACTION_CARD_W, ACTION_CARD_H);
        lv_obj_set_pos(card, card_x, ACTION_Y);
        lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
        lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(card, CARD_RADIUS, 0);
        lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
        lv_obj_set_style_border_width(card, 1, 0);
        lv_obj_set_style_pad_all(card, 0, 0);
        lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);

        /* Circular icon ring — centered in upper area */
        lv_obj_t *iring = lv_obj_create(card);
        lv_obj_set_size(iring, ACTION_RING_SIZE, ACTION_RING_SIZE);
        lv_obj_set_style_bg_opa(iring, LV_OPA_TRANSP, 0);
        lv_obj_set_style_radius(iring, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_pad_all(iring, 0, 0);
        lv_obj_clear_flag(iring, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(iring, LV_OBJ_FLAG_EVENT_BUBBLE);

        if (i <= 1) {
            /* Receive + Send: orange ring */
            lv_obj_set_style_border_color(iring, COLOR_BITCOIN, 0);
            lv_obj_set_style_border_width(iring, 2, 0);
        } else {
            /* Settings: no ring */
            lv_obj_set_style_border_width(iring, 0, 0);
        }
        lv_obj_align(iring, LV_ALIGN_TOP_MID, 0, 10);

        /* Icon inside ring */
        lv_obj_t *icon = lv_img_create(iring);
        lv_img_set_src(icon, action_icons[i]);
        /* Settings icon larger for visual balance */
        lv_img_set_zoom(icon, (i == 2) ? 320 : ACTION_ICON_ZOOM);
        lv_obj_add_flag(icon, LV_OBJ_FLAG_EVENT_BUBBLE);

        if (i <= 1) {
            lv_obj_set_style_img_recolor(icon, COLOR_BITCOIN, 0);
            lv_obj_set_style_img_recolor_opa(icon, LV_OPA_COVER, 0);
        } else {
            lv_obj_set_style_img_recolor(icon, COLOR_ICON_LIGHT, 0);
            lv_obj_set_style_img_recolor_opa(icon, LV_OPA_COVER, 0);
        }
        lv_obj_center(icon);

        /* Label — bottom of card */
        lv_obj_t *lbl = lv_label_create(card);
        lv_label_set_text(lbl, action_labels[i]);
        lv_obj_set_style_text_color(lbl, COLOR_TEXT, 0);
        lv_obj_set_style_text_font(lbl, ACTION_LABEL_FONT, 0);
        lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, -16);
        lv_obj_add_flag(lbl, LV_OBJ_FLAG_EVENT_BUBBLE);

        /* Send card click → navigate to Send screen */
        if (i == 1) {
            lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(card, nav_send_click_cb, LV_EVENT_CLICKED, NULL);
        }
        /* Receive card click → navigate to Receive screen */
        if (i == 0) {
            lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(card, nav_receive_click_cb, LV_EVENT_CLICKED, NULL);
        }
        /* Settings card click → navigate to Settings screen */
        if (i == 2) {
            lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(card, nav_settings_click_cb, LV_EVENT_CLICKED, NULL);
        }
    }

    /* ============================================================
     * BOTTOM NAVIGATION — HW1 Rev: h=80, integrated, no card
     * ============================================================ */
    lv_obj_t *nav_bar = lv_obj_create(main);
    lv_obj_set_size(nav_bar, WALLET_CARD_W, NAV_H);
    lv_obj_set_pos(nav_bar, 0, NAV_Y);
    lv_obj_set_style_bg_color(nav_bar, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(nav_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(nav_bar, 1, 0);
    lv_obj_set_style_border_color(nav_bar, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_side(nav_bar, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_pad_all(nav_bar, 0, 0);
    lv_obj_clear_flag(nav_bar, LV_OBJ_FLAG_SCROLLABLE);

    const char *nav_labels[] = { "HOME", "ASSETS", "HISTORY", "SETTINGS" };
    bool nav_active[] = { true, false, false, false };

    int nav_item_w = WALLET_CARD_W / 4;
    for (int i = 0; i < 4; i++) {
        /* Item container — flex row, centered */
        lv_obj_t *item = lv_obj_create(nav_bar);
        lv_obj_set_size(item, nav_item_w, NAV_H);
        lv_obj_set_pos(item, nav_item_w * i, 0);
        make_transparent(item);
        lv_obj_set_flex_flow(item, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(item, LV_FLEX_ALIGN_CENTER,
                                   LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(item, 8, 0);

        /* Make nav items clickable */
        lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_user_data(item, (void *)(intptr_t)i);

        /* Icon — HOME uses symbol, others use image */
        if (i == 0) {
            lv_obj_t *nicon = lv_label_create(item);
            lv_label_set_text(nicon, LV_SYMBOL_HOME);
            lv_obj_set_style_text_color(nicon, COLOR_BITCOIN, 0);
            lv_obj_set_style_text_font(nicon, &lv_font_montserrat_24, 0);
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

        /* Label */
        lv_obj_t *nlbl = lv_label_create(item);
        lv_label_set_text(nlbl, nav_labels[i]);
        lv_obj_set_style_text_color(nlbl,
            nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
        lv_obj_set_style_text_font(nlbl, NAV_FONT, 0);

        /* Register click for ASSETS nav item */
        if (i == 1) {
            lv_obj_add_event_cb(item, nav_assets_click_cb, LV_EVENT_CLICKED, NULL);
        }
        /* Register click for HISTORY nav item */
        if (i == 2) {
            lv_obj_add_event_cb(item, nav_history_click_cb, LV_EVENT_CLICKED, NULL);
        }
        /* Register click for SETTINGS nav item */
        if (i == 3) {
            lv_obj_add_event_cb(item, nav_settings_click_cb, LV_EVENT_CLICKED, NULL);
        }
    }

    lv_scr_load(scr);

    ESP_LOGI(TAG, "[DASHBOARD] Screen loaded (HW1 Rev)");
}
