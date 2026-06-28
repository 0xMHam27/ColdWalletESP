/**
 * @file scr_settings.cpp
 * Settings Screen — Phase 3.1F
 *
 * Settings menu list + Navigation.
 * Security, Display, Device Info, Reset Wallet.
 * Row clicks: placeholder logs only.
 */

#include "scr_settings.h"
#include "scr_dashboard.h"
#include "scr_device.h"
#include "scr_reset_wallet.h"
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
#define COLOR_RED             lv_color_hex(0xFF1744)

/* ---- Asset paths ---- */
#define ICON_SETTINGS_PATH  "A:app/ui/assets/icons/settings.png"
#define ICON_NAV_ASSETS     "A:app/ui/assets/icons/nav_assets.png"
#define ICON_NAV_DEVICE     "A:app/ui/assets/icons/nav_device.png"
#define ICON_SECURE_PATH    "A:app/ui/assets/icons/secure.png"
#define ICON_MONITOR_PATH   "A:app/ui/assets/icons/monitor.png"
#define ICON_TRASH_PATH     "A:app/ui/assets/icons/trash.png"
#define ICON_DEVICE_PATH    "A:app/ui/assets/icons/nav_device.png"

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

/* ---- Settings row data ---- */
struct settings_item_t {
    const char* label;
    const char* icon_path;
    bool is_destructive;
};

static const settings_item_t settings_items[] = {
    { "Security",      ICON_SECURE_PATH,   false },
    { "Display",       ICON_MONITOR_PATH,  false },
    { "Device Info",   ICON_DEVICE_PATH,   false },
    { "Reset Wallet",  ICON_TRASH_PATH,    true  },
};
static const int SETTINGS_ITEM_COUNT = 4;

/* ---- Row template: fixed height, identical layout ---- */
static void create_row(lv_obj_t* parent, int y, int inner_w,
                        const settings_item_t* item, int index)
{
    /* Row container — strip all default styles, force SETTINGS_ROW_H */
    lv_obj_t* row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, inner_w, SETTINGS_ROW_H);
    lv_obj_set_pos(row, 0, y);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);

    /* Click callback */
    lv_obj_add_event_cb(row, [](lv_event_t* e) {
        int idx = (int)(intptr_t)lv_event_get_user_data(e);
        const char* names[] = { "Security", "Display", "Device Info", "Reset Wallet" };
        if (idx == 0) {
            extern lv_obj_t* scr_security_create(void);
            lv_obj_t* scr = scr_security_create();
            lv_scr_load(scr);
            return;
        }
        if (idx == 1) {
            extern lv_obj_t* scr_display_create(void);
            lv_obj_t* scr = scr_display_create();
            lv_scr_load(scr);
            return;
        }
        if (idx == 2) {
            printf("Device Info clicked, opening Device screen\n");
            scr_device_set_back_to_settings(true);
            lv_obj_t* scr = scr_device_create();
            lv_scr_load(scr);
            return;
        }
        if (idx == 3) {
            lv_obj_t* scr = scr_reset_wallet_create();
            lv_scr_load(scr);
            return;
        }
        printf("%s clicked\n", names[idx]);
    }, LV_EVENT_CLICKED, (void*)(intptr_t)index);

    /* Icon — LEFT_MID, x=ICON_X */
    lv_obj_t* icon = lv_image_create(row);
    lv_image_set_src(icon, item->icon_path);
    lv_image_set_scale(icon, ICON_SCALE);
    lv_obj_set_style_image_recolor(icon,
        item->is_destructive ? COLOR_RED : COLOR_TEXT, 0);
    lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
    lv_obj_align(icon, LV_ALIGN_LEFT_MID, ICON_X, 0);

    /* Text — LEFT_MID, x=TEXT_X */
    lv_obj_t* label = lv_label_create(row);
    lv_label_set_text(label, item->label);
    lv_obj_set_style_text_color(label,
        item->is_destructive ? COLOR_RED : COLOR_TEXT, 0);
    lv_obj_set_style_text_font(label, ROW_FONT, 0);
    lv_obj_align(label, LV_ALIGN_LEFT_MID, TEXT_X, 0);

    /* Arrow — RIGHT_MID */
    lv_obj_t* arrow = lv_label_create(row);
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
        lv_obj_t* sep = lv_obj_create(parent);
        lv_obj_remove_style_all(sep);
        lv_obj_set_size(sep, inner_w, DIVIDER_H);
        lv_obj_set_pos(sep, 0, y + SETTINGS_ROW_H);
        lv_obj_set_style_bg_color(sep, COLOR_ROW_SEP, 0);
        lv_obj_set_style_bg_opa(sep, LV_OPA_COVER, 0);
    }

    printf("ROW[%d] y=%d h=%d w=%d\n", index, y, SETTINGS_ROW_H, inner_w);
}

/* ---- Create nav bar (SETTINGS active) ---- */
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
    bool nav_active[] = { false, false, false, true };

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

        /* Click handlers for DEVICE nav */
        if (i == 2) {
            lv_obj_add_event_cb(item, [](lv_event_t* e) {
                printf("[NAV] DEVICE tapped\n");
                extern lv_obj_t* scr_device_create(void);
                lv_obj_t* scr = scr_device_create();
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
lv_obj_t* scr_settings_create(void)
{
    printf("[SETTINGS] Creating settings screen...\n");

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
    lv_label_set_text(title, "SETTINGS");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t* battery = lv_label_create(scr);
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

    lv_obj_t* card = lv_obj_create(scr);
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

    /* Bottom Navigation (SETTINGS active) */
    create_nav_bar(scr);

    printf("[SETTINGS] Screen created.\n");
    return scr;
}
