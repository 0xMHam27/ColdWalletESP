/**
 * @file scr_splash.cpp
 * Splash / Boot Screen implementation for ColdWalletESP
 *
 * Layout: Single flex column, all children directly in root.
 * No intermediate area containers. No margins — spacing via pad_row.
 * Centered vertically and horizontally via flex alignment.
 */

#include "scr_splash.h"
#include "components/comp_boot_arc.h"
#include "components/comp_step_indicator.h"
#include "components/comp_progress_bar.h"
#include "theme/theme_wallet.h"
#include "navigation/nav.h"

#include <cstdio>

/* Boot stage data */
struct boot_stage_t {
    const char* primary_text;
    const char* secondary_text;
    int32_t progress;
    int step;
};

static const boot_stage_t BOOT_STAGES[] = {
    { "Starting secure environment...",      "",                                                    15, 0 },
    { "Verifying Device Integrity",          "Please wait while we ensure everything is secure",   35, 1 },
    { "Checking Secure Element",             "Please wait while we ensure everything is secure",   55, 2 },
    { "Checking Storage",                    "Please wait while we ensure everything is secure",   75, 3 },
    { "Finalizing...",                       "Please wait while we ensure everything is secure",   95, 4 },
    { "All systems ready",                   "Welcome",                                            100, -1 },
};

#define BOOT_STAGE_COUNT (sizeof(BOOT_STAGES) / sizeof(BOOT_STAGES[0]))
#define STAGE_DURATION_MS 1600
#define SPLASH_ROW_GAP    12

struct splash_ctx_t {
    comp_boot_arc_t arc;
    comp_step_indicator_t steps;
    comp_progress_bar_t progress;
    lv_obj_t* status_primary;
    lv_obj_t* status_secondary;
    lv_timer_t* timer;
    int current_stage;
    scr_splash_complete_cb_t on_complete;
    void* on_complete_user_data;
};

static splash_ctx_t s_ctx;

static void splash_timer_cb(lv_timer_t* timer)
{
    splash_ctx_t* ctx = (splash_ctx_t*)lv_timer_get_user_data(timer);

    /* If we've already completed, do nothing (timer will be auto-deleted) */
    if (!ctx->timer) return;

    ctx->current_stage++;

    /* Check if all stages are done */
    if (ctx->current_stage >= (int)BOOT_STAGE_COUNT) {
        lv_timer_del(ctx->timer);
        ctx->timer = nullptr;
        printf("[SPLASH] Boot sequence complete.\n");
        if (ctx->on_complete) {
            ctx->on_complete(ctx->on_complete_user_data);
        }
        return;
    }

    const boot_stage_t* stage = &BOOT_STAGES[ctx->current_stage];

    lv_label_set_text(ctx->status_primary, stage->primary_text);
    lv_label_set_text(ctx->status_secondary, stage->secondary_text);
    comp_boot_arc_set_value(&ctx->arc, stage->progress, LV_ANIM_ON);
    comp_step_indicator_set_step(&ctx->steps, stage->step);
    comp_progress_bar_set_value(&ctx->progress, stage->progress, LV_ANIM_ON);

    if (stage->step < 0) {
        comp_progress_bar_set_label_visible(&ctx->progress, true);
    }

    printf("[SPLASH] Stage %d: %s (%ld%%)\n",
           ctx->current_stage, stage->primary_text, (long)stage->progress);
}

static void make_transparent(lv_obj_t* obj)
{
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

lv_obj_t* scr_splash_create(void)
{
    /* --- Screen --- */
    lv_obj_t* screen = lv_obj_create(nullptr);
    lv_obj_set_size(screen, 800, 480);
    lv_obj_set_style_bg_color(screen, THEME_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

    s_ctx.current_stage = 0;
    s_ctx.timer = nullptr;
    s_ctx.on_complete = nullptr;
    s_ctx.on_complete_user_data = nullptr;

    /* --- Root: content-sized, centered on screen, flex column --- */
    lv_obj_t* root = lv_obj_create(screen);
    lv_obj_set_size(root, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    make_transparent(root);
    lv_obj_center(root);
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(root,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(root, SPLASH_ROW_GAP, 0);

    /* --- Arc / Logo (direct child of root) --- */
    s_ctx.arc = comp_boot_arc_create(root);

    /* --- Status text block (flex column sub-container) --- */
    lv_obj_t* status_block = lv_obj_create(root);
    lv_obj_set_size(status_block, 700, LV_SIZE_CONTENT);
    make_transparent(status_block);
    lv_obj_set_flex_flow(status_block, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(status_block,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(status_block, 6, 0);

    s_ctx.status_primary = lv_label_create(status_block);
    lv_label_set_text(s_ctx.status_primary, BOOT_STAGES[0].primary_text);
    lv_obj_set_style_text_color(s_ctx.status_primary, THEME_COLOR_TEXT, 0);
    lv_obj_set_style_text_font(s_ctx.status_primary, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_align(s_ctx.status_primary, LV_TEXT_ALIGN_CENTER, 0);

    s_ctx.status_secondary = lv_label_create(status_block);
    lv_label_set_text(s_ctx.status_secondary, BOOT_STAGES[0].secondary_text);
    lv_obj_set_style_text_color(s_ctx.status_secondary, THEME_COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(s_ctx.status_secondary, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_align(s_ctx.status_secondary, LV_TEXT_ALIGN_CENTER, 0);

    /* --- Step indicator (direct child of root) --- */
    s_ctx.steps = comp_step_indicator_create(root);
    comp_step_indicator_set_step(&s_ctx.steps, 0);

    /* --- Progress bar (direct child of root) --- */
    s_ctx.progress = comp_progress_bar_create(root);
    comp_progress_bar_set_value(&s_ctx.progress, BOOT_STAGES[0].progress, LV_ANIM_OFF);

    /* --- Initial arc value --- */
    comp_boot_arc_set_value(&s_ctx.arc, BOOT_STAGES[0].progress, LV_ANIM_OFF);

    /* --- Start boot sequence --- */
    s_ctx.timer = lv_timer_create(splash_timer_cb, STAGE_DURATION_MS, &s_ctx);
    lv_timer_set_repeat_count(s_ctx.timer, BOOT_STAGE_COUNT);

    printf("[SPLASH] Boot sequence started.\n");

    return screen;
}

void scr_splash_set_on_complete(scr_splash_complete_cb_t cb, void* user_data)
{
    s_ctx.on_complete = cb;
    s_ctx.on_complete_user_data = user_data;
}
