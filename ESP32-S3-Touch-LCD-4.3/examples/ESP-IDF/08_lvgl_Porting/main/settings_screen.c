/*
 * settings_screen.c — Settings Screen (Phase 3.1F)
 *
 * Settings menu list + Navigation.
 * Security, Display, Device Info, Reset Wallet.
 * Row clicks: placeholder logs only.
 */

#include "settings_screen.h"
#include "dashboard.h"
#include "assets_screen.h"
#include "device_screen.h"
#include "history_screen.h"
#include "security_screen.h"
#include "display_screen.h"
#include "reset_wallet_screen.h"
#include "address_book_screen.h"
#include "nav_assets.h"
#include "nav_history.h"
#include "nav_device.h"
#include "icon_settings.h"
#include "icon_secure.h"
#include "icon_monitor.h"
#include "icon_trash.h"
#include "esp_log.h"
#include <stdio.h>
#include <stdint.h>

static const char *TAG = "settings";

/* ---- Colors ---- */
#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT           lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM       lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN        lv_color_hex(0xF7931A)
#define COLOR_NAV_INACTIVE   lv_color_hex(0x666666)
#define COLOR_BACK_BTN       lv_color_hex(0xB0B0B0)
#define COLOR_ROW_SEP        lv_color_hex(0x2A2A2A)
#define COLOR_RED             lv_color_hex(0xFF1744)

/* ---- Layout ---- */
#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define NAV_H               80
#define NAV_FONT            &lv_font_montserrat_14
#define LIST_Y_START        (TOP_BAR_H + 16)

/* ---- Card constants ---- */
#define CARD_MARGIN_X       12
#define CARD_PAD_TOP        16
#define CARD_PAD_BOTTOM     16
#define CARD_PAD_X          14
#define CARD_RADIUS         12

/* ---- Fixed row system ---- */
#define SETTINGS_ROW_H      66
#define DIVIDER_H           1
#define ICON_X              10
#define TEXT_X              54
#define ICON_SCALE          244
#define ROW_FONT            &lv_font_montserrat_20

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

/* ---- Settings row data ---- */
typedef struct {
    const char *label;
    const lv_img_dsc_t *icon;
    bool is_destructive;
} settings_item_t;

static const settings_item_t settings_items[] = {
    { "Security",      &icon_secure,   false },
    { "Address Book",  &icon_settings, false },
    { "Display",       &icon_monitor,  false },
    { "Device Information", &nav_device, false },
    { "Reset Wallet",  &icon_trash,    true  },
};
#define SETTINGS_ITEM_COUNT 5

/* ---- Row click callbacks ---- */
static void security_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    security_screen_create();
}

static void display_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    display_screen_create();
}

static void address_book_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    address_book_screen_create(ADDRESS_BOOK_MODE_MANAGE);
}

static void device_info_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    device_screen_create();
}

static void reset_wallet_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    reset_wallet_screen_create();
}

static lv_event_cb_t row_callbacks[] = {
    security_click_cb,
    address_book_click_cb,
    display_click_cb,
    device_info_click_cb,
    reset_wallet_click_cb,
};

/* ---- Row template: fixed height, identical layout ---- */
static void create_row(lv_obj_t *parent, int y, int inner_w,
                        const settings_item_t *item, int index)
{
    /* Row container — strip all default styles, force SETTINGS_ROW_H */
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, inner_w, SETTINGS_ROW_H);
    lv_obj_set_pos(row, 0, y);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(row, row_callbacks[index], LV_EVENT_CLICKED, NULL);

    /* Icon — LEFT_MID, x=ICON_X */
    lv_obj_t *icon = lv_img_create(row);
    lv_img_set_src(icon, item->icon);
    lv_img_set_zoom(icon, ICON_SCALE);
    lv_obj_set_style_img_recolor(icon,
        item->is_destructive ? COLOR_RED : COLOR_TEXT, 0);
    lv_obj_set_style_img_recolor_opa(icon, LV_OPA_COVER, 0);
    lv_obj_align(icon, LV_ALIGN_LEFT_MID, ICON_X, 0);

    /* Text — LEFT_MID, x=TEXT_X */
    lv_obj_t *label = lv_label_create(row);
    lv_label_set_text(label, item->label);
    lv_obj_set_style_text_color(label,
        item->is_destructive ? COLOR_RED : COLOR_TEXT, 0);
    lv_obj_set_style_text_font(label, ROW_FONT, 0);
    lv_obj_align(label, LV_ALIGN_LEFT_MID, TEXT_X, 0);

    /* Arrow — RIGHT_MID */
    lv_obj_t *arrow = lv_label_create(row);
    lv_label_set_text(arrow, LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_color(arrow, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(arrow, ROW_FONT, 0);
    lv_obj_align(arrow, LV_ALIGN_RIGHT_MID, 0, 0);

    /* EVENT_BUBBLE so row click fires */
    lv_obj_add_flag(icon, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_add_flag(label, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_add_flag(arrow, LV_OBJ_FLAG_EVENT_BUBBLE);

    /* Divider after row (except last) */
    if (index < SETTINGS_ITEM_COUNT - 1) {
        lv_obj_t *sep = lv_obj_create(parent);
        lv_obj_remove_style_all(sep);
        lv_obj_set_size(sep, inner_w, DIVIDER_H);
        lv_obj_set_pos(sep, 0, y + SETTINGS_ROW_H);
        lv_obj_set_style_bg_color(sep, COLOR_ROW_SEP, 0);
        lv_obj_set_style_bg_opa(sep, LV_OPA_COVER, 0);
    }

    printf("ROW[%d] y=%d h=%d w=%d\n", index, y, SETTINGS_ROW_H, inner_w);
}

/* ---- Navigation callbacks ---- */
static void nav_home_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    dashboard_create();
}

static void back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    dashboard_create();
}

static void nav_assets_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    assets_screen_create();
}

static void nav_history_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    history_screen_create();
}

/* ---- Create nav bar (SETTINGS active) ---- */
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
    bool nav_active[] = { false, false, false, true };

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

        if (i == 1) {
            lv_obj_add_event_cb(item, nav_assets_click_cb, LV_EVENT_CLICKED, NULL);
        }
        if (i == 2) {
            lv_obj_add_event_cb(item, nav_history_click_cb, LV_EVENT_CLICKED, NULL);
        }

        lv_obj_t *nlbl = lv_label_create(item);
        lv_label_set_text(nlbl, nav_labels[i]);
        lv_obj_set_style_text_color(nlbl,
            nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
        lv_obj_set_style_text_font(nlbl, NAV_FONT, 0);
    }
}

/* ============================================================
 * Settings screen creation
 * ============================================================ */
void settings_screen_create(void)
{
    ESP_LOGI(TAG, "[SETTINGS] Creating settings screen");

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
    lv_label_set_text(title, "SETTINGS");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t *battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);

    /* === SETTINGS CARD — clean rebuild === */
    int card_w = SCREEN_W - 2 * CARD_MARGIN_X;
    int inner_w = card_w - 2 * CARD_PAD_X;
    int card_h = CARD_PAD_TOP
                 + SETTINGS_ITEM_COUNT * SETTINGS_ROW_H
                 + (SETTINGS_ITEM_COUNT - 1) * DIVIDER_H
                 + CARD_PAD_BOTTOM;

    lv_obj_t *card = lv_obj_create(scr);
    lv_obj_remove_style_all(card);
    lv_obj_set_size(card, card_w, card_h);
    lv_obj_set_pos(card, CARD_MARGIN_X, LIST_Y_START);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, CARD_RADIUS, 0);

    /* Rows inside card */
    for (int i = 0; i < SETTINGS_ITEM_COUNT; i++) {
        int row_y = CARD_PAD_TOP + i * (SETTINGS_ROW_H + DIVIDER_H);
        create_row(card, row_y, inner_w, &settings_items[i], i);
    }

    printf("CARD h=%d w=%d inner_w=%d\n", card_h, card_w, inner_w);

    /* --- Bottom Navigation (SETTINGS active) --- */
    create_nav_bar(scr);

    lv_scr_load(scr);

    ESP_LOGI(TAG, "[SETTINGS] Screen loaded");
}
