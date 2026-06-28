/*
 * reset_wallet_screen.c - Reset Wallet screen.
 */

#include "reset_wallet_screen.h"
#include "pin.h"
#include "dashboard.h"
#include "assets_screen.h"
#include "device_screen.h"
#include "history_screen.h"
#include "settings_screen.h"
#include "wallet/wallet_state.h"
#include "wallet/seed_storage.h"
#include "nav_assets.h"
#include "nav_history.h"
#include "icon_settings.h"
#include "icon_trash.h"
#include "esp_system.h"
#include "esp_log.h"

static const char *TAG = "reset_wallet";

/* ---- Colors ---- */
#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_WARN_RED      lv_color_hex(0xFF3B30)
#define COLOR_NAV_INACTIVE  lv_color_hex(0x666666)
#define COLOR_BACK_BTN      lv_color_hex(0xB0B0B0)
#define COLOR_RED           lv_color_hex(0xD71920)
#define COLOR_RED_DARK      lv_color_hex(0xA90F16)
#define COLOR_MODAL_BG      lv_color_hex(0x141414)

/* ---- Layout ---- */
#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define NAV_H               80
#define NAV_FONT            &lv_font_montserrat_14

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

static void nav_home_click_cb(lv_event_t *e)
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

static void nav_settings_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    settings_screen_create();
}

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

static void cancel_click_cb(lv_event_t *e)
{
    lv_obj_t *overlay = (lv_obj_t *)lv_event_get_user_data(e);
    lv_obj_del(overlay);
}

static void erase_click_cb(lv_event_t *e)
{
    lv_obj_t *overlay = (lv_obj_t *)lv_event_get_user_data(e);
    lv_obj_del(overlay);
    seed_erase_encrypted_mnemonic();
    wallet_state_set(WALLET_STATE_EMPTY);
    wallet_state_erase();
    pin_clear_hash();
    pin_clear_retry_state();
    esp_restart();
}

static void show_confirm_dialog(lv_obj_t *parent)
{
    lv_obj_t *overlay = lv_obj_create(parent);
    lv_obj_remove_style_all(overlay);
    lv_obj_set_size(overlay, SCREEN_W, SCREEN_H);
    lv_obj_set_pos(overlay, 0, 0);
    lv_obj_set_style_bg_color(overlay, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(overlay, LV_OPA_70, 0);
    lv_obj_add_flag(overlay, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *dialog = lv_obj_create(overlay);
    lv_obj_remove_style_all(dialog);
    lv_obj_set_size(dialog, 430, 210);
    lv_obj_center(dialog);
    lv_obj_set_style_bg_color(dialog, COLOR_MODAL_BG, 0);
    lv_obj_set_style_bg_opa(dialog, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(dialog, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(dialog, 1, 0);
    lv_obj_set_style_radius(dialog, 10, 0);
    lv_obj_set_style_pad_all(dialog, 20, 0);

    lv_obj_t *title = lv_label_create(dialog);
    lv_label_set_text(title, "Confirm Reset");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 0);

    lv_obj_t *modal_icon = lv_img_create(dialog);
    lv_img_set_src(modal_icon, &icon_trash);
    lv_img_set_zoom(modal_icon, 224);
    lv_obj_set_style_img_recolor(modal_icon, COLOR_RED, 0);
    lv_obj_set_style_img_recolor_opa(modal_icon, LV_OPA_COVER, 0);
    lv_obj_align(modal_icon, LV_ALIGN_TOP_MID, 0, 38);

    lv_obj_t *text = lv_label_create(dialog);
    lv_label_set_text(text, "Are you sure you want to reset your wallet?");
    lv_obj_set_style_text_color(text, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(text, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_align(text, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(text, 370);
    lv_obj_align(text, LV_ALIGN_TOP_MID, 0, 82);

    lv_obj_t *cancel = lv_btn_create(dialog);
    lv_obj_set_size(cancel, 150, 44);
    lv_obj_align(cancel, LV_ALIGN_BOTTOM_LEFT, 12, -6);
    lv_obj_set_style_bg_color(cancel, lv_color_hex(0x2A2A2A), 0);
    lv_obj_set_style_bg_opa(cancel, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(cancel, 8, 0);
    lv_obj_add_event_cb(cancel, cancel_click_cb, LV_EVENT_CLICKED, overlay);

    lv_obj_t *cancel_lbl = lv_label_create(cancel);
    lv_label_set_text(cancel_lbl, "CANCEL");
    lv_obj_set_style_text_color(cancel_lbl, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(cancel_lbl, &lv_font_montserrat_16, 0);
    lv_obj_center(cancel_lbl);

    lv_obj_t *erase = lv_btn_create(dialog);
    lv_obj_set_size(erase, 150, 44);
    lv_obj_align(erase, LV_ALIGN_BOTTOM_RIGHT, -12, -6);
    lv_obj_set_style_bg_color(erase, COLOR_RED, 0);
    lv_obj_set_style_bg_grad_color(erase, COLOR_RED_DARK, 0);
    lv_obj_set_style_bg_grad_dir(erase, LV_GRAD_DIR_HOR, 0);
    lv_obj_set_style_bg_opa(erase, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(erase, 8, 0);
    lv_obj_add_event_cb(erase, erase_click_cb, LV_EVENT_CLICKED, overlay);

    lv_obj_t *erase_lbl = lv_label_create(erase);
    lv_label_set_text(erase_lbl, "ERASE");
    lv_obj_set_style_text_color(erase_lbl, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(erase_lbl, &lv_font_montserrat_16, 0);
    lv_obj_center(erase_lbl);
}

static void back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    settings_screen_create();
}

static void reset_click_cb(lv_event_t *e)
{
    lv_obj_t *scr = (lv_obj_t *)lv_event_get_user_data(e);
    show_confirm_dialog(scr);
}

void reset_wallet_screen_create(void)
{
    ESP_LOGI(TAG, "[RESET] Creating reset wallet screen");

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *back = lv_label_create(scr);
    lv_label_set_text(back, LV_SYMBOL_LEFT " BACK");
    lv_obj_set_style_text_color(back, COLOR_BACK_BTN, 0);
    lv_obj_set_style_text_font(back, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(back, MARGIN_X, 18);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, back_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "RESET WALLET");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t *battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);

    lv_obj_t *warning = lv_obj_create(scr);
    lv_obj_remove_style_all(warning);
    lv_obj_set_size(warning, SCREEN_W - 2 * MARGIN_X, 140);
    lv_obj_set_pos(warning, MARGIN_X, 62);
    lv_obj_set_style_bg_color(warning, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(warning, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(warning, COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(warning, 1, 0);
    lv_obj_set_style_radius(warning, 8, 0);
    lv_obj_set_style_pad_all(warning, 0, 0);

    static lv_point_t warning_points[] = {
        { 34, 0 }, { 68, 60 }, { 0, 60 }, { 34, 0 }
    };
    static lv_point_t accent_points[] = {
        { 34, 0 }, { 68, 60 }, { 0, 60 }
    };

    lv_obj_t *warning_glow = lv_line_create(warning);
    lv_line_set_points(warning_glow, warning_points, 4);
    lv_obj_set_style_line_color(warning_glow, COLOR_WARN_RED, 0);
    lv_obj_set_style_line_width(warning_glow, 7, 0);
    lv_obj_set_style_line_opa(warning_glow, LV_OPA_40, 0);
    lv_obj_set_style_line_rounded(warning_glow, true, 0);
    lv_obj_align(warning_glow, LV_ALIGN_LEFT_MID, 27, -30);

    lv_obj_t *warning_triangle = lv_line_create(warning);
    lv_line_set_points(warning_triangle, warning_points, 4);
    lv_obj_set_style_line_color(warning_triangle, COLOR_BITCOIN, 0);
    lv_obj_set_style_line_width(warning_triangle, 4, 0);
    lv_obj_set_style_line_rounded(warning_triangle, true, 0);
    lv_obj_align(warning_triangle, LV_ALIGN_LEFT_MID, 27, -30);

    lv_obj_t *warning_accent = lv_line_create(warning);
    lv_line_set_points(warning_accent, accent_points, 3);
    lv_obj_set_style_line_color(warning_accent, COLOR_WARN_RED, 0);
    lv_obj_set_style_line_width(warning_accent, 4, 0);
    lv_obj_set_style_line_rounded(warning_accent, true, 0);
    lv_obj_align(warning_accent, LV_ALIGN_LEFT_MID, 27, -30);

    lv_obj_t *warn_icon = lv_label_create(warning);
    lv_label_set_text(warn_icon, "!");
    lv_obj_set_style_text_color(warn_icon, COLOR_WARN_RED, 0);
    lv_obj_set_style_text_font(warn_icon, &lv_font_montserrat_28, 0);
    lv_obj_align(warn_icon, LV_ALIGN_LEFT_MID, 58, -2);

    lv_obj_t *info = lv_label_create(warning);
    lv_label_set_text(info, "This will delete all data and wallets\nfrom this device.");
    lv_obj_set_style_text_color(info, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(info, &lv_font_montserrat_16, 0);
    lv_obj_set_width(info, 520);
    lv_obj_align(info, LV_ALIGN_TOP_LEFT, 180, 30);

    lv_obj_t *irreversible = lv_label_create(warning);
    lv_label_set_text(irreversible, "This action cannot be undone.");
    lv_obj_set_style_text_color(irreversible, COLOR_WARN_RED, 0);
    lv_obj_set_style_text_font(irreversible, &lv_font_montserrat_16, 0);
    lv_obj_align(irreversible, LV_ALIGN_TOP_LEFT, 180, 78);

    lv_obj_t *reset = lv_btn_create(scr);
    lv_obj_set_size(reset, SCREEN_W - 2 * MARGIN_X, 56);
    lv_obj_set_pos(reset, MARGIN_X, 224);
    lv_obj_set_style_bg_color(reset, COLOR_RED, 0);
    lv_obj_set_style_bg_grad_color(reset, COLOR_RED_DARK, 0);
    lv_obj_set_style_bg_grad_dir(reset, LV_GRAD_DIR_HOR, 0);
    lv_obj_set_style_bg_opa(reset, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(reset, 8, 0);
    lv_obj_set_style_border_width(reset, 0, 0);
    lv_obj_add_event_cb(reset, reset_click_cb, LV_EVENT_CLICKED, scr);

    lv_obj_t *reset_row = lv_obj_create(reset);
    lv_obj_remove_style_all(reset_row);
    lv_obj_set_size(reset_row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(reset_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(reset_row, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(reset_row, 20, 0);
    lv_obj_center(reset_row);
    lv_obj_add_flag(reset_row, LV_OBJ_FLAG_EVENT_BUBBLE);

    lv_obj_t *trash = lv_img_create(reset_row);
    lv_img_set_src(trash, &icon_trash);
    lv_img_set_zoom(trash, 224);
    lv_obj_set_style_img_recolor(trash, COLOR_TEXT, 0);
    lv_obj_set_style_img_recolor_opa(trash, LV_OPA_COVER, 0);
    lv_obj_add_flag(trash, LV_OBJ_FLAG_EVENT_BUBBLE);

    lv_obj_t *reset_lbl = lv_label_create(reset_row);
    lv_label_set_text(reset_lbl, "RESET WALLET");
    lv_obj_set_style_text_color(reset_lbl, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(reset_lbl, &lv_font_montserrat_20, 0);
    lv_obj_add_flag(reset_lbl, LV_OBJ_FLAG_EVENT_BUBBLE);

    create_nav_bar(scr);

    lv_scr_load(scr);
    ESP_LOGI(TAG, "[RESET] Screen loaded");
}
