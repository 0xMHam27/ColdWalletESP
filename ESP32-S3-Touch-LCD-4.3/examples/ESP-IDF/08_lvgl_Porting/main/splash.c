/*
 * splash.c — Splash screen for ColdWalletESP (LVGL v8)
 *
 * Adapted from simulator/app/ui/screens/scr_splash.cpp
 * Key v8 differences:
 *   - lv_img_create / lv_img_set_src / lv_img_set_zoom
 *   - lv_scr_load_anim (not lv_screen_load_anim)
 *   - lv_obj_set_style_* works the same
 *   - Flex layout works the same
 */

#include "splash.h"
#include "btc_logo.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "splash";

/* Layout constants */
#define ARC_SIZE        200
#define LOGO_SCALE      370   /* LVGL zoom: 256 = 1x */
#define STAGE_DURATION  1600  /* ms per stage */
#define ROW_GAP         12

/* Colors */
#define COLOR_BG        lv_color_hex(0x121212)
#define COLOR_BITCOIN   lv_color_hex(0xF7931A)
#define COLOR_INACTIVE  lv_color_hex(0x555555)
#define COLOR_TEXT      lv_color_hex(0xFFFFFF)

/* Boot stages */
typedef struct {
    const char *primary;
    const char *secondary;
    int32_t progress;
    int step; /* -1 = hide dots */
} boot_stage_t;

static const boot_stage_t STAGES[] = {
    { "Starting secure environment...", "",                                                   15, 0 },
    { "Verifying Device Integrity",     "Please wait while we ensure everything is secure",  35, 1 },
    { "Checking Secure Element",        "Please wait while we ensure everything is secure",  55, 2 },
    { "Checking Storage",               "Please wait while we ensure everything is secure",  75, 3 },
    { "Finalizing...",                  "Please wait while we ensure everything is secure",  95, 4 },
    { "All systems ready",              "Welcome",                                           100, -1 },
};
#define STAGE_COUNT (sizeof(STAGES) / sizeof(STAGES[0]))

/* Context */
typedef struct {
    lv_obj_t *arc;
    lv_obj_t *logo;
    lv_obj_t *label_primary;
    lv_obj_t *label_secondary;
    lv_obj_t *step_dots[5];
    lv_obj_t *bar;
    lv_obj_t *bar_label;
    lv_timer_t *timer;
    int stage;
} splash_ctx_t;

static splash_ctx_t ctx;

/* Timer callback */
static void stage_timer_cb(lv_timer_t *timer)
{
    splash_ctx_t *c = (splash_ctx_t *)timer->user_data;
    c->stage++;

    if (c->stage >= (int)STAGE_COUNT) {
        lv_timer_del(c->timer);
        c->timer = NULL;
        ESP_LOGI(TAG, "Boot sequence complete");
        return;
    }

    const boot_stage_t *s = &STAGES[c->stage];

    lv_label_set_text(c->label_primary, s->primary);
    lv_label_set_text(c->label_secondary, s->secondary);
    lv_arc_set_value(c->arc, s->progress);
    lv_bar_set_value(c->bar, s->progress, LV_ANIM_ON);

    char buf[8];
    snprintf(buf, sizeof(buf), "%ld%%", (long)s->progress);
    lv_label_set_text(c->bar_label, buf);

    /* Step dots */
    for (int i = 0; i < 5; i++) {
        if (s->step < 0) {
            lv_obj_add_flag(c->step_dots[i], LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_clear_flag(c->step_dots[i], LV_OBJ_FLAG_HIDDEN);
            if (i <= s->step) {
                lv_obj_set_style_bg_color(c->step_dots[i], COLOR_BITCOIN, 0);
            } else {
                lv_obj_set_style_bg_color(c->step_dots[i], COLOR_INACTIVE, 0);
            }
        }
    }

    ESP_LOGI(TAG, "Stage %d: %s (%ld%%)", c->stage, s->primary, (long)s->progress);
}

/* Helper: transparent container */
static void set_transparent(lv_obj_t *obj)
{
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

void splash_create(void)
{
    ESP_LOGI(TAG, "Creating splash screen");

    memset(&ctx, 0, sizeof(ctx));
    ctx.stage = 0;

    /* Screen */
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, 800, 480);
    lv_obj_set_style_bg_color(scr, COLOR_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    /* Root container: content-sized, centered */
    lv_obj_t *root = lv_obj_create(scr);
    lv_obj_set_size(root, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    set_transparent(root);
    lv_obj_center(root);
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(root, ROW_GAP, 0);

    /* --- Arc area --- */
    lv_obj_t *arc_area = lv_obj_create(root);
    lv_obj_set_size(arc_area, ARC_SIZE, ARC_SIZE);
    set_transparent(arc_area);

    ctx.arc = lv_arc_create(arc_area);
    lv_obj_set_size(ctx.arc, ARC_SIZE, ARC_SIZE);
    lv_obj_center(ctx.arc);
    lv_arc_set_mode(ctx.arc, LV_ARC_MODE_NORMAL);
    lv_arc_set_bg_angles(ctx.arc, 0, 360);
    lv_arc_set_angles(ctx.arc, 0, 0);
    lv_arc_set_range(ctx.arc, 0, 100);
    lv_arc_set_value(ctx.arc, 0);
    lv_obj_set_style_arc_color(ctx.arc, COLOR_INACTIVE, LV_PART_MAIN);
    lv_obj_set_style_arc_width(ctx.arc, 4, LV_PART_MAIN);
    lv_obj_set_style_arc_color(ctx.arc, COLOR_BITCOIN, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(ctx.arc, 4, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(ctx.arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_style_pad_all(ctx.arc, 0, LV_PART_KNOB);
    lv_obj_clear_flag(ctx.arc, LV_OBJ_FLAG_CLICKABLE);

    /* Logo — PNG image */
    ctx.logo = lv_img_create(arc_area);
    lv_img_set_src(ctx.logo, &btc_logo);
    lv_img_set_zoom(ctx.logo, 310);  /* Scale: ~70px from 58x94 native */
    lv_img_set_antialias(ctx.logo, true);
    lv_obj_center(ctx.logo);

    /* --- Status text block --- */
    lv_obj_t *status = lv_obj_create(root);
    lv_obj_set_size(status, 700, LV_SIZE_CONTENT);
    set_transparent(status);
    lv_obj_set_flex_flow(status, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(status, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(status, 6, 0);

    ctx.label_primary = lv_label_create(status);
    lv_label_set_text(ctx.label_primary, STAGES[0].primary);
    lv_obj_set_style_text_color(ctx.label_primary, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(ctx.label_primary, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_align(ctx.label_primary, LV_TEXT_ALIGN_CENTER, 0);

    ctx.label_secondary = lv_label_create(status);
    lv_label_set_text(ctx.label_secondary, STAGES[0].secondary);
    lv_obj_set_style_text_color(ctx.label_secondary, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(ctx.label_secondary, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_align(ctx.label_secondary, LV_TEXT_ALIGN_CENTER, 0);

    /* --- Step indicator --- */
    lv_obj_t *step_area = lv_obj_create(root);
    int dot_total = 5 * 10 + 4 * 22;
    lv_obj_set_size(step_area, dot_total, 10);
    set_transparent(step_area);
    lv_obj_set_flex_flow(step_area, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(step_area, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(step_area, 22, 0);

    for (int i = 0; i < 5; i++) {
        ctx.step_dots[i] = lv_obj_create(step_area);
        lv_obj_set_size(ctx.step_dots[i], 10, 10);
        lv_obj_clear_flag(ctx.step_dots[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_radius(ctx.step_dots[i], 5, 0);
        lv_obj_set_style_bg_color(ctx.step_dots[i], COLOR_INACTIVE, 0);
        lv_obj_set_style_bg_opa(ctx.step_dots[i], LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(ctx.step_dots[i], 0, 0);
        lv_obj_set_style_pad_all(ctx.step_dots[i], 0, 0);
    }

    /* --- Progress bar --- */
    lv_obj_t *bar_area = lv_obj_create(root);
    lv_obj_set_size(bar_area, 640, LV_SIZE_CONTENT);
    set_transparent(bar_area);
    lv_obj_set_flex_flow(bar_area, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(bar_area, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(bar_area, 4, 0);

    ctx.bar = lv_bar_create(bar_area);
    lv_obj_set_size(ctx.bar, 640, 12);
    lv_bar_set_range(ctx.bar, 0, 100);
    lv_bar_set_value(ctx.bar, STAGES[0].progress, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(ctx.bar, COLOR_INACTIVE, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(ctx.bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(ctx.bar, 6, LV_PART_MAIN);
    lv_obj_set_style_bg_color(ctx.bar, COLOR_BITCOIN, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(ctx.bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(ctx.bar, 6, LV_PART_INDICATOR);

    ctx.bar_label = lv_label_create(bar_area);
    lv_label_set_text(ctx.bar_label, "15%");
    lv_obj_set_style_text_color(ctx.bar_label, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(ctx.bar_label, &lv_font_montserrat_14, 0);

    /* Initial arc value */
    lv_arc_set_value(ctx.arc, STAGES[0].progress);

    /* Load screen */
    lv_scr_load(scr);

    /* Start timer */
    ctx.timer = lv_timer_create(stage_timer_cb, STAGE_DURATION, &ctx);
    lv_timer_set_repeat_count(ctx.timer, STAGE_COUNT - 1);

    ESP_LOGI(TAG, "Splash screen created");
}
