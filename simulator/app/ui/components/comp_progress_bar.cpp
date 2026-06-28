/**
 * @file comp_progress_bar.cpp
 * Progress Bar Component — Horizontal bar with percentage label
 *
 * Layout: Flex column (bar on top, label below).
 * Label right-aligned via flex.
 */

#include "comp_progress_bar.h"
#include "theme/theme_wallet.h"

#include <cstdio>

comp_progress_bar_t comp_progress_bar_create(lv_obj_t* parent)
{
    comp_progress_bar_t ctx;

    /* Container — flex column */
    ctx.container = lv_obj_create(parent);
    lv_obj_set_size(ctx.container, COMP_PROGRESS_BAR_WIDTH, LV_SIZE_CONTENT);
    lv_obj_remove_flag(ctx.container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(ctx.container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ctx.container, 0, 0);
    lv_obj_set_style_pad_all(ctx.container, 0, 0);
    lv_obj_set_flex_flow(ctx.container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ctx.container,
                          LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_END,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(ctx.container, 4, 0);

    /* Progress bar */
    ctx.bar = lv_bar_create(ctx.container);
    lv_obj_set_size(ctx.bar, COMP_PROGRESS_BAR_WIDTH, COMP_PROGRESS_BAR_HEIGHT);
    lv_bar_set_range(ctx.bar, 0, 100);
    lv_bar_set_value(ctx.bar, 0, LV_ANIM_OFF);

    /* Bar styling — background */
    lv_obj_set_style_bg_color(ctx.bar, THEME_COLOR_INACTIVE, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(ctx.bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(ctx.bar, 6, LV_PART_MAIN);

    /* Bar styling — indicator (fill) */
    lv_obj_set_style_bg_color(ctx.bar, THEME_COLOR_BITCOIN, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(ctx.bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(ctx.bar, 6, LV_PART_INDICATOR);

    /* Percentage label — right-aligned via flex */
    ctx.label = lv_label_create(ctx.container);
    lv_label_set_text(ctx.label, "0%");
    lv_obj_set_style_text_color(ctx.label, THEME_COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(ctx.label, &lv_font_montserrat_14, 0);

    return ctx;
}

void comp_progress_bar_set_value(comp_progress_bar_t* ctx, int32_t value, lv_anim_enable_t anim)
{
    lv_bar_set_value(ctx->bar, value, anim);

    char buf[8];
    snprintf(buf, sizeof(buf), "%ld%%", (long)value);
    lv_label_set_text(ctx->label, buf);
}

void comp_progress_bar_set_label_visible(comp_progress_bar_t* ctx, bool visible)
{
    if (visible) {
        lv_obj_remove_flag(ctx->label, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(ctx->label, LV_OBJ_FLAG_HIDDEN);
    }
}
