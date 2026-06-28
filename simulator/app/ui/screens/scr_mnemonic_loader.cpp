/**
 * @file scr_mnemonic_loader.cpp
 * Simulator-only onboarding loader before mnemonic display.
 */

#include "scr_mnemonic_loader.h"
#include "scr_seed_confirm.h"
#include "components/comp_progress_bar.h"

#include <cstdio>

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_SUCCESS       lv_color_hex(0x22C55E)

#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define CARD_RADIUS         12

struct loader_ctx_t {
    lv_obj_t* status;
    lv_obj_t* continue_btn;
    comp_progress_bar_t progress;
    lv_timer_t* timer;
    int value;
};

static loader_ctx_t s_ctx;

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
    lv_obj_t* title = lv_label_create(scr);
    lv_label_set_text(title, "RECOVERY SETUP");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t* battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);
}

static lv_obj_t* create_card(lv_obj_t* parent)
{
    lv_obj_t* card = lv_obj_create(parent);
    lv_obj_remove_style_all(card);
    lv_obj_set_size(card, SCREEN_W - 2 * MARGIN_X, 340);
    lv_obj_set_pos(card, MARGIN_X, TOP_BAR_H + 16);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, CARD_RADIUS, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    return card;
}

static lv_obj_t* create_button(lv_obj_t* parent, int x, int y, int w, int h,
                               const char* text, lv_color_t bg)
{
    lv_obj_t* btn = lv_button_create(parent);
    lv_obj_set_size(btn, w, h);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_style_bg_color(btn, bg, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_border_width(btn, 0, 0);

    lv_obj_t* lbl = lv_label_create(btn);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_color(lbl, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_18, 0);
    lv_obj_center(lbl);
    lv_obj_add_flag(lbl, LV_OBJ_FLAG_EVENT_BUBBLE);

    return btn;
}

static void open_seed_confirm()
{
    if (s_ctx.timer) {
        lv_timer_delete(s_ctx.timer);
        s_ctx.timer = nullptr;
    }

    printf("[ONBOARDING] Mnemonic loader -> seed confirmation\n");
    lv_obj_t* scr = scr_seed_confirm_create();
    lv_scr_load(scr);
}

static void loader_timer_cb(lv_timer_t* timer)
{
    LV_UNUSED(timer);

    s_ctx.value += 8;
    if (s_ctx.value > 100) {
        s_ctx.value = 100;
    }

    comp_progress_bar_set_value(&s_ctx.progress, s_ctx.value, LV_ANIM_ON);

    if (s_ctx.value >= 72 && s_ctx.value < 100) {
        lv_label_set_text(s_ctx.status, "Preparing confirmation checks...");
    }

    if (s_ctx.value >= 100) {
        lv_label_set_text(s_ctx.status, "Recovery phrase ready");
        lv_obj_set_style_text_color(s_ctx.status, COLOR_SUCCESS, 0);
        lv_obj_clear_flag(s_ctx.continue_btn, LV_OBJ_FLAG_HIDDEN);
        lv_timer_delete(s_ctx.timer);
        s_ctx.timer = nullptr;
    }
}

lv_obj_t* scr_mnemonic_loader_create(void)
{
    s_ctx = {};

    lv_obj_t* scr = lv_obj_create(nullptr);
    make_screen_base(scr);
    add_header(scr);

    lv_obj_t* card = create_card(scr);

    lv_obj_t* step = lv_label_create(card);
    lv_label_set_text(step, "STEP 1 OF 7");
    lv_obj_set_style_text_color(step, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(step, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(step, 26, 24);

    lv_obj_t* title = lv_label_create(card);
    lv_label_set_text(title, "Generating recovery phrase");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_set_pos(title, 24, 60);

    lv_obj_t* body = lv_label_create(card);
    lv_label_set_text(body, "Keep the device on this screen while the simulator prepares a 12-word recovery phrase.");
    lv_obj_set_width(body, 690);
    lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(body, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(body, &lv_font_montserrat_18, 0);
    lv_obj_set_pos(body, 24, 110);

    s_ctx.status = lv_label_create(card);
    lv_label_set_text(s_ctx.status, "Collecting entropy...");
    lv_obj_set_style_text_color(s_ctx.status, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(s_ctx.status, &lv_font_montserrat_18, 0);
    lv_obj_set_pos(s_ctx.status, 24, 186);

    s_ctx.progress = comp_progress_bar_create(card);
    lv_obj_set_pos(s_ctx.progress.container, 24, 224);
    comp_progress_bar_set_value(&s_ctx.progress, 0, LV_ANIM_OFF);

    s_ctx.continue_btn = create_button(card, 24, 276, 720, 46, "SHOW RECOVERY PHRASE", COLOR_BITCOIN);
    lv_obj_add_flag(s_ctx.continue_btn, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(s_ctx.continue_btn, [](lv_event_t*) {
        open_seed_confirm();
    }, LV_EVENT_CLICKED, nullptr);

    s_ctx.timer = lv_timer_create(loader_timer_cb, 120, nullptr);
    return scr;
}
