/*
 * loader_screen.c — Wallet generation loader placeholder for ESP32 hardware.
 */

#include "loader_screen.h"
#include "recovery_phrase_screen.h"
#include "btc_logo.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "loader";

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

typedef struct {
    lv_obj_t *status;
    lv_obj_t *bar;
    lv_timer_t *timer;
    lv_timer_t *next_timer;
    int value;
} loader_ctx_t;

static loader_ctx_t ctx;

static void next_screen_timer_cb(lv_timer_t *timer);

static void add_header(lv_obj_t *scr)
{
    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "RECOVERY SETUP");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t *battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);
}

static lv_obj_t *create_card(lv_obj_t *parent)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_remove_style_all(card);
    lv_obj_set_size(card, SCREEN_W - 2 * MARGIN_X, 340);
    lv_obj_set_pos(card, MARGIN_X, TOP_BAR_H + 16);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, CARD_RADIUS, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    return card;
}

static void loader_timer_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    ctx.value += 8;
    if (ctx.value > 100) {
        ctx.value = 100;
    }

    lv_bar_set_value(ctx.bar, ctx.value, LV_ANIM_ON);

    if (ctx.value >= 72 && ctx.value < 100) {
        lv_label_set_text(ctx.status, "Finalizing wallet shell...");
    }

    if (ctx.value >= 100) {
        lv_label_set_text(ctx.status, "Wallet generation complete");
        lv_obj_set_style_text_color(ctx.status, COLOR_SUCCESS, 0);
        if (ctx.timer) {
            lv_timer_del(ctx.timer);
            ctx.timer = NULL;
        }
        ctx.next_timer = lv_timer_create(next_screen_timer_cb, 700, NULL);
        lv_timer_set_repeat_count(ctx.next_timer, 1);
    }
}

static void next_screen_timer_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    ctx.next_timer = NULL;
    recovery_phrase_screen_create();
}

void loader_screen_create(void)
{
    ESP_LOGI(TAG, "Creating loader screen");
    memset(&ctx, 0, sizeof(ctx));

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    add_header(scr);

    lv_obj_t *card = create_card(scr);

    lv_obj_t *logo = lv_img_create(card);
    lv_img_set_src(logo, &btc_logo);
    lv_img_set_zoom(logo, 150);
    lv_img_set_antialias(logo, true);
    lv_obj_align(logo, LV_ALIGN_TOP_MID, 0, 30);

    lv_obj_t *title = lv_label_create(card);
    lv_label_set_text(title, "Generating Wallet");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 118);

    lv_obj_t *body = lv_label_create(card);
    lv_label_set_text(body, "Creating your offline wallet...");
    lv_obj_set_style_text_color(body, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(body, &lv_font_montserrat_18, 0);
    lv_obj_align(body, LV_ALIGN_TOP_MID, 0, 160);

    ctx.status = lv_label_create(card);
    lv_label_set_text(ctx.status, "Preparing wallet shell...");
    lv_obj_set_style_text_color(ctx.status, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(ctx.status, &lv_font_montserrat_18, 0);
    lv_obj_align(ctx.status, LV_ALIGN_TOP_LEFT, 24, 216);

    ctx.bar = lv_bar_create(card);
    lv_obj_set_size(ctx.bar, 720, 12);
    lv_obj_set_pos(ctx.bar, 24, 256);
    lv_bar_set_range(ctx.bar, 0, 100);
    lv_bar_set_value(ctx.bar, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(ctx.bar, lv_color_hex(0x2A2A2A), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(ctx.bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(ctx.bar, 6, LV_PART_MAIN);
    lv_obj_set_style_bg_color(ctx.bar, COLOR_BITCOIN, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(ctx.bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(ctx.bar, 6, LV_PART_INDICATOR);

    ctx.timer = lv_timer_create(loader_timer_cb, 120, NULL);

    lv_scr_load(scr);
}
