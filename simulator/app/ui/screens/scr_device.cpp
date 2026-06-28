/**
 * @file scr_device.cpp
 * Device Screen — Phase 3.1C-A
 *
 * Device information list + Navigation.
 * Mock data. No real hardware queries.
 */

#include "scr_device.h"
#include "scr_dashboard.h"
#include "scr_settings.h"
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
#define COLOR_ROW_SEP        lv_color_hex(0x2A2A2A)

/* ---- Asset paths ---- */
#define ICON_SETTINGS_PATH  "A:app/ui/assets/icons/settings.png"
#define ICON_NAV_ASSETS     "A:app/ui/assets/icons/nav_assets.png"
#define ICON_NAV_DEVICE     "A:app/ui/assets/icons/nav_device.png"
#define ICON_SECURE_PATH    "A:app/ui/assets/icons/secure.png"

/* ---- Layout ---- */
#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define ROW_H               48
#define ROW_PAD_LR          16
#define CARD_RADIUS         12
#define NAV_H               80
#define NAV_FONT            &lv_font_montserrat_14
#define LIST_Y_START        (TOP_BAR_H + 16)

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

/* ---- Device info data ---- */
struct device_item_t {
    const char* label;
    const char* value;
    bool has_shield;
};

static const device_item_t device_items[] = {
    { "Device Name",  "Cold Wallet S3",     false },
    { "Firmware",     "1.0.0 (SIM)",        false },
    { "CPU",          "ESP32-S3",           false },
    { "Storage",      "16MB Flash",         false },
    { "Screen",       "4.3\" 800x480",      false },
    { "Uptime",       "2d 14h 32m",         false },
    { "Status",       "Secure",             true  },
};
static const int DEVICE_ITEM_COUNT = 7;
static bool s_back_to_settings = false;

void scr_device_set_back_to_settings(bool enabled)
{
    s_back_to_settings = enabled;
}

/* ---- Create one device info row ---- */
static lv_obj_t* create_device_row(lv_obj_t* parent, int y, const device_item_t* item)
{
    int row_w = SCREEN_W - 2 * MARGIN_X;

    lv_obj_t* row = lv_obj_create(parent);
    lv_obj_set_size(row, row_w, ROW_H);
    lv_obj_set_pos(row, MARGIN_X, y);
    make_transparent(row);

    /* Label (left, white) */
    lv_obj_t* label = lv_label_create(row);
    lv_label_set_text(label, item->label);
    lv_obj_set_style_text_color(label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
    lv_obj_align(label, LV_ALIGN_LEFT_MID, 0, 0);

    /* Value (right, orange) */
    if (item->has_shield) {
        /* "Secure" text + secure.png icon on the right */
        lv_obj_t* value = lv_label_create(row);
        lv_label_set_text(value, item->value);
        lv_obj_set_style_text_color(value, COLOR_BITCOIN, 0);
        lv_obj_set_style_text_font(value, &lv_font_montserrat_16, 0);
        lv_obj_align(value, LV_ALIGN_RIGHT_MID, -48, 0);

        lv_obj_t* icon = lv_image_create(row);
        lv_image_set_src(icon, ICON_SECURE_PATH);
        lv_image_set_scale(icon, 192);
        lv_obj_set_style_image_recolor(icon, COLOR_BITCOIN, 0);
        lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
        lv_obj_align(icon, LV_ALIGN_RIGHT_MID, -12, 0);
    } else {
        lv_obj_t* value = lv_label_create(row);
        lv_label_set_text(value, item->value);
        lv_obj_set_style_text_color(value, COLOR_BITCOIN, 0);
        lv_obj_set_style_text_font(value, &lv_font_montserrat_16, 0);
        lv_obj_align(value, LV_ALIGN_RIGHT_MID, -24, 0);
    }

    /* Bottom separator line */
    lv_obj_t* sep = lv_obj_create(parent);
    lv_obj_set_size(sep, row_w, 1);
    lv_obj_set_pos(sep, MARGIN_X, y + ROW_H);
    lv_obj_set_style_bg_color(sep, COLOR_ROW_SEP, 0);
    lv_obj_set_style_bg_opa(sep, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(sep, 0, 0);
    lv_obj_set_style_pad_all(sep, 0, 0);
    lv_obj_remove_flag(sep, LV_OBJ_FLAG_SCROLLABLE);

    return row;
}

/* ---- Create nav bar (DEVICE active) ---- */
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
    bool nav_active[] = { false, false, true, false };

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

        /* Click handlers for ASSETS nav */
        if (i == 1) {
            lv_obj_add_event_cb(item, [](lv_event_t* e) {
                printf("[NAV] ASSETS tapped\n");
                extern lv_obj_t* scr_assets_create(void);
                lv_obj_t* scr = scr_assets_create();
                lv_scr_load(scr);
            }, LV_EVENT_CLICKED, NULL);
        }

        /* Click handler for SETTINGS nav */
        if (i == 3) {
            lv_obj_add_event_cb(item, [](lv_event_t* e) {
                printf("[NAV] SETTINGS tapped\n");
                extern lv_obj_t* scr_settings_create(void);
                lv_obj_t* scr = scr_settings_create();
                lv_scr_load(scr);
            }, LV_EVENT_CLICKED, NULL);
        }

        lv_obj_t* lbl = lv_label_create(item);
        lv_label_set_text(lbl, nav_labels[i]);
        lv_obj_set_style_text_color(lbl,
            nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
        lv_obj_set_style_text_font(lbl, NAV_FONT, 0);
    }
}

/* ============================================================ */
lv_obj_t* scr_device_create(void)
{
    printf("[DEVICE] Creating device screen...\n");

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
        bool back_to_settings = s_back_to_settings;
        s_back_to_settings = false;

        printf("[BACK] tapped, returning to %s\n",
               back_to_settings ? "settings" : "dashboard");

        lv_obj_t* scr = back_to_settings
            ? scr_settings_create()
            : scr_dashboard_create();
        lv_scr_load(scr);
    }, LV_EVENT_CLICKED, NULL);

    lv_obj_t* title = lv_label_create(scr);
    lv_label_set_text(title, "DEVICE");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t* battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);

    /* Device Info List */
    for (int i = 0; i < DEVICE_ITEM_COUNT; i++) {
        create_device_row(scr, LIST_Y_START + i * (ROW_H + 1), &device_items[i]);
    }

    /* Bottom Navigation (DEVICE active) */
    create_nav_bar(scr);

    printf("[DEVICE] Screen created.\n");
    return scr;
}
