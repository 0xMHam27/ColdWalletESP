/**
 * @file comp_boot_arc.cpp
 * Boot Arc Component — Circular progress arc with Bitcoin logo + glow
 *
 * Uses btc_logo.png loaded via LVGL FS_STDIO + LODEPNG decoder.
 * Glow: simple LVGL circle with low-opacity Bitcoin orange.
 */

#include "comp_boot_arc.h"
#include "theme/theme_wallet.h"

/* Path to Bitcoin logo PNG */
#define BTC_LOGO_PATH "A:app/ui/assets/splash/btc_logo.png"

/* Logo scale: 280 → ~63px wide (native 58x94) */
#define BTC_LOGO_SCALE 280

comp_boot_arc_t comp_boot_arc_create(lv_obj_t* parent)
{
    comp_boot_arc_t ctx;

    /* Container */
    ctx.container = lv_obj_create(parent);
    lv_obj_remove_flag(ctx.container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(ctx.container, COMP_BOOT_ARC_SIZE, COMP_BOOT_ARC_SIZE);
    lv_obj_set_style_bg_opa(ctx.container, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ctx.container, 0, 0);
    lv_obj_set_style_pad_all(ctx.container, 0, 0);

    /* Arc — circular progress ring */
    ctx.arc = lv_arc_create(ctx.container);
    lv_obj_set_size(ctx.arc, COMP_BOOT_ARC_SIZE, COMP_BOOT_ARC_SIZE);
    lv_obj_center(ctx.arc);

    lv_arc_set_mode(ctx.arc, LV_ARC_MODE_NORMAL);
    lv_arc_set_bg_angles(ctx.arc, 0, 360);
    lv_arc_set_angles(ctx.arc, 0, 0);
    lv_arc_set_range(ctx.arc, 0, 100);
    lv_arc_set_value(ctx.arc, 0);

    lv_obj_set_style_arc_color(ctx.arc, THEME_COLOR_INACTIVE, LV_PART_MAIN);
    lv_obj_set_style_arc_width(ctx.arc, 4, LV_PART_MAIN);
    lv_obj_set_style_arc_color(ctx.arc, THEME_COLOR_BITCOIN, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(ctx.arc, 4, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(ctx.arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_style_pad_all(ctx.arc, 0, LV_PART_KNOB);
    lv_obj_remove_flag(ctx.arc, LV_OBJ_FLAG_CLICKABLE);

    /* Bitcoin logo — PNG image */
    ctx.logo = lv_image_create(ctx.container);
    lv_image_set_src(ctx.logo, BTC_LOGO_PATH);
    lv_image_set_scale(ctx.logo, BTC_LOGO_SCALE);
    lv_image_set_antialias(ctx.logo, true);
    lv_obj_center(ctx.logo);

    return ctx;
}

void comp_boot_arc_set_value(comp_boot_arc_t* ctx, int32_t value, lv_anim_enable_t anim)
{
    LV_UNUSED(anim);
    lv_arc_set_value(ctx->arc, value);
}
