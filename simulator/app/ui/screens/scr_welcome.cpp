/**
 * @file scr_welcome.cpp
 * Phase 4B-1 Welcome Screen for empty wallet state.
 */

#include "scr_welcome.h"
#include "scr_mnemonic_loader.h"

#include <cstdio>

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x151515)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_TEXT_MUTED    lv_color_hex(0x666666)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_BUTTON_DARK   lv_color_hex(0x0F0F0F)

#define BTC_LOGO_PATH       "A:app/ui/assets/splash/btc_logo.png"
#define ICON_WALLET_PATH    "A:app/ui/assets/icons/wallet.png"
#define ICON_SECURE_PATH    "A:app/ui/assets/icons/secure.png"

#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define HEADER_Y            14
#define CARD_RADIUS         12

static void make_transparent(lv_obj_t* obj)
{
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

static void make_screen_base(lv_obj_t* scr)
{
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
}

static void add_header(lv_obj_t* scr)
{
    lv_obj_t* brand = lv_obj_create(scr);
    lv_obj_set_size(brand, 210, 32);
    make_transparent(brand);
    lv_obj_set_pos(brand, MARGIN_X, 6);

    lv_obj_t* mini_ring = lv_obj_create(brand);
    lv_obj_set_size(mini_ring, 24, 24);
    lv_obj_set_style_bg_color(mini_ring, COLOR_BITCOIN, 0);
    lv_obj_set_style_bg_opa(mini_ring, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(mini_ring, 0, 0);
    lv_obj_set_style_radius(mini_ring, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(mini_ring, 0, 0);
    lv_obj_align(mini_ring, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t* mini_b = lv_label_create(mini_ring);
    lv_label_set_text(mini_b, "B");
    lv_obj_set_style_text_color(mini_b, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_text_font(mini_b, &lv_font_montserrat_16, 0);
    lv_obj_center(mini_b);

    lv_obj_t* name = lv_label_create(brand);
    lv_label_set_text(name, "ColdWallet");
    lv_obj_set_style_text_color(name, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(name, &lv_font_montserrat_14, 0);
    lv_obj_align(name, LV_ALIGN_LEFT_MID, 34, 0);

    lv_obj_t* suffix = lv_label_create(brand);
    lv_label_set_text(suffix, "ESP");
    lv_obj_set_style_text_color(suffix, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(suffix, &lv_font_montserrat_14, 0);
    lv_obj_align_to(suffix, name, LV_ALIGN_OUT_RIGHT_MID, 0, 0);

    lv_obj_t* battery = lv_label_create(scr);
    lv_label_set_text(battery, "97% " LV_SYMBOL_BATTERY_FULL);
    lv_obj_set_style_text_color(battery, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, HEADER_Y);

    lv_obj_t* line = lv_obj_create(scr);
    lv_obj_set_size(line, SCREEN_W - 2 * MARGIN_X, 1);
    lv_obj_set_pos(line, MARGIN_X, 52);
    lv_obj_set_style_bg_color(line, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(line, 0, 0);
    lv_obj_set_style_pad_all(line, 0, 0);
}

static void add_logo_block(lv_obj_t* scr)
{
    lv_obj_t* logo = lv_image_create(scr);
    lv_image_set_src(logo, BTC_LOGO_PATH);
    lv_image_set_scale(logo, 210);
    lv_obj_set_style_image_recolor(logo, COLOR_BITCOIN, 0);
    lv_obj_set_style_image_recolor_opa(logo, LV_OPA_COVER, 0);
    lv_obj_align(logo, LV_ALIGN_TOP_MID, 0, 74);

    lv_obj_t* title_row = lv_obj_create(scr);
    lv_obj_set_size(title_row, LV_SIZE_CONTENT, 42);
    make_transparent(title_row);
    lv_obj_set_flex_flow(title_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(title_row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(title_row, 0, 0);
    lv_obj_align(title_row, LV_ALIGN_TOP_MID, 0, 160);

    lv_obj_t* title = lv_label_create(title_row);
    lv_label_set_text(title, "ColdWallet");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);

    lv_obj_t* title_suffix = lv_label_create(title_row);
    lv_label_set_text(title_suffix, "ESP");
    lv_obj_set_style_text_color(title_suffix, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(title_suffix, &lv_font_montserrat_28, 0);

    lv_obj_t* subtitle = lv_label_create(scr);
    lv_label_set_text(subtitle, "Offline Hardware Wallet");
    lv_obj_set_style_text_color(subtitle, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(subtitle, &lv_font_montserrat_16, 0);
    lv_obj_align(subtitle, LV_ALIGN_TOP_MID, 0, 202);
}

static void add_status_card(lv_obj_t* scr)
{
    lv_obj_t* card = lv_obj_create(scr);
    lv_obj_set_size(card, 520, 74);
    lv_obj_align(card, LV_ALIGN_TOP_MID, 0, 228);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, CARD_RADIUS, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* icon = lv_image_create(card);
    lv_image_set_src(icon, ICON_SECURE_PATH);
    lv_image_set_scale(icon, 230);
    lv_obj_set_style_image_recolor(icon, COLOR_BITCOIN, 0);
    lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
    lv_obj_align(icon, LV_ALIGN_LEFT_MID, 24, 0);

    lv_obj_t* title = lv_label_create(card);
    lv_label_set_text(title, "No wallet initialized");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 108, 18);

    lv_obj_t* body = lv_label_create(card);
    lv_label_set_text(body, "Create a new wallet or restore an existing one\nto get started.");
    lv_obj_set_style_text_color(body, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(body, &lv_font_montserrat_12, 0);
    lv_obj_align(body, LV_ALIGN_TOP_LEFT, 108, 42);
}

static lv_obj_t* create_action_button(lv_obj_t* parent,
                                      int y,
                                      const char* label,
                                      lv_color_t bg,
                                      int border_w)
{
    lv_obj_t* btn = lv_button_create(parent);
    lv_obj_set_size(btn, 640, 52);
    lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, y);
    lv_obj_set_style_bg_color(btn, bg, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(btn, COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(btn, border_w, 0);
    lv_obj_set_style_radius(btn, 10, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0xCC6500), LV_STATE_PRESSED);

    lv_obj_t* text = lv_label_create(btn);
    lv_label_set_text(text, label);
    lv_obj_set_style_text_color(text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(text, &lv_font_montserrat_20, 0);
    lv_obj_center(text);
    lv_obj_add_flag(text, LV_OBJ_FLAG_EVENT_BUBBLE);

    lv_obj_t* arrow = lv_label_create(btn);
    lv_label_set_text(arrow, LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_color(arrow, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(arrow, &lv_font_montserrat_20, 0);
    lv_obj_align(arrow, LV_ALIGN_RIGHT_MID, -24, 0);
    lv_obj_add_flag(arrow, LV_OBJ_FLAG_EVENT_BUBBLE);

    return btn;
}

static void add_actions(lv_obj_t* scr)
{
    lv_obj_t* create_btn = create_action_button(scr, 314, "CREATE WALLET", COLOR_BITCOIN, 0);

    lv_obj_t* wallet_icon = lv_image_create(create_btn);
    lv_image_set_src(wallet_icon, ICON_WALLET_PATH);
    lv_image_set_scale(wallet_icon, 210);
    lv_obj_set_style_image_recolor(wallet_icon, COLOR_TEXT, 0);
    lv_obj_set_style_image_recolor_opa(wallet_icon, LV_OPA_COVER, 0);
    lv_obj_align(wallet_icon, LV_ALIGN_LEFT_MID, 40, 0);
    lv_obj_add_flag(wallet_icon, LV_OBJ_FLAG_EVENT_BUBBLE);

    lv_obj_add_event_cb(create_btn, [](lv_event_t*) {
        printf("[WELCOME] Create wallet -> mnemonic loader\n");
        lv_obj_t* loader = scr_mnemonic_loader_create();
        lv_scr_load(loader);
    }, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* restore_btn = create_action_button(scr, 374, "RESTORE WALLET", COLOR_BUTTON_DARK, 1);

    lv_obj_t* restore_icon = lv_label_create(restore_btn);
    lv_label_set_text(restore_icon, LV_SYMBOL_REFRESH);
    lv_obj_set_style_text_color(restore_icon, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(restore_icon, &lv_font_montserrat_28, 0);
    lv_obj_align(restore_icon, LV_ALIGN_LEFT_MID, 44, 0);
    lv_obj_add_flag(restore_icon, LV_OBJ_FLAG_EVENT_BUBBLE);

    lv_obj_add_event_cb(restore_btn, [](lv_event_t*) {
        printf("[WELCOME] Restore wallet placeholder\n");
        lv_obj_t* box = lv_msgbox_create(nullptr);
        lv_msgbox_add_title(box, "Restore Wallet");
        lv_msgbox_add_text(box, "Coming Soon");
        lv_msgbox_add_close_button(box);
        lv_obj_center(box);
    }, LV_EVENT_CLICKED, nullptr);
}

static void add_footer(lv_obj_t* scr)
{
    lv_obj_t* line_left = lv_obj_create(scr);
    lv_obj_set_size(line_left, 280, 1);
    lv_obj_set_pos(line_left, 52, 438);
    lv_obj_set_style_bg_color(line_left, lv_color_hex(0x3A2100), 0);
    lv_obj_set_style_bg_opa(line_left, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(line_left, 0, 0);

    lv_obj_t* line_right = lv_obj_create(scr);
    lv_obj_set_size(line_right, 280, 1);
    lv_obj_set_pos(line_right, 468, 438);
    lv_obj_set_style_bg_color(line_right, lv_color_hex(0x3A2100), 0);
    lv_obj_set_style_bg_opa(line_right, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(line_right, 0, 0);

    lv_obj_t* check = lv_label_create(scr);
    lv_label_set_text(check, LV_SYMBOL_OK);
    lv_obj_set_style_text_color(check, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(check, &lv_font_montserrat_20, 0);
    lv_obj_align(check, LV_ALIGN_TOP_MID, 0, 427);

    lv_obj_t* offline = lv_label_create(scr);
    lv_label_set_text(offline, "100% OFFLINE  *  NO INTERNET  *  YOUR KEYS, YOUR COINS");
    lv_obj_set_style_text_color(offline, COLOR_TEXT_MUTED, 0);
    lv_obj_set_style_text_font(offline, &lv_font_montserrat_12, 0);
    lv_obj_align(offline, LV_ALIGN_TOP_MID, 0, 448);

    lv_obj_t* version = lv_label_create(scr);
    lv_label_set_text(version, "v0.1.0-alpha");
    lv_obj_set_style_text_color(version, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(version, &lv_font_montserrat_12, 0);
    lv_obj_align(version, LV_ALIGN_TOP_MID, 0, 464);
}

lv_obj_t* scr_welcome_create(void)
{
    printf("[WELCOME] Creating welcome screen\n");

    lv_obj_t* scr = lv_obj_create(nullptr);
    make_screen_base(scr);
    add_header(scr);
    add_logo_block(scr);
    add_status_card(scr);
    add_actions(scr);
    add_footer(scr);

    return scr;
}

lv_obj_t* welcome_screen_create(void)
{
    return scr_welcome_create();
}
