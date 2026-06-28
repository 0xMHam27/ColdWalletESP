/**
 * @file scr_assets.cpp
 * Assets Screen — Phase 3.1B-B
 *
 * UI + Navigation logic. Mock data. No blockchain logic.
 */

#include "scr_assets.h"
#include "scr_dashboard.h"
#include <cstdio>
#include <cstdint>

/* ---- Colors ---- */
#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT           lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM       lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN        lv_color_hex(0xF7931A)
#define COLOR_NAV_INACTIVE   lv_color_hex(0x666666)
#define COLOR_BACK_BTN       lv_color_hex(0xB0B0B0)

/* ---- Asset paths ---- */
#define ICON_SETTINGS_PATH  "A:app/ui/assets/icons/settings.png"
#define ICON_NAV_ASSETS     "A:app/ui/assets/icons/nav_assets.png"
#define ICON_NAV_DEVICE     "A:app/ui/assets/icons/nav_device.png"
#define ICON_BTC            "A:app/ui/assets/splash/btc_logo.png"
#define ICON_BNB            "A:app/ui/assets/icons/bnb.png"
#define ICON_USDT           "A:app/ui/assets/icons/usdt.png"
#define ICON_USDC           "A:app/ui/assets/icons/usdc.png"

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

/* ---- Helper ---- */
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

/* ---- Asset data ---- */
struct asset_item_t {
    const char* name;
    const char* ticker;
    const char* amount;
    const char* usd_value;
    const char* icon_path;
    uint16_t zoom;          /* per-icon zoom (source size varies) */
};

static const asset_item_t assets[] = {
    { "Bitcoin",       "BTC",  "1.23456789",  "$29,234.23", ICON_BTC,   85 },
    { "BNB",           "BNB",  "4.56789012",  "$10,234.56", ICON_BNB,  220 },
    { "Tether USD",    "USDT", "7234.56",     "$7,234.56",  ICON_USDT, 220 },
    { "USD Coin",      "USDC", "500.00",      "$500.00",    ICON_USDC, 220 },
};
static const int ASSET_COUNT = 4;

/* ---- Create one asset row ---- */
static lv_obj_t* create_asset_row(lv_obj_t* parent, int y, const asset_item_t* item)
{
    int row_w = SCREEN_W - 2 * MARGIN_X;

    lv_obj_t* row = lv_obj_create(parent);
    lv_obj_set_size(row, row_w, ROW_H);
    lv_obj_set_pos(row, MARGIN_X, y);
    lv_obj_set_style_bg_color(row, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(row, CARD_RADIUS, 0);
    lv_obj_set_style_border_color(row, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(row, 1, 0);
    lv_obj_set_style_pad_all(row, ROW_PAD, 0);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);

    /* Coin icon — all coins: orange circle + white logo */
    lv_obj_t* circle = lv_obj_create(row);
    lv_obj_set_size(circle, ICON_SIZE, ICON_SIZE);
    lv_obj_set_style_bg_color(circle, COLOR_BITCOIN, 0);
    lv_obj_set_style_bg_opa(circle, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(circle, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(circle, 0, 0);
    lv_obj_set_style_pad_all(circle, 0, 0);
    lv_obj_remove_flag(circle, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(circle, LV_ALIGN_LEFT_MID, 0, 0);

    int logo_size = 28;

    lv_obj_t* icon = lv_image_create(circle);
    lv_image_set_src(icon, item->icon_path);
    lv_image_set_scale(icon, item->zoom);
    lv_obj_set_size(icon, logo_size, logo_size);
    lv_obj_center(icon);
    lv_obj_set_style_image_recolor(icon, COLOR_TEXT, 0);
    lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);

    lv_obj_t* name = lv_label_create(row);
    lv_label_set_text(name, item->name);
    lv_obj_set_style_text_color(name, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(name, &lv_font_montserrat_16, 0);
    lv_obj_align(name, LV_ALIGN_TOP_LEFT, ICON_SIZE + 12, 4);

    lv_obj_t* ticker = lv_label_create(row);
    lv_label_set_text(ticker, item->ticker);
    lv_obj_set_style_text_color(ticker, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(ticker, &lv_font_montserrat_14, 0);
    lv_obj_align(ticker, LV_ALIGN_TOP_LEFT, ICON_SIZE + 12, 28);

    lv_obj_t* usd = lv_label_create(row);
    lv_label_set_text(usd, item->usd_value);
    lv_obj_set_style_text_color(usd, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(usd, &lv_font_montserrat_16, 0);
    lv_obj_align(usd, LV_ALIGN_TOP_RIGHT, -24, 4);

    lv_obj_t* amount = lv_label_create(row);
    lv_label_set_text(amount, item->amount);
    lv_obj_set_style_text_color(amount, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(amount, &lv_font_montserrat_14, 0);
    lv_obj_align(amount, LV_ALIGN_TOP_RIGHT, -24, 28);

    lv_obj_t* arrow = lv_label_create(row);
    lv_label_set_text(arrow, LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_color(arrow, COLOR_NAV_INACTIVE, 0);
    lv_obj_set_style_text_font(arrow, &lv_font_montserrat_16, 0);
    lv_obj_align(arrow, LV_ALIGN_RIGHT_MID, 0, 0);

    return row;
}

/* ---- Create nav bar (ASSETS active) ---- */
static void create_nav_bar(lv_obj_t* parent)
{
    int nav_w = SCREEN_W - 2 * MARGIN_X;
    int nav_y = SCREEN_H - NAV_H;

    lv_obj_t* nav_bar = lv_obj_create(parent);
    lv_obj_set_size(nav_bar, nav_w, NAV_H);
    lv_obj_set_pos(nav_bar, MARGIN_X, nav_y);
    lv_obj_set_style_bg_color(nav_bar, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(nav_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(nav_bar, 1, 0);
    lv_obj_set_style_border_color(nav_bar, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_side(nav_bar, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_pad_all(nav_bar, 0, 0);
    lv_obj_remove_flag(nav_bar, LV_OBJ_FLAG_SCROLLABLE);

    const char* nav_labels[] = { "HOME", "ASSETS", "DEVICE", "SETTINGS" };
    bool nav_active[] = { false, true, false, false };

    int nav_item_w = nav_w / 4;
    for (int i = 0; i < 4; i++) {
        lv_obj_t* item = lv_obj_create(nav_bar);
        lv_obj_set_size(item, nav_item_w, NAV_H);
        lv_obj_set_pos(item, nav_item_w * i, 0);
        make_transparent(item);
        lv_obj_set_flex_flow(item, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(item, LV_FLEX_ALIGN_CENTER,
                                   LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(item, 8, 0);

        lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE);

        /* Icon — HOME uses symbol, others use image */
        if (i == 0) {
            lv_obj_t* icon = lv_label_create(item);
            lv_label_set_text(icon, LV_SYMBOL_HOME);
            lv_obj_set_style_text_color(icon,
                nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
            lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, 0);
            /* HOME click → back to dashboard */
            lv_obj_add_event_cb(item, [](lv_event_t* e) {
                printf("[NAV] HOME tapped, returning to dashboard\n");
                lv_obj_t* scr = scr_dashboard_create();
                lv_scr_load(scr);
            }, LV_EVENT_CLICKED, NULL);
        } else {
            const char* nav_img_paths[] = { NULL, ICON_NAV_ASSETS, ICON_NAV_DEVICE, ICON_SETTINGS_PATH };
            lv_obj_t* icon = lv_image_create(item);
            lv_image_set_src(icon, nav_img_paths[i]);
            lv_image_set_scale(icon, 192);
            lv_obj_set_style_image_recolor(icon,
                nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
            lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
        }

        lv_obj_t* lbl = lv_label_create(item);
        lv_label_set_text(lbl, nav_labels[i]);
        lv_obj_set_style_text_color(lbl,
            nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
        lv_obj_set_style_text_font(lbl, NAV_FONT, 0);

        /* DEVICE nav click */
        if (i == 2) {
            lv_obj_add_event_cb(item, [](lv_event_t* e) {
                printf("[NAV] DEVICE tapped\n");
                extern lv_obj_t* scr_device_create(void);
                lv_obj_t* scr = scr_device_create();
                lv_scr_load(scr);
            }, LV_EVENT_CLICKED, NULL);
        }

        /* SETTINGS nav click */
        if (i == 3) {
            lv_obj_add_event_cb(item, [](lv_event_t* e) {
                printf("[NAV] SETTINGS tapped\n");
                extern lv_obj_t* scr_settings_create(void);
                lv_obj_t* scr = scr_settings_create();
                lv_scr_load(scr);
            }, LV_EVENT_CLICKED, NULL);
        }
    }
}

/* ============================================================ */
lv_obj_t* scr_assets_create(void)
{
    printf("[ASSETS] Creating assets screen...\n");

    lv_obj_t* scr = lv_obj_create(nullptr);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    /* Top Bar */
    lv_obj_t* back = lv_label_create(scr);
    lv_label_set_text(back, LV_SYMBOL_LEFT " BACK");
    lv_obj_set_style_text_color(back, COLOR_BACK_BTN, 0);
    lv_obj_set_style_text_font(back, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(back, MARGIN_X, 18);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, [](lv_event_t* e) {
        printf("[BACK] tapped, returning to dashboard\n");
        lv_obj_t* scr = scr_dashboard_create();
        lv_scr_load(scr);
    }, LV_EVENT_CLICKED, NULL);

    lv_obj_t* title = lv_label_create(scr);
    lv_label_set_text(title, "ASSETS");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t* battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);

    /* Asset List */
    int list_y = TOP_BAR_H + 10;
    for (int i = 0; i < ASSET_COUNT; i++) {
        create_asset_row(scr, list_y + i * (ROW_H + 8), &assets[i]);
    }

    /* Bottom Navigation (ASSETS active) */
    create_nav_bar(scr);

    printf("[ASSETS] Screen created.\n");
    return scr;
}
