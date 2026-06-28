#include "switch_account_loader.h"

#include "dashboard.h"
#include "icon_secure.h"
#include "pin.h"
#include "wallet/account_manager.h"

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)

#define SCREEN_W            800
#define SCREEN_H            480
#define LOCK_RING_SIZE      92
#define SWITCH_DELAY_MS     1500

static void switch_account_pin_success_cb(void)
{
    account_manager_load();
    dashboard_create();
}

static void switch_account_delay_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    dashboard_destroy();
    pin_set_unlock_success_cb(switch_account_pin_success_cb);
    pin_create_mode(PIN_MODE_UNLOCK);
}

void switch_account_loader_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *ring = lv_obj_create(scr);
    lv_obj_set_size(ring, LOCK_RING_SIZE, LOCK_RING_SIZE);
    lv_obj_set_style_bg_opa(ring, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(ring, COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(ring, 2, 0);
    lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(ring, 0, 0);
    lv_obj_clear_flag(ring, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(ring, LV_ALIGN_CENTER, 0, -88);

    lv_obj_t *icon = lv_img_create(ring);
    lv_img_set_src(icon, &icon_secure);
    lv_img_set_zoom(icon, 256);
    lv_obj_set_style_img_recolor(icon, COLOR_TEXT, 0);
    lv_obj_set_style_img_recolor_opa(icon, LV_OPA_COVER, 0);
    lv_obj_center(icon);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "Switching Account...");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, 8);

    lv_obj_t *subtitle = lv_label_create(scr);
    lv_label_set_text(subtitle, "Please wait...");
    lv_obj_set_style_text_color(subtitle, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(subtitle, &lv_font_montserrat_16, 0);
    lv_obj_align(subtitle, LV_ALIGN_CENTER, 0, 46);

    lv_scr_load(scr);

    lv_timer_t *timer = lv_timer_create(switch_account_delay_cb, SWITCH_DELAY_MS, NULL);
    lv_timer_set_repeat_count(timer, 1);
}
