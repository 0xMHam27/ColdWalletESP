/**
 * @file comp_pin_indicator.cpp
 * PIN Indicator Component — 6 empty circles (neutral gray)
 *
 * Fixed-position layout. All coordinates absolute within container.
 *
 * Container width = 6×12 + 5×18 = 174px
 * Stride = 30px (center-to-center)
 */

#include "comp_pin_indicator.h"
#include "theme/theme_wallet.h"

#define TOTAL_WIDTH (PIN_INDICATOR_COUNT * PIN_INDICATOR_DOT_DIA + \
                     (PIN_INDICATOR_COUNT - 1) * PIN_INDICATOR_DOT_GAP)

comp_pin_indicator_t comp_pin_indicator_create(lv_obj_t* parent)
{
    comp_pin_indicator_t ctx;

    ctx.container = lv_obj_create(parent);
    lv_obj_set_size(ctx.container, TOTAL_WIDTH, PIN_INDICATOR_DOT_DIA);
    lv_obj_set_style_bg_opa(ctx.container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ctx.container, 0, 0);
    lv_obj_set_style_pad_all(ctx.container, 0, 0);
    lv_obj_remove_flag(ctx.container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(ctx.container, LV_OBJ_FLAG_CLICKABLE);

    for (int i = 0; i < PIN_INDICATOR_COUNT; i++) {
        ctx.dots[i] = lv_obj_create(ctx.container);
        lv_obj_set_size(ctx.dots[i], PIN_INDICATOR_DOT_DIA, PIN_INDICATOR_DOT_DIA);
        lv_obj_set_pos(ctx.dots[i], i * PIN_INDICATOR_DOT_STRIDE, 0);

        lv_obj_set_style_radius(ctx.dots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(ctx.dots[i], THEME_COLOR_SURFACE, 0);
        lv_obj_set_style_bg_opa(ctx.dots[i], LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(ctx.dots[i], THEME_COLOR_INACTIVE, 0);
        lv_obj_set_style_border_width(ctx.dots[i], 2, 0);
        lv_obj_set_style_pad_all(ctx.dots[i], 0, 0);
        lv_obj_remove_flag(ctx.dots[i], LV_OBJ_FLAG_SCROLLABLE);
    }

    return ctx;
}

void comp_pin_indicator_set_filled(comp_pin_indicator_t* ctx, int filled)
{
    LV_UNUSED(ctx);
    LV_UNUSED(filled);
}
