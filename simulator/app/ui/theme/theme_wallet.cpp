/**
 * @file theme_wallet.cpp
 * Custom theme implementation for ColdWalletESP
 *
 * Strategy: Use lv_theme_default (dark) as base, then apply
 * custom styles on top via the apply callback.
 * Includes lv_theme_private.h for lv_theme_t struct access.
 */

#include "theme_wallet.h"
#include "lvgl/src/themes/lv_theme_private.h"

/* Custom theme object */
static lv_theme_t wallet_theme;

/* Styles */
static lv_style_t style_bg;
static lv_style_t style_surface;
static lv_style_t style_text_title;
static lv_style_t style_text_body;
static lv_style_t style_text_dim;

/* Theme apply callback */
static void theme_apply_cb(lv_theme_t* th, lv_obj_t* obj)
{
    LV_UNUSED(th);

    /* Screen (no parent) */
    if (lv_obj_get_parent(obj) == NULL) {
        lv_obj_add_style(obj, &style_bg, 0);
        return;
    }
}

void theme_wallet_init(lv_display_t* disp)
{
    /* Initialize base theme (dark mode) */
    lv_theme_t* parent = lv_theme_default_init(
        disp,
        THEME_COLOR_PRIMARY,
        THEME_COLOR_SECONDARY,
        true,  /* dark mode */
        LV_FONT_DEFAULT
    );

    /* Initialize custom styles */
    lv_style_init(&style_bg);
    lv_style_set_bg_color(&style_bg, THEME_COLOR_BG);
    lv_style_set_bg_opa(&style_bg, LV_OPA_COVER);

    lv_style_init(&style_surface);
    lv_style_set_bg_color(&style_surface, THEME_COLOR_SURFACE);
    lv_style_set_bg_opa(&style_surface, LV_OPA_COVER);
    lv_style_set_radius(&style_surface, 12);
    lv_style_set_pad_all(&style_surface, 16);

    lv_style_init(&style_text_title);
    lv_style_set_text_color(&style_text_title, THEME_COLOR_TEXT);
    lv_style_set_text_font(&style_text_title, &lv_font_montserrat_24);

    lv_style_init(&style_text_body);
    lv_style_set_text_color(&style_text_body, THEME_COLOR_TEXT);
    lv_style_set_text_font(&style_text_body, &lv_font_montserrat_16);

    lv_style_init(&style_text_dim);
    lv_style_set_text_color(&style_text_dim, THEME_COLOR_TEXT_DIM);
    lv_style_set_text_font(&style_text_dim, &lv_font_montserrat_14);

    /* Setup custom theme (chain to default) */
    lv_theme_set_parent(&wallet_theme, parent);
    lv_theme_set_apply_cb(&wallet_theme, theme_apply_cb);
    lv_display_set_theme(disp, &wallet_theme);
}

/* Style getters */
const lv_style_t* theme_wallet_style_bg(void)        { return &style_bg; }
const lv_style_t* theme_wallet_style_surface(void)    { return &style_surface; }
const lv_style_t* theme_wallet_style_text_title(void) { return &style_text_title; }
const lv_style_t* theme_wallet_style_text_body(void)  { return &style_text_body; }
const lv_style_t* theme_wallet_style_text_dim(void)   { return &style_text_dim; }
