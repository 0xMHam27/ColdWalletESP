/*
 * device_screen.c — Device Screen (Phase 3.1C-A)
 *
 * Device information list + Navigation.
 * Mock data. No real hardware queries.
 *
 * Layout:
 *   Top Bar:  < BACK | DEVICE | battery
 *   List:     Device information rows
 *   Nav:      HOME | ASSETS | DEVICE (active) | SETTINGS
 */

#include "device_screen.h"
#include "dashboard.h"
#include "assets_screen.h"
#include "nav_assets.h"
#include "nav_device.h"
#include "icon_settings.h"
#include "icon_secure.h"
#include "settings_screen.h"
#include "entropy_test.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include <stdint.h>

static const char *TAG = "device";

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

/* ---- Layout ---- */
#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define ROW_H               48
#define CARD_RADIUS         12
#define NAV_H               80
#define NAV_FONT            &lv_font_montserrat_14
#define LIST_Y_START        (TOP_BAR_H + 16)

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

static void make_scroll_container(lv_obj_t *obj)
{
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_pad_left(obj, 0, 0);
    lv_obj_set_style_pad_right(obj, 0, 0);
    lv_obj_set_style_pad_top(obj, 0, 0);
    lv_obj_set_style_pad_bottom(obj, 0, 0);
    lv_obj_set_scroll_dir(obj, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
}

/* ---- Device info data ---- */
typedef struct {
    const char *label;
    const char *value;
    bool has_shield;
} device_item_t;

static char s_idf_version[24] = "v5.3.x";
static char s_lvgl_version[24] = "v9.x";
static char s_entropy_status[24] = "PENDING";
static char s_entropy_samples[24] = "1024 bytes";
static char s_entropy_bias[24] = "0.00 %";

#if defined(IDF_VER)
#define DEVICE_IDF_VERSION_DETECTED 1
#else
#define DEVICE_IDF_VERSION_DETECTED 0
#endif

#if defined(LVGL_VERSION_MAJOR) && defined(LVGL_VERSION_MINOR) && defined(LVGL_VERSION_PATCH)
#define DEVICE_LVGL_VERSION_DETECTED 1
#else
#define DEVICE_LVGL_VERSION_DETECTED 0
#endif

static device_item_t device_items[] = {
    { "Device Name",   "Cold Wallet S3",     false },
    { "Firmware",      "1.0.0-alpha",        false },
    { "CPU",           "ESP32-S3",           false },
    { "Flash",         "16 MB",              false },
    { "PSRAM",         "8 MB",               false },
    { "Display",       "4.3\" 800x480",      false },
    { "ESP-IDF",       s_idf_version,        false },
    { "LVGL",          s_lvgl_version,       false },
    { "Uptime",        "2d 14h 32m",         false },
    { "Keccak Test",   "PASS " LV_SYMBOL_OK, false },
    { "Entropy Test",  s_entropy_status,     false },
    { "Samples",       s_entropy_samples,    false },
    { "Bias",          s_entropy_bias,       false },
    { "Security",      "Secure",             true  },
};
#define DEVICE_ITEM_COUNT (sizeof(device_items) / sizeof(device_items[0]))

static void init_device_versions(void)
{
#if DEVICE_IDF_VERSION_DETECTED
    snprintf(s_idf_version, sizeof(s_idf_version), "%s", IDF_VER);
#else
    snprintf(s_idf_version, sizeof(s_idf_version), "%s", "v5.3.x");
#endif

#if DEVICE_LVGL_VERSION_DETECTED
    snprintf(s_lvgl_version, sizeof(s_lvgl_version), "v%d.%d.%d",
             LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH);
#else
    snprintf(s_lvgl_version, sizeof(s_lvgl_version), "%s", "v9.x");
#endif
}

static void init_entropy_rows(void)
{
    const entropy_test_result_t *result = entropy_test_get_result();

    if (result->ran) {
        snprintf(s_entropy_status, sizeof(s_entropy_status), "%s %s",
                 result->pass ? "PASS" : "FAIL",
                 result->pass ? LV_SYMBOL_OK : LV_SYMBOL_CLOSE);
        snprintf(s_entropy_samples, sizeof(s_entropy_samples), "%u bytes",
                 (unsigned)result->sample_bytes);
        snprintf(s_entropy_bias, sizeof(s_entropy_bias), "%.2f %%",
                 (double)result->bias_percent);
    } else {
        snprintf(s_entropy_status, sizeof(s_entropy_status), "%s", "PENDING");
        snprintf(s_entropy_samples, sizeof(s_entropy_samples), "%u bytes",
                 (unsigned)ENTROPY_TEST_SAMPLE_BYTES);
        snprintf(s_entropy_bias, sizeof(s_entropy_bias), "%s", "0.00 %");
    }
}

/* ---- Navigation callbacks ---- */
static void nav_home_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[NAV] HOME tapped, returning to dashboard");
    dashboard_create();
}

static void back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[BACK] tapped, returning to dashboard");
    dashboard_create();
}

static void nav_assets_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[NAV] ASSETS tapped");
    assets_screen_create();
}

static void nav_settings_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[NAV] SETTINGS tapped");
    settings_screen_create();
}

/* ---- Create one device info row ---- */
static lv_obj_t *create_device_row(lv_obj_t *parent, int y, const device_item_t *item)
{
    int row_w = SCREEN_W - 2 * MARGIN_X;

    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, row_w, ROW_H);
    lv_obj_set_pos(row, MARGIN_X, y);
    make_transparent(row);

    /* Label (left, white) */
    lv_obj_t *label = lv_label_create(row);
    lv_label_set_text(label, item->label);
    lv_obj_set_style_text_color(label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
    lv_obj_align(label, LV_ALIGN_LEFT_MID, 0, 0);

    /* Value (right, orange) */
    if (item->has_shield) {
        /* "Secure" text + secure.png icon on the right */
        lv_obj_t *value = lv_label_create(row);
        lv_label_set_text(value, item->value);
        lv_obj_set_style_text_color(value, COLOR_BITCOIN, 0);
        lv_obj_set_style_text_font(value, &lv_font_montserrat_16, 0);
        lv_obj_align(value, LV_ALIGN_RIGHT_MID, -48, 0);

        lv_obj_t *icon = lv_img_create(row);
        lv_img_set_src(icon, &icon_secure);
        lv_img_set_zoom(icon, 192);
        lv_obj_set_style_img_recolor(icon, COLOR_BITCOIN, 0);
        lv_obj_set_style_img_recolor_opa(icon, LV_OPA_COVER, 0);
        lv_obj_align(icon, LV_ALIGN_RIGHT_MID, -12, 0);
    } else {
        lv_obj_t *value = lv_label_create(row);
        lv_label_set_text(value, item->value);
        lv_obj_set_style_text_color(value, COLOR_BITCOIN, 0);
        lv_obj_set_style_text_font(value, &lv_font_montserrat_16, 0);
        lv_obj_align(value, LV_ALIGN_RIGHT_MID, -24, 0);
    }

    /* Bottom separator line */
    lv_obj_t *sep = lv_obj_create(parent);
    lv_obj_set_size(sep, row_w, 1);
    lv_obj_set_pos(sep, MARGIN_X, y + ROW_H);
    lv_obj_set_style_bg_color(sep, COLOR_ROW_SEP, 0);
    lv_obj_set_style_bg_opa(sep, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(sep, 0, 0);
    lv_obj_set_style_pad_all(sep, 0, 0);
    lv_obj_clear_flag(sep, LV_OBJ_FLAG_SCROLLABLE);

    return row;
}

/* ---- Create nav bar (DEVICE active) ---- */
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

    const char *nav_labels[] = { "HOME", "ASSETS", "DEVICE", "SETTINGS" };
    bool nav_active[] = { false, false, true, false };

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

        /* Icon — HOME uses symbol, others use image */
        if (i == 0) {
            lv_obj_t *nicon = lv_label_create(item);
            lv_label_set_text(nicon, LV_SYMBOL_HOME);
            lv_obj_set_style_text_color(nicon,
                nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
            lv_obj_set_style_text_font(nicon, &lv_font_montserrat_24, 0);
            lv_obj_add_event_cb(item, nav_home_click_cb, LV_EVENT_CLICKED, NULL);
        } else {
            const lv_img_dsc_t *nav_img[] = { NULL, &nav_assets, &nav_device, &icon_settings };
            lv_obj_t *nicon = lv_img_create(item);
            lv_img_set_src(nicon, nav_img[i]);
            lv_img_set_zoom(nicon, 192);
            lv_obj_set_style_img_recolor(nicon,
                nav_active[i] ? COLOR_BITCOIN : COLOR_NAV_INACTIVE, 0);
            lv_obj_set_style_img_recolor_opa(nicon, LV_OPA_COVER, 0);
        }

        /* ASSETS click */
        if (i == 1) {
            lv_obj_add_event_cb(item, nav_assets_click_cb, LV_EVENT_CLICKED, NULL);
        }

        /* SETTINGS click */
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
 * Device screen creation
 * ============================================================ */
void device_screen_create(void)
{
    ESP_LOGI(TAG, "[DEVICE] Creating device screen");
    init_device_versions();
    init_entropy_rows();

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
    lv_label_set_text(title, "DEVICE INFORMATION");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t *battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);

    /* --- Device Info List --- */
    lv_obj_t *list = lv_obj_create(scr);
    lv_obj_set_size(list, SCREEN_W, SCREEN_H - NAV_H - LIST_Y_START);
    lv_obj_set_pos(list, 0, LIST_Y_START);
    make_scroll_container(list);

    for (int i = 0; i < DEVICE_ITEM_COUNT; i++) {
        create_device_row(list, i * (ROW_H + 1), &device_items[i]);
    }

    /* --- Bottom Navigation (DEVICE active) --- */
    create_nav_bar(scr);

    lv_scr_load(scr);

    ESP_LOGI(TAG, "[DEVICE] Screen loaded");
}
