/**
 * @file scr_dashboard.cpp
 * Dashboard Screen — Phase 3.1A-HW1 Rev
 *
 * HW1 Revision:
 *   - BTC logo +10% (ring 64px)
 *   - Wallet icon +15% (scale 294)
 *   - Card contrast: screen #0A0A0A, cards #1E1E1E
 *   - Graph width +10% (315px)
 *   - Action buttons: taller (110px), icon rings, larger icons
 *   - Bottom nav h=80, bigger icons/labels
 *   - Nav integrated (no extra card styling)
 */

#include "scr_dashboard.h"
#include "scr_assets.h"
#include "scr_device.h"
#include "scr_settings.h"
#include "theme/theme_wallet.h"
#include <cstdio>

/* ---- Colors ---- */
#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT           lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM       lv_color_hex(0xA0A0A0)
#define COLOR_GREEN          lv_color_hex(0x22C55E)
#define COLOR_BITCOIN        lv_color_hex(0xF7931A)
#define COLOR_NAV_INACTIVE   lv_color_hex(0x666666)
#define COLOR_ICON_LIGHT     lv_color_hex(0xD0D0D0)

/* ---- Asset paths ---- */
#define BTC_LOGO_PATH       "A:app/ui/assets/splash/btc_logo_pin.png"
#define ICON_WALLET_PATH    "A:app/ui/assets/icons/wallet.png"
#define ICON_RECEIVE_PATH   "A:app/ui/assets/icons/receive.png"
#define ICON_SEND_PATH      "A:app/ui/assets/icons/send.png"
#define ICON_SETTINGS_PATH  "A:app/ui/assets/icons/settings.png"
#define ICON_NAV_ASSETS     "A:app/ui/assets/icons/nav_assets.png"
#define ICON_NAV_DEVICE     "A:app/ui/assets/icons/nav_device.png"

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

/* Action buttons */
#define ACTION_Y            262
#define ACTION_CARD_W       180
#define ACTION_CARD_H       110
#define ACTION_ICON_SCALE   224
#define ACTION_RING_SIZE    52
#define ACTION_LABEL_FONT   &lv_font_montserrat_14
#define ACTION_GAP          20
#define ACTION_BORDER_W     2

/* Bottom nav */
#define NAV_H               80
#define NAV_Y               (SCREEN_H - NAV_H)
#define NAV_ICON_FONT       &lv_font_montserrat_20
#define NAV_FONT            &lv_font_montserrat_14

/* ============================================================ */
static void make_transparent(lv_obj_t* obj)
{
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_pad_left(obj, 0, 0);
    lv_obj_set_style_pad_right(obj, 0, 0);
    lv_obj_set_style_pad_top(obj, 0, 0);
    lv_obj_set_style_pad_bottom(obj, 0, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

static lv_obj_t* create_card(lv_obj_t* parent, int x, int y, int w, int h)
{
    lv_obj_t* card = lv_obj_create(parent);
    lv_obj_set_size(card, w, h);
    lv_obj_set_pos(card, x, y);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(card, CARD_RADIUS, 0);
    lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_pad_all(card, CARD_PAD, 0);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    return card;
}

static void draw_graph(lv_obj_t* parent, int x, int y, int w, int h)
{
    lv_obj_t* graph = lv_obj_create(parent);
    lv_obj_set_size(graph, w, h);
    lv_obj_set_pos(graph, x, y);
    lv_obj_set_style_bg_color(graph, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(graph, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(graph, CARD_RADIUS, 0);
    lv_obj_set_style_border_color(graph, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(graph, 1, 0);
    lv_obj_set_style_pad_all(graph, 10, 0);
    lv_obj_remove_flag(graph, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* label = lv_label_create(graph);
    lv_label_set_text(label, "24H GRAPH");
    lv_obj_set_style_text_color(label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_align(label, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t* canvas_bg = lv_obj_create(graph);
    lv_obj_set_size(canvas_bg, w - 24, h - 40);
    lv_obj_align(canvas_bg, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(canvas_bg, lv_color_hex(0x141414), 0);
    lv_obj_set_style_bg_opa(canvas_bg, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(canvas_bg, 6, 0);
    lv_obj_set_style_border_width(canvas_bg, 0, 0);
    lv_obj_set_style_pad_all(canvas_bg, 0, 0);
    lv_obj_remove_flag(canvas_bg, LV_OBJ_FLAG_SCROLLABLE);

    static lv_point_precise_t points[] = {
        {0, 40}, {20, 35}, {40, 38}, {60, 30},
        {80, 32}, {100, 25}, {120, 22}, {140, 28},
        {160, 18}, {180, 20}, {200, 12}, {220, 15}
    };

    lv_obj_t* line = lv_line_create(canvas_bg);
    lv_line_set_points(line, points, 12);
    lv_obj_set_style_line_color(line, COLOR_BITCOIN, 0);
    lv_obj_set_style_line_width(line, 2, 0);
    lv_obj_set_style_line_rounded(line, true, 0);
    lv_obj_align(line, LV_ALIGN_BOTTOM_LEFT, 4, -4);
}

/* ============================================================ */
lv_obj_t* scr_dashboard_create(void)
{
    printf("[DASHBOARD] Creating dashboard (HW1 Rev)...\n");

    lv_obj_t* scr = lv_obj_create(nullptr);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* main = lv_obj_create(scr);
    lv_obj_set_size(main, WALLET_CARD_W, SCREEN_H);
    make_transparent(main);
    lv_obj_set_pos(main, MARGIN_X, 0);

    /* HEADER (LOCKED) */
    lv_obj_t* header_title = lv_label_create(scr);
    lv_label_set_text(header_title, "Cold Wallet S3");
    lv_obj_set_style_text_color(header_title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(header_title, HEADER_FONT, 0);
    lv_obj_set_pos(header_title, MARGIN_X, HEADER_Y);

    lv_obj_t* battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, HEADER_FONT, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, HEADER_Y);

    /* WALLET CARD */
    lv_obj_t* wallet_card = create_card(main, 0, WALLET_CARD_Y,
                                         WALLET_CARD_W, WALLET_CARD_H);

    lv_obj_t* ring = lv_obj_create(wallet_card);
    lv_obj_set_size(ring, BTC_RING_SIZE, BTC_RING_SIZE);
    lv_obj_set_style_bg_opa(ring, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(ring, COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(ring, 2, 0);
    lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(ring, 0, 0);
    lv_obj_remove_flag(ring, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(ring, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t* logo = lv_image_create(ring);
    lv_image_set_src(logo, BTC_LOGO_PATH);
    lv_image_set_scale(logo, 315);
    lv_obj_align(logo, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t* wallet_name = lv_label_create(wallet_card);
    lv_label_set_text(wallet_name, "My Cold Wallet");
    lv_obj_set_style_text_color(wallet_name, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(wallet_name, &lv_font_montserrat_20, 0);
    lv_obj_align(wallet_name, LV_ALIGN_TOP_LEFT, BTC_RING_SIZE + 14, 10);

    lv_obj_t* addr_row = lv_obj_create(wallet_card);
    lv_obj_set_size(addr_row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    make_transparent(addr_row);
    lv_obj_set_flex_flow(addr_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(addr_row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(addr_row, 6, 0);
    lv_obj_align(addr_row, LV_ALIGN_TOP_LEFT, BTC_RING_SIZE + 14, 40);

    lv_obj_t* addr_text = lv_label_create(addr_row);
    lv_label_set_text(addr_text, "MOCK_1A12P...5QGEfi2DMPT");
    lv_obj_set_style_text_color(addr_text, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(addr_text, &lv_font_montserrat_16, 0);

    lv_obj_t* copy_icon = lv_label_create(addr_row);
    lv_label_set_text(copy_icon, LV_SYMBOL_COPY);
    lv_obj_set_style_text_color(copy_icon, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(copy_icon, &lv_font_montserrat_16, 0);

    lv_obj_t* wallet_icon = lv_image_create(wallet_card);
    lv_image_set_src(wallet_icon, ICON_WALLET_PATH);
    lv_image_set_scale(wallet_icon, 356);
    lv_obj_set_style_image_recolor(wallet_icon, lv_color_hex(0xB0B0B0), 0);
    lv_obj_set_style_image_recolor_opa(wallet_icon, LV_OPA_COVER, 0);
    lv_obj_align(wallet_icon, LV_ALIGN_RIGHT_MID, -12, 0);

    /* TOTAL ASSET + GRAPH */
    int asset_w = WALLET_CARD_W - GRAPH_W - 10;

    lv_obj_t* asset_card = create_card(main, 0, ASSET_ROW_Y, asset_w, ASSET_ROW_H);

    lv_obj_t* total_label = lv_label_create(asset_card);
    lv_label_set_text(total_label, "TOTAL ASSET");
    lv_obj_set_style_text_color(total_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(total_label, ASSET_LABEL_FONT, 0);
    lv_obj_align(total_label, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t* value = lv_label_create(asset_card);
    lv_label_set_text(value, "$47,234.23");
    lv_obj_set_style_text_color(value, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(value, ASSET_VALUE_FONT, 0);
    lv_obj_align(value, LV_ALIGN_TOP_LEFT, 0, 22);

    lv_obj_t* change = lv_label_create(asset_card);
    lv_label_set_text(change, LV_SYMBOL_UP " +2.45% (24h)");
    lv_obj_set_style_text_color(change, COLOR_GREEN, 0);
    lv_obj_set_style_text_font(change, ASSET_CHANGE_FONT, 0);
    lv_obj_align(change, LV_ALIGN_TOP_LEFT, 0, 58);

    draw_graph(main, asset_w + 10, ASSET_ROW_Y, GRAPH_W, ASSET_ROW_H);

    /* ACTION BUTTONS — card-based with icon rings */
    int total_action_w = 3 * ACTION_CARD_W + 2 * ACTION_GAP;
    int action_start_x = (WALLET_CARD_W - total_action_w) / 2;

    const char* action_icons[3] = { ICON_RECEIVE_PATH, ICON_SEND_PATH, ICON_SETTINGS_PATH };
    const char* action_labels[3] = { "Receive", "Send", "Settings" };

    for (int i = 0; i < 3; i++) {
        int card_x = action_start_x + i * (ACTION_CARD_W + ACTION_GAP);

        lv_obj_t* card = lv_obj_create(main);
        lv_obj_set_size(card, ACTION_CARD_W, ACTION_CARD_H);
        lv_obj_set_pos(card, card_x, ACTION_Y);
        lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
        lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(card, CARD_RADIUS, 0);
        lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
        lv_obj_set_style_border_width(card, 1, 0);
        lv_obj_set_style_pad_all(card, 0, 0);
        lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);

        /* Circular icon ring */
        lv_obj_t* iring = lv_obj_create(card);
        lv_obj_set_size(iring, ACTION_RING_SIZE, ACTION_RING_SIZE);
        lv_obj_set_style_bg_opa(iring, LV_OPA_TRANSP, 0);
        lv_obj_set_style_radius(iring, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_pad_all(iring, 0, 0);
        lv_obj_remove_flag(iring, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(iring, LV_OBJ_FLAG_EVENT_BUBBLE);

        if (i <= 1) {
            lv_obj_set_style_border_color(iring, COLOR_BITCOIN, 0);
            lv_obj_set_style_border_width(iring, 2, 0);
        } else {
            /* Settings: no ring */
            lv_obj_set_style_border_width(iring, 0, 0);
        }
        lv_obj_align(iring, LV_ALIGN_TOP_MID, 0, 10);

        lv_obj_t* icon = lv_image_create(iring);
        lv_image_set_src(icon, action_icons[i]);
        /* Settings icon larger for visual balance */
        lv_image_set_scale(icon, (i == 2) ? 320 : ACTION_ICON_SCALE);
        lv_obj_add_flag(icon, LV_OBJ_FLAG_EVENT_BUBBLE);

        if (i <= 1) {
            lv_obj_set_style_image_recolor(icon, COLOR_BITCOIN, 0);
            lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
        } else {
            lv_obj_set_style_image_recolor(icon, COLOR_ICON_LIGHT, 0);
            lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
        }
        lv_obj_center(icon);

        lv_obj_t* lbl = lv_label_create(card);
        lv_label_set_text(lbl, action_labels[i]);
        lv_obj_set_style_text_color(lbl, COLOR_TEXT, 0);
        lv_obj_set_style_text_font(lbl, ACTION_LABEL_FONT, 0);
        lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, -16);
        lv_obj_add_flag(lbl, LV_OBJ_FLAG_EVENT_BUBBLE);

        /* Send card click → navigate to Send screen */
        if (i == 1) {
            lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(card, [](lv_event_t* e) {
                printf("[ACTION] Send card tapped\n");
                extern lv_obj_t* scr_send_create(void);
                lv_obj_t* scr = scr_send_create();
                lv_scr_load(scr);
            }, LV_EVENT_CLICKED, NULL);
        }
        /* Receive card click → navigate to Receive screen */
        if (i == 0) {
            lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(card, [](lv_event_t* e) {
                printf("[ACTION] Receive card tapped\n");
                extern lv_obj_t* scr_receive_create(void);
                lv_obj_t* scr = scr_receive_create();
                lv_scr_load(scr);
            }, LV_EVENT_CLICKED, NULL);
        }
        /* Settings card click → navigate to Settings screen */
        if (i == 2) {
            lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(card, [](lv_event_t* e) {
                printf("[ACTION] Settings card tapped\n");
                lv_obj_t* scr = scr_settings_create();
                lv_scr_load(scr);
            }, LV_EVENT_CLICKED, NULL);
        }
    }

    /* BOTTOM NAVIGATION — integrated, no extra card */
    lv_obj_t* nav_bar = lv_obj_create(main);
    lv_obj_set_size(nav_bar, WALLET_CARD_W, NAV_H);
    lv_obj_set_pos(nav_bar, 0, NAV_Y);
    lv_obj_set_style_bg_color(nav_bar, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(nav_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(nav_bar, 1, 0);
    lv_obj_set_style_border_color(nav_bar, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_side(nav_bar, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_pad_all(nav_bar, 0, 0);
    lv_obj_remove_flag(nav_bar, LV_OBJ_FLAG_SCROLLABLE);

    const char* nav_labels[] = { "HOME", "ASSETS", "DEVICE", "SETTINGS" };
    bool nav_active[] = { true, false, false, false };

    int nav_item_w = WALLET_CARD_W / 4;
    for (int i = 0; i < 4; i++) {
        /* Item container — flex row, centered */
        lv_obj_t* item = lv_obj_create(nav_bar);
        lv_obj_set_size(item, nav_item_w, NAV_H);
        lv_obj_set_pos(item, nav_item_w * i, 0);
        make_transparent(item);
        lv_obj_set_flex_flow(item, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(item, LV_FLEX_ALIGN_CENTER,
                                   LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(item, 8, 0);

        /* Icon — HOME uses symbol, others use image */
        if (i == 0) {
            lv_obj_t* icon = lv_label_create(item);
            lv_label_set_text(icon, LV_SYMBOL_HOME);
            lv_obj_set_style_text_color(icon, COLOR_BITCOIN, 0);
            lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, 0);
        } else {
            const char* nav_img_paths[] = { NULL, ICON_NAV_ASSETS, ICON_NAV_DEVICE, ICON_SETTINGS_PATH };
            lv_obj_t* icon = lv_image_create(item);
            lv_image_set_src(icon, nav_img_paths[i]);
            lv_image_set_scale(icon, 192);
            lv_obj_set_style_image_recolor(icon,
                nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
            lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
        }

        /* Label */
        lv_obj_t* lbl = lv_label_create(item);
        lv_label_set_text(lbl, nav_labels[i]);
        lv_obj_set_style_text_color(lbl,
            nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
        lv_obj_set_style_text_font(lbl, NAV_FONT, 0);

        /* Register click for ASSETS nav item */
        if (i == 1) {
            lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(item, [](lv_event_t* e) {
                printf("[NAV] ASSETS tapped, loading assets screen\n");
                lv_obj_t* scr = scr_assets_create();
                lv_scr_load(scr);
            }, LV_EVENT_CLICKED, NULL);
        }
        /* Register click for DEVICE nav item */
        if (i == 2) {
            lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(item, [](lv_event_t* e) {
                printf("[NAV] DEVICE tapped, loading device screen\n");
                lv_obj_t* scr = scr_device_create();
                lv_scr_load(scr);
            }, LV_EVENT_CLICKED, NULL);
        }
        /* Register click for SETTINGS nav item */
        if (i == 3) {
            lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(item, [](lv_event_t* e) {
                printf("[NAV] SETTINGS tapped, loading settings screen\n");
                lv_obj_t* scr = scr_settings_create();
                lv_scr_load(scr);
            }, LV_EVENT_CLICKED, NULL);
        }
    }

    printf("[DASHBOARD] Screen created (HW1 Rev).\n");
    return scr;
}
