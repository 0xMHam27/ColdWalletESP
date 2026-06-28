/**
 * @file theme_wallet.h
 * Custom theme for ColdWalletESP
 *
 * Chains to lv_theme_default (dark mode).
 * Defines wallet-specific colors and styles.
 */

#ifndef THEME_WALLET_H
#define THEME_WALLET_H

#include "lvgl/lvgl.h"

/* Cold Wallet Color Palette */
#define THEME_COLOR_PRIMARY     lv_color_hex(0x1A73E8)  /* Blue - trust */
#define THEME_COLOR_SECONDARY   lv_color_hex(0x34A853)  /* Green - success */
#define THEME_COLOR_ERROR       lv_color_hex(0xEA4335)  /* Red - danger */
#define THEME_COLOR_WARNING     lv_color_hex(0xFBBC04)  /* Yellow - warning */
#define THEME_COLOR_BG          lv_color_hex(0x121212)  /* Dark background */
#define THEME_COLOR_SURFACE     lv_color_hex(0x1E1E1E)  /* Card surface */
#define THEME_COLOR_TEXT        lv_color_hex(0xFFFFFF)  /* White text */
#define THEME_COLOR_TEXT_DIM    lv_color_hex(0xB0B0B0)  /* Dimmed text */
#define THEME_COLOR_BITCOIN     lv_color_hex(0xF7931A)  /* Bitcoin Orange */
#define THEME_COLOR_INACTIVE    lv_color_hex(0x555555)  /* Inactive gray */

/**
 * Initialize the wallet theme
 * @param disp  Display to apply theme to
 */
void theme_wallet_init(lv_display_t* disp);

/**
 * Get theme styles for use in components
 */
const lv_style_t* theme_wallet_style_bg(void);
const lv_style_t* theme_wallet_style_surface(void);
const lv_style_t* theme_wallet_style_text_title(void);
const lv_style_t* theme_wallet_style_text_body(void);
const lv_style_t* theme_wallet_style_text_dim(void);

#endif /* THEME_WALLET_H */
