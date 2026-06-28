/**
 * @file comp_step_indicator.cpp
 * Step Indicator Component — 5 dots showing boot progress
 *
 * Layout: Flex row, dots positioned by flex (no hardcoded coords).
 */

#include "comp_step_indicator.h"
#include "theme/theme_wallet.h"

comp_step_indicator_t comp_step_indicator_create(lv_obj_t* parent)
{
    comp_step_indicator_t ctx;
    ctx.current_step = -1;

    int total_width = COMP_STEP_DOT_COUNT * COMP_STEP_DOT_SIZE
                    + (COMP_STEP_DOT_COUNT - 1) * COMP_STEP_DOT_GAP;

    /* Container — fixed size, transparent, centered by flex parent */
    ctx.container = lv_obj_create(parent);
    lv_obj_set_size(ctx.container, total_width, COMP_STEP_DOT_SIZE);
    lv_obj_remove_flag(ctx.container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(ctx.container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ctx.container, 0, 0);
    lv_obj_set_style_pad_all(ctx.container, 0, 0);
    /* Flex row for dots */
    lv_obj_set_flex_flow(ctx.container, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(ctx.container,
                          LV_FLEX_ALIGN_SPACE_EVENLY,
                          LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(ctx.container, COMP_STEP_DOT_GAP, 0);

    /* Create dots */
    for (int i = 0; i < COMP_STEP_DOT_COUNT; i++) {
        ctx.dots[i] = lv_obj_create(ctx.container);
        lv_obj_set_size(ctx.dots[i], COMP_STEP_DOT_SIZE, COMP_STEP_DOT_SIZE);
        lv_obj_remove_flag(ctx.dots[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_radius(ctx.dots[i], COMP_STEP_DOT_SIZE / 2, 0);
        lv_obj_set_style_bg_color(ctx.dots[i], THEME_COLOR_INACTIVE, 0);
        lv_obj_set_style_bg_opa(ctx.dots[i], LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(ctx.dots[i], 0, 0);
        lv_obj_set_style_pad_all(ctx.dots[i], 0, 0);
    }

    return ctx;
}

void comp_step_indicator_set_step(comp_step_indicator_t* ctx, int step)
{
    ctx->current_step = step;

    for (int i = 0; i < COMP_STEP_DOT_COUNT; i++) {
        if (i <= step) {
            lv_obj_set_style_bg_color(ctx->dots[i], THEME_COLOR_BITCOIN, 0);
        } else {
            lv_obj_set_style_bg_color(ctx->dots[i], THEME_COLOR_INACTIVE, 0);
        }

        if (step < 0) {
            lv_obj_add_flag(ctx->dots[i], LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_remove_flag(ctx->dots[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
}
