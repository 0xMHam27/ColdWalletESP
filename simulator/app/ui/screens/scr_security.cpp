/**
 * @file scr_security.cpp
 * Security Screen — Phase 3.1G
 *
 * Security settings list + Navigation.
 * PIN Lock, Auto Lock, Wipe Protection, Seed Phrase, Show Seed Words.
 * Row clicks: placeholder logs only.
 */

#include "scr_security.h"
#include "scr_dashboard.h"
#include "scr_assets.h"
#include "scr_device.h"
#include "scr_seed_confirm.h"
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

/* ---- Asset paths ---- */
#define ICON_SETTINGS_PATH  "A:app/ui/assets/icons/settings.png"
#define ICON_NAV_ASSETS     "A:app/ui/assets/icons/nav_assets.png"
#define ICON_NAV_DEVICE     "A:app/ui/assets/icons/nav_device.png"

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
#define SECURITY_ROW_H      66
#define DIVIDER_H           1
#define LABEL_X             14
#define ROW_FONT            &lv_font_montserrat_20

/* ---- Row data ---- */
struct security_item_t {
    const char* label;
    const char* value;   /* NULL if no value */
};

static const security_item_t security_items[] = {
    { "PIN Lock",         "Enabled" },
    { "Auto Lock",        "5 min"   },
    { "Wipe Protection",  "Enabled" },
    { "Seed Phrase",      NULL      },
    { "Show Seed Words",  NULL      },
};
static const int SECURITY_ITEM_COUNT = 5;

/* ---- Row template ---- */
static void create_row(lv_obj_t* parent, int y, int inner_w,
                        const security_item_t* item, int index)
{
    /* Row container */
    lv_obj_t* row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, inner_w, SECURITY_ROW_H);
    lv_obj_set_pos(row, 0, y);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);

    /* Click callback */
    lv_obj_add_event_cb(row, [](lv_event_t* e) {
        int idx = (int)(intptr_t)lv_event_get_user_data(e);
        const char* names[] = {
            "PIN LOCK", "AUTO LOCK", "WIPE PROTECTION",
            "SEED PHRASE", "SHOW SEED WORDS"
        };
        if (idx == 3) {
            lv_obj_t* scr = scr_seed_confirm_create();
            lv_scr_load(scr);
            return;
        }
        printf("%s CLICKED\n", names[idx]);
    }, LV_EVENT_CLICKED, (void*)(intptr_t)index);

    /* Label — LEFT_MID */
    lv_obj_t* label = lv_label_create(row);
    lv_label_set_text(label, item->label);
    lv_obj_set_style_text_color(label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(label, ROW_FONT, 0);
    lv_obj_align(label, LV_ALIGN_LEFT_MID, LABEL_X, 0);

    /* Arrow — RIGHT_MID */
    lv_obj_t* arrow = lv_label_create(row);
    lv_label_set_text(arrow, LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_color(arrow, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(arrow, ROW_FONT, 0);
    lv_obj_align(arrow, LV_ALIGN_RIGHT_MID, 0, 0);

    /* Value — RIGHT_MID, left of arrow (if exists) */
    if (item->value) {
        lv_obj_t* val = lv_label_create(row);
        lv_label_set_text(val, item->value);
        lv_obj_set_style_text_color(val, COLOR_BITCOIN, 0);
        lv_obj_set_style_text_font(val, ROW_FONT, 0);
        lv_obj_align(val, LV_ALIGN_RIGHT_MID, -30, 0);
        lv_obj_add_flag(val, LV_OBJ_FLAG_EVENT_BUBBLE);
    }

    /* EVENT_BUBBLE */
    lv_obj_add_flag(label, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_add_flag(arrow, LV_OBJ_FLAG_EVENT_BUBBLE);

    /* Divider after row (except last) */
    if (index < SECURITY_ITEM_COUNT - 1) {
        lv_obj_t* sep = lv_obj_create(parent);
        lv_obj_remove_style_all(sep);
        lv_obj_set_size(sep, inner_w, DIVIDER_H);
        lv_obj_set_pos(sep, 0, y + SECURITY_ROW_H);
        lv_obj_set_style_bg_color(sep, COLOR_ROW_SEP, 0);
        lv_obj_set_style_bg_opa(sep, LV_OPA_COVER, 0);
    }

    printf("ROW[%d] y=%d h=%d\n", index, y, SECURITY_ROW_H);
}

/* ---- Create nav bar (SETTINGS active) — cloned from Send Screen ---- */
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
lv_obj_t* scr_security_create(void)
{
    printf("[SECURITY] Creating security screen...\n");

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
        extern lv_obj_t* scr_settings_create(void);
        lv_obj_t* scr = scr_settings_create();
        lv_scr_load(scr);
    }, LV_EVENT_CLICKED, NULL);

    lv_obj_t* title = lv_label_create(scr);
    lv_label_set_text(title, "SECURITY");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t* battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);

    /* === SECURITY CARD — empty container === */
    int card_w = SCREEN_W - 2 * CARD_MARGIN_X;
    int card_h = (SCREEN_H - NAV_H) - LIST_Y_START - 12;

    lv_obj_t* card = lv_obj_create(scr);
    lv_obj_remove_style_all(card);
    lv_obj_set_size(card, card_w, card_h);
    lv_obj_set_pos(card, CARD_MARGIN_X, LIST_Y_START);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, CARD_RADIUS, 0);
    /* Scroll: vertical only, no scrollbar, no bounce, no momentum */
    lv_obj_set_scroll_dir(card, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(card, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLL_ELASTIC);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLL_MOMENTUM);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLL_CHAIN);

    printf("CARD w=%d h=%d y=%d\n", card_w, card_h, LIST_Y_START);

    /* All 5 rows using same template */
    int inner_w = card_w - 2 * CARD_PAD_X;
    for (int i = 0; i < SECURITY_ITEM_COUNT; i++) {
        int row_y = CARD_PAD_TOP + i * (SECURITY_ROW_H + DIVIDER_H);
        create_row(card, row_y, inner_w, &security_items[i], i);
    }

    /* Bottom Navigation */
    create_nav_bar(scr);

    printf("[SECURITY] Screen created.\n");
    return scr;
}
