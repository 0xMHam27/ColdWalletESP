/**
 * @file scr_send.cpp
 * Send Screen — Phase 3.1D-A (Revised)
 *
 * Send form with address/amount inputs, token selector, network fee, total, review button.
 * Mock data. No transaction logic.
 */

#include "scr_send.h"
#include "scr_dashboard.h"
#include "scr_assets.h"
#include "scr_device.h"
#include <cstdio>
#include <cstdint>
#include <cstring>

/* ---- Colors ---- */
#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT           lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM       lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN        lv_color_hex(0xF7931A)
#define COLOR_NAV_INACTIVE   lv_color_hex(0x666666)
#define COLOR_BACK_BTN       lv_color_hex(0xB0B0B0)
#define COLOR_INPUT_BG       lv_color_hex(0x1E1E1E)
#define COLOR_INPUT_BORDER   lv_color_hex(0x2A2A2A)

/* ---- Asset paths ---- */
#define ICON_SETTINGS_PATH  "A:app/ui/assets/icons/settings.png"
#define ICON_NAV_ASSETS     "A:app/ui/assets/icons/nav_assets.png"
#define ICON_NAV_DEVICE     "A:app/ui/assets/icons/nav_device.png"
#define ICON_SECURESEND     "A:app/ui/assets/icons/securesend.png"
#define ICON_SCANQR         "A:app/ui/assets/icons/scanqr.png"

/* ---- Layout ---- */
#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define NAV_H               80
#define NAV_FONT            &lv_font_montserrat_14
#define FORM_X              100
#define FORM_W              600
#define INPUT_H             44
#define LABEL_GAP           6
#define FIELD_GAP           14
#define ROW_GAP             10

/* ---- Token list ---- */
struct token_info_t {
    const char* symbol;
    const char* name;
};

static const token_info_t TOKENS[] = {
    { "BTC",  "Bitcoin" },
    { "BNB",  "BNB" },
    { "USDT", "Tether USD" },
    { "USDC", "USD Coin" },
};
#define TOKEN_COUNT 4

/* ---- Context ---- */
struct send_ctx_t {
    lv_obj_t* keyboard;
    lv_obj_t* active_ta;
    lv_obj_t* amt_input;
    lv_obj_t* total_value;
    lv_obj_t* fee_value;
    lv_obj_t* token_btn;
    lv_obj_t* token_label;
    lv_obj_t* dropdown;
    int selected_token;
};

static send_ctx_t s_ctx;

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

/* ---- Update total based on amount + token ---- */
static void update_total(void)
{
    const char* amount = lv_textarea_get_text(s_ctx.amt_input);
    const char* token = TOKENS[s_ctx.selected_token].symbol;

    char total_buf[64];
    snprintf(total_buf, sizeof(total_buf), "%s %s", amount, token);
    lv_label_set_text(s_ctx.total_value, total_buf);

    /* Update fee to match token */
    char fee_buf[64];
    if (s_ctx.selected_token == 0) {
        snprintf(fee_buf, sizeof(fee_buf), "0.0001 %s", token);
    } else {
        snprintf(fee_buf, sizeof(fee_buf), "0.0001 %s", token);
    }
    lv_label_set_text(s_ctx.fee_value, fee_buf);
}

/* ---- Keyboard events ---- */
static void keyboard_event_cb(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_READY) {
        printf("[SEND] Keyboard confirmed\n");
        if (s_ctx.keyboard) {
            lv_obj_add_flag(s_ctx.keyboard, LV_OBJ_FLAG_HIDDEN);
        }
        update_total();
    } else if (code == LV_EVENT_CANCEL) {
        printf("[SEND] Keyboard cancelled\n");
        if (s_ctx.keyboard) {
            lv_obj_add_flag(s_ctx.keyboard, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

/* ---- Text area events ---- */
static void ta_event_cb(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t* ta = (lv_obj_t*)lv_event_get_target(e);

    if (code == LV_EVENT_FOCUSED) {
        printf("[SEND] Text area focused\n");
        s_ctx.active_ta = ta;
        if (s_ctx.keyboard == NULL) {
            s_ctx.keyboard = lv_keyboard_create(lv_scr_act());
            lv_obj_set_size(s_ctx.keyboard, SCREEN_W, 200);
            lv_obj_align(s_ctx.keyboard, LV_ALIGN_BOTTOM_MID, 0, -NAV_H);
            lv_obj_set_style_bg_color(s_ctx.keyboard, lv_color_hex(0x2A2A2A), 0);
            lv_obj_set_style_bg_opa(s_ctx.keyboard, LV_OPA_COVER, 0);
            lv_keyboard_set_textarea(s_ctx.keyboard, ta);
            lv_obj_add_event_cb(s_ctx.keyboard, keyboard_event_cb, LV_EVENT_ALL, NULL);
        } else {
            lv_obj_clear_flag(s_ctx.keyboard, LV_OBJ_FLAG_HIDDEN);
            lv_keyboard_set_textarea(s_ctx.keyboard, ta);
        }
    }
}

/* ---- Amount text changed ---- */
static void amt_event_cb(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_VALUE_CHANGED) {
        update_total();
    }
}

/* ---- Token selector click ---- */
static void token_btn_event_cb(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        printf("[SEND] Token selector tapped\n");

        /* Show/hide dropdown */
        if (lv_obj_has_flag(s_ctx.dropdown, LV_OBJ_FLAG_HIDDEN)) {
            lv_obj_clear_flag(s_ctx.dropdown, LV_OBJ_FLAG_HIDDEN);
            lv_obj_move_foreground(s_ctx.dropdown);
        } else {
            lv_obj_add_flag(s_ctx.dropdown, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

/* ---- Token item click ---- */
static void token_item_event_cb(lv_event_t* e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        int idx = (int)(intptr_t)lv_event_get_user_data(e);
        s_ctx.selected_token = idx;
        lv_label_set_text(s_ctx.token_label, TOKENS[idx].symbol);
        lv_obj_add_flag(s_ctx.dropdown, LV_OBJ_FLAG_HIDDEN);
        printf("[SEND] Token selected: %s\n", TOKENS[idx].symbol);
        update_total();
    }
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
lv_obj_t* scr_send_create(void)
{
    printf("[SEND] Creating send screen (revised)...\n");

    /* Reset state */
    memset(&s_ctx, 0, sizeof(s_ctx));
    s_ctx.selected_token = 0;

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
    lv_label_set_text(title, "SEND");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t* battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);

    /* ---- Form area ---- */
    int form_y = TOP_BAR_H + 20;

    /* ---- To Address ---- */
    lv_obj_t* addr_label = lv_label_create(scr);
    lv_label_set_text(addr_label, "To Address");
    lv_obj_set_style_text_color(addr_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(addr_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(addr_label, FORM_X, form_y);

    form_y += LABEL_GAP + 18;

    /* Address input with scanqr icon inside */
    lv_obj_t* addr_input = lv_textarea_create(scr);
    lv_obj_set_size(addr_input, FORM_W, INPUT_H);
    lv_obj_set_pos(addr_input, FORM_X, form_y);
    lv_textarea_set_one_line(addr_input, true);
    lv_textarea_set_text(addr_input, "MOCK_1BoatSLRHtKNngkdXEeobR76b5LETtpyT");
    lv_textarea_set_max_length(addr_input, 64);
    lv_obj_set_style_bg_color(addr_input, COLOR_INPUT_BG, 0);
    lv_obj_set_style_bg_opa(addr_input, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(addr_input, COLOR_INPUT_BORDER, 0);
    lv_obj_set_style_border_width(addr_input, 1, 0);
    lv_obj_set_style_radius(addr_input, 8, 0);
    lv_obj_set_style_text_color(addr_input, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(addr_input, &lv_font_montserrat_14, 0);
    lv_obj_set_style_pad_left(addr_input, 12, 0);
    lv_obj_set_style_pad_right(addr_input, 24, 0);
    lv_obj_set_style_pad_top(addr_input, 4, 0);
    lv_obj_set_style_pad_bottom(addr_input, 0, 0);
    lv_obj_add_event_cb(addr_input, ta_event_cb, LV_EVENT_ALL, NULL);

    /* QR scan icon inside address field (right side, light gray) */
    lv_obj_t* scan_icon = lv_image_create(addr_input);
    lv_image_set_src(scan_icon, ICON_SCANQR);
    lv_image_set_scale(scan_icon, 192);
    lv_obj_set_style_image_recolor(scan_icon, COLOR_BACK_BTN, 0);
    lv_obj_set_style_image_recolor_opa(scan_icon, LV_OPA_COVER, 0);
    lv_obj_align(scan_icon, LV_ALIGN_RIGHT_MID, -6, 0);
    lv_obj_add_flag(scan_icon, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(scan_icon, [](lv_event_t* e) {
        printf("[SEND] QR scan icon tapped (no logic yet)\n");
    }, LV_EVENT_CLICKED, NULL);

    form_y += INPUT_H + FIELD_GAP;

    /* ---- Amount ---- */
    lv_obj_t* amt_label = lv_label_create(scr);
    lv_label_set_text(amt_label, "Amount");
    lv_obj_set_style_text_color(amt_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(amt_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(amt_label, FORM_X, form_y);

    form_y += LABEL_GAP + 18;

    /* ---- Amount field wrapper (amount_box) ---- */
    lv_obj_t* amount_box = lv_obj_create(scr);
    lv_obj_set_size(amount_box, FORM_W, INPUT_H);
    lv_obj_set_pos(amount_box, FORM_X, form_y);
    lv_obj_set_style_bg_color(amount_box, COLOR_INPUT_BG, 0);
    lv_obj_set_style_bg_opa(amount_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(amount_box, COLOR_INPUT_BORDER, 0);
    lv_obj_set_style_border_width(amount_box, 1, 0);
    lv_obj_set_style_radius(amount_box, 8, 0);
    lv_obj_set_style_pad_all(amount_box, 0, 0);
    lv_obj_set_style_pad_left(amount_box, 12, 0);
    lv_obj_set_style_pad_right(amount_box, 8, 0);
    lv_obj_remove_flag(amount_box, LV_OBJ_FLAG_SCROLLABLE);

    /* Amount textarea — transparent, text only */
    s_ctx.amt_input = lv_textarea_create(amount_box);
    lv_obj_set_size(s_ctx.amt_input, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(s_ctx.amt_input, LV_ALIGN_LEFT_MID, 0, 0);
    lv_textarea_set_one_line(s_ctx.amt_input, true);
    lv_textarea_set_text(s_ctx.amt_input, "0.005");
    lv_textarea_set_accepted_chars(s_ctx.amt_input, "0123456789.");
    lv_textarea_set_max_length(s_ctx.amt_input, 16);
    lv_obj_set_style_bg_opa(s_ctx.amt_input, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_ctx.amt_input, 0, 0);
    lv_obj_set_style_radius(s_ctx.amt_input, 0, 0);
    lv_obj_set_style_text_color(s_ctx.amt_input, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(s_ctx.amt_input, &lv_font_montserrat_16, 0);
    lv_obj_set_style_pad_all(s_ctx.amt_input, 0, 0);
    lv_obj_add_event_cb(s_ctx.amt_input, ta_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(s_ctx.amt_input, amt_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    /* Token selector — inside amount_box, right aligned */
    int token_w = 80;
    s_ctx.token_btn = lv_obj_create(amount_box);
    lv_obj_set_size(s_ctx.token_btn, token_w, LV_SIZE_CONTENT);
    lv_obj_align(s_ctx.token_btn, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_opa(s_ctx.token_btn, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_ctx.token_btn, 0, 0);
    lv_obj_set_style_pad_all(s_ctx.token_btn, 0, 0);
    lv_obj_remove_flag(s_ctx.token_btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_ctx.token_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_ctx.token_btn, token_btn_event_cb, LV_EVENT_CLICKED, NULL);

    /* Token label + dropdown arrow */
    lv_obj_set_flex_flow(s_ctx.token_btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_ctx.token_btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(s_ctx.token_btn, 4, 0);

    s_ctx.token_label = lv_label_create(s_ctx.token_btn);
    lv_label_set_text(s_ctx.token_label, TOKENS[0].symbol);
    lv_obj_set_style_text_color(s_ctx.token_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(s_ctx.token_label, &lv_font_montserrat_16, 0);

    lv_obj_t* arrow_label = lv_label_create(s_ctx.token_btn);
    lv_label_set_text(arrow_label, LV_SYMBOL_DOWN);
    lv_obj_set_style_text_color(arrow_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(arrow_label, &lv_font_montserrat_14, 0);

    /* Dropdown (hidden initially) */
    int dropdown_w = 80;
    s_ctx.dropdown = lv_obj_create(scr);
    lv_obj_set_size(s_ctx.dropdown, dropdown_w, TOKEN_COUNT * 32 + 8);
    lv_obj_set_pos(s_ctx.dropdown, FORM_X + FORM_W - dropdown_w, form_y + INPUT_H + 4);
    lv_obj_set_style_bg_color(s_ctx.dropdown, lv_color_hex(0x2A2A2A), 0);
    lv_obj_set_style_bg_opa(s_ctx.dropdown, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_ctx.dropdown, 8, 0);
    lv_obj_set_style_border_color(s_ctx.dropdown, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(s_ctx.dropdown, 1, 0);
    lv_obj_set_style_pad_all(s_ctx.dropdown, 4, 0);
    lv_obj_add_flag(s_ctx.dropdown, LV_OBJ_FLAG_HIDDEN);

    for (int i = 0; i < TOKEN_COUNT; i++) {
        lv_obj_t* item = lv_label_create(s_ctx.dropdown);
        lv_label_set_text(item, TOKENS[i].symbol);
        lv_obj_set_style_text_color(item, COLOR_TEXT, 0);
        lv_obj_set_style_text_font(item, &lv_font_montserrat_14, 0);
        lv_obj_set_pos(item, 8, 4 + i * 32);
        lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(item, token_item_event_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);
    }

    form_y += INPUT_H + FIELD_GAP + 4;

    /* ---- Network Fee (display only) ---- */
    lv_obj_t* fee_row = lv_obj_create(scr);
    lv_obj_set_size(fee_row, FORM_W, 28);
    lv_obj_set_pos(fee_row, FORM_X, form_y);
    make_transparent(fee_row);

    lv_obj_t* fee_label = lv_label_create(fee_row);
    lv_label_set_text(fee_label, "Network Fee");
    lv_obj_set_style_text_color(fee_label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(fee_label, &lv_font_montserrat_14, 0);
    lv_obj_align(fee_label, LV_ALIGN_LEFT_MID, 0, 0);

    s_ctx.fee_value = lv_label_create(fee_row);
    lv_label_set_text(s_ctx.fee_value, "0.0001 BTC");
    lv_obj_set_style_text_color(s_ctx.fee_value, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(s_ctx.fee_value, &lv_font_montserrat_14, 0);
    lv_obj_align(s_ctx.fee_value, LV_ALIGN_RIGHT_MID, 0, 0);

    form_y += 28 + ROW_GAP;

    /* ---- Total (display only, connected to amount+token) ---- */
    lv_obj_t* total_row = lv_obj_create(scr);
    lv_obj_set_size(total_row, FORM_W, 28);
    lv_obj_set_pos(total_row, FORM_X, form_y);
    make_transparent(total_row);

    lv_obj_t* total_label = lv_label_create(total_row);
    lv_label_set_text(total_label, "Total");
    lv_obj_set_style_text_color(total_label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(total_label, &lv_font_montserrat_14, 0);
    lv_obj_align(total_label, LV_ALIGN_LEFT_MID, 0, 0);

    s_ctx.total_value = lv_label_create(total_row);
    lv_label_set_text(s_ctx.total_value, "0.005 BTC");
    lv_obj_set_style_text_color(s_ctx.total_value, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(s_ctx.total_value, &lv_font_montserrat_14, 0);
    lv_obj_align(s_ctx.total_value, LV_ALIGN_RIGHT_MID, 0, 0);

    form_y += 28 + FIELD_GAP + 8;

    /* ---- Review & Confirm Button ---- */
    int btn_w = FORM_W;
    int btn_h = 52;

    lv_obj_t* btn = lv_button_create(scr);
    lv_obj_set_size(btn, btn_w, btn_h);
    lv_obj_set_pos(btn, FORM_X, form_y);
    lv_obj_set_style_bg_color(btn, COLOR_BITCOIN, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(btn, 12, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);

    /* Icon + text as one centered group */
    lv_obj_t* btn_icon = lv_image_create(btn);
    lv_image_set_src(btn_icon, ICON_SECURESEND);
    lv_image_set_scale(btn_icon, 192);
    lv_obj_set_style_image_recolor(btn_icon, COLOR_TEXT, 0);
    lv_obj_set_style_image_recolor_opa(btn_icon, LV_OPA_COVER, 0);

    lv_obj_t* btn_text = lv_label_create(btn);
    lv_label_set_text(btn_text, "REVIEW & CONFIRM");
    lv_obj_set_style_text_color(btn_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(btn_text, &lv_font_montserrat_16, 0);

    /* Flex layout for icon+text centered */
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(btn, 10, 0);

    lv_obj_add_event_cb(btn, [](lv_event_t* e) {
        printf("[SEND] Review & Confirm pressed\n");
    }, LV_EVENT_CLICKED, NULL);

    /* ---- Bottom Navigation (HOME active) ---- */
    create_nav_bar(scr);

    printf("[SEND] Screen created (revised).\n");
    return scr;
}
