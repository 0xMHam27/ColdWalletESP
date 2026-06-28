/**
 * @file scr_receive.cpp
 * Receive Screen — Phase 3.1E
 *
 * Displays wallet address + QR code placeholder.
 * Mock data. No real address generation.
 */

#include "scr_receive.h"
#include "scr_dashboard.h"
#include "scr_assets.h"
#include "scr_device.h"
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
#define ICON_QR_PATH        "A:app/ui/assets/icons/qrcode.png"

/* ---- Layout ---- */
#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define NAV_H               80
#define NAV_FONT            &lv_font_montserrat_14
#define ADDR_BOX_W          500
#define ADDR_BOX_H          60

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

/* ---- Create nav bar (HOME active) ---- */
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
    bool nav_active[] = { true, false, false, false };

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

        if (i == 0) {
            lv_obj_t* icon = lv_label_create(item);
            lv_label_set_text(icon, LV_SYMBOL_HOME);
            lv_obj_set_style_text_color(icon,
                nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
            lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, 0);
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

        /* ASSETS nav click */
        if (i == 1) {
            lv_obj_add_event_cb(item, [](lv_event_t* e) {
                printf("[NAV] ASSETS tapped\n");
                lv_obj_t* scr = scr_assets_create();
                lv_scr_load(scr);
            }, LV_EVENT_CLICKED, NULL);
        }

        /* DEVICE nav click */
        if (i == 2) {
            lv_obj_add_event_cb(item, [](lv_event_t* e) {
                printf("[NAV] DEVICE tapped\n");
                lv_obj_t* scr = scr_device_create();
                lv_scr_load(scr);
            }, LV_EVENT_CLICKED, NULL);
        }

        /* SETTINGS nav click */
        if (i == 3) {
            lv_obj_add_event_cb(item, [](lv_event_t* e) {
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
lv_obj_t* scr_receive_create(void)
{
    printf("[RECEIVE] Creating receive screen...\n");

    lv_obj_t* scr = lv_obj_create(nullptr);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    /* ---- Top Bar ---- */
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
    lv_label_set_text(title, "RECEIVE");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t* battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);

    /* ---- "Your Address" title ---- */
    lv_obj_t* addr_title = lv_label_create(scr);
    lv_label_set_text(addr_title, "Your Address");
    lv_obj_set_style_text_color(addr_title, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(addr_title, &lv_font_montserrat_16, 0);
    lv_obj_align(addr_title, LV_ALIGN_TOP_MID, 0, TOP_BAR_H + 16);

    /* ---- Address box ---- */
    int addr_box_y = TOP_BAR_H + 44;
    lv_obj_t* addr_box = lv_obj_create(scr);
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
    lv_obj_remove_flag(addr_box, LV_OBJ_FLAG_SCROLLABLE);

    /* Address text (two lines) */
    lv_obj_t* addr_text = lv_label_create(addr_box);
    lv_label_set_text(addr_text, "MOCK_1A12P1eP5QGefi2DMPT\nfTL5SLmv7DivfNa");
    lv_obj_set_style_text_color(addr_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(addr_text, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(addr_text, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(addr_text, LV_ALIGN_CENTER, 0, 0);

    /* Copy icon (right side of address box) */
    lv_obj_t* copy_icon = lv_label_create(addr_box);
    lv_label_set_text(copy_icon, LV_SYMBOL_COPY);
    lv_obj_set_style_text_color(copy_icon, COLOR_BACK_BTN, 0);
    lv_obj_set_style_text_font(copy_icon, &lv_font_montserrat_20, 0);
    lv_obj_align(copy_icon, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_add_flag(copy_icon, LV_OBJ_FLAG_CLICKABLE);

    /* "Address Copied" toast label (hidden initially) */
    lv_obj_t* toast = lv_label_create(scr);
    lv_label_set_text(toast, "Address Copied");
    lv_obj_set_style_text_color(toast, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(toast, &lv_font_montserrat_16, 0);
    lv_obj_align(toast, LV_ALIGN_TOP_MID, 0, addr_box_y + ADDR_BOX_H + 4);
    lv_obj_add_flag(toast, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(copy_icon, [](lv_event_t* e) {
        lv_obj_t* toast = (lv_obj_t*)lv_event_get_user_data(e);
        printf("[RECEIVE] Copy icon tapped — Address: MOCK_1A12P1eP5QGefi2DMPTfTL5SLmv7DivfNa\n");
        /* Show toast */
        lv_obj_clear_flag(toast, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_opa(toast, LV_OPA_COVER, 0);
        /* Hide after 2000ms via lv_anim */
        static lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, toast);
        lv_anim_set_time(&a, 2000);
        lv_anim_set_values(&a, LV_OPA_COVER, LV_OPA_TRANSP);
        lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
        lv_anim_start(&a);
    }, LV_EVENT_CLICKED, toast);

    /* ---- QR Code container (white, wraps image tightly) ---- */
    int qr_container_y = addr_box_y + ADDR_BOX_H + 24;
    int qr_img_size = 180;   /* actual qrcode.png size */
    int qr_pad = 14;         /* padding per side */
    int qr_box_size = qr_img_size + qr_pad * 2;  /* = 284 */

    lv_obj_t* qr_box = lv_obj_create(scr);
    lv_obj_set_size(qr_box, qr_box_size, qr_box_size);
    lv_obj_align(qr_box, LV_ALIGN_TOP_MID, 0, qr_container_y);
    lv_obj_set_style_bg_color(qr_box, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(qr_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(qr_box, 0, 0);
    lv_obj_set_style_radius(qr_box, 8, 0);
    lv_obj_set_style_pad_all(qr_box, 0, 0);
    lv_obj_remove_flag(qr_box, LV_OBJ_FLAG_SCROLLABLE);

    /* QR image centered inside container, native size */
    lv_obj_t* qr_img = lv_image_create(qr_box);
    lv_image_set_src(qr_img, ICON_QR_PATH);
    lv_obj_center(qr_img);

    /* ---- Bottom Navigation (HOME active) ---- */
    create_nav_bar(scr);

    printf("[RECEIVE] Screen created.\n");
    return scr;
}
