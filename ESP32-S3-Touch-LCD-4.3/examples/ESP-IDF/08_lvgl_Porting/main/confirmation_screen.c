#include "confirmation_screen.h"

#include "review_transaction_screen.h"
#include "signed_tx_qr_screen.h"
#include "icon_secure.h"
#include "wallet/account_manager.h"
#include "wallet/tx_context.h"
#include "wallet/wallet_profile.h"

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_BACK_BTN      lv_color_hex(0xB0B0B0)

#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define CARD_W              520
#define CARD_H              280
#define BUTTON_W            218
#define BUTTON_H            52

static void back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    review_transaction_screen_create();
}

static void cancel_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    review_transaction_screen_create();
}

static void confirm_click_cb(lv_event_t *e)
{
    tx_context_t tx_ctx;

    LV_UNUSED(e);
    account_manager_load();
    if (account_manager_get_active() != ACCOUNT_BNB) {
        signed_tx_qr_screen_show_failure("Switch to BNB Smart Chain first");
        return;
    }

    if (!tx_context_sign_current()) {
        signed_tx_qr_screen_create();
        return;
    }
    if (tx_context_get(&tx_ctx)) {
        wallet_profile_set_last_used_nonce(tx_ctx.current_tx.nonce);
    }
    signed_tx_qr_screen_create();
}

static void style_button(lv_obj_t *button, lv_color_t bg, lv_color_t border)
{
    lv_obj_set_style_bg_color(button, bg, 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(button, border, 0);
    lv_obj_set_style_border_width(button, 1, 0);
    lv_obj_set_style_radius(button, 8, 0);
    lv_obj_set_style_shadow_width(button, 0, 0);
    lv_obj_set_style_pad_all(button, 0, 0);
    lv_obj_clear_flag(button, LV_OBJ_FLAG_SCROLLABLE);
}

void confirmation_screen_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *back = lv_label_create(scr);
    lv_label_set_text(back, LV_SYMBOL_LEFT " BACK");
    lv_obj_set_style_text_color(back, COLOR_BACK_BTN, 0);
    lv_obj_set_style_text_font(back, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(back, MARGIN_X, 18);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, back_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *card = lv_obj_create(scr);
    lv_obj_set_size(card, CARD_W, CARD_H);
    lv_obj_center(card);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, 8, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *icon_ring = lv_obj_create(card);
    lv_obj_set_size(icon_ring, 86, 86);
    lv_obj_align(icon_ring, LV_ALIGN_TOP_MID, 0, 28);
    lv_obj_set_style_bg_color(icon_ring, lv_color_hex(0x3A0E0E), 0);
    lv_obj_set_style_bg_opa(icon_ring, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(icon_ring, COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(icon_ring, 2, 0);
    lv_obj_set_style_radius(icon_ring, 43, 0);
    lv_obj_set_style_pad_all(icon_ring, 0, 0);
    lv_obj_clear_flag(icon_ring, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *lock = lv_img_create(icon_ring);
    lv_img_set_src(lock, &icon_secure);
    lv_img_set_zoom(lock, 300);
    lv_obj_set_style_img_recolor(lock, COLOR_TEXT, 0);
    lv_obj_set_style_img_recolor_opa(lock, LV_OPA_COVER, 0);
    lv_obj_center(lock);

    lv_obj_t *body = lv_label_create(card);
    lv_label_set_text(body, "Transaction will be signed\noffline on this device.");
    lv_obj_set_style_text_color(body, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(body, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_align(body, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(body, LV_ALIGN_TOP_MID, 0, 132);

    lv_obj_t *cancel = lv_btn_create(card);
    lv_obj_set_size(cancel, BUTTON_W, BUTTON_H);
    lv_obj_align(cancel, LV_ALIGN_BOTTOM_LEFT, 24, -22);
    style_button(cancel, lv_color_hex(0x151515), COLOR_CARD_BORDER);
    lv_obj_add_event_cb(cancel, cancel_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *cancel_text = lv_label_create(cancel);
    lv_label_set_text(cancel_text, "CANCEL");
    lv_obj_set_style_text_color(cancel_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(cancel_text, &lv_font_montserrat_16, 0);
    lv_obj_center(cancel_text);

    lv_obj_t *confirm = lv_btn_create(card);
    lv_obj_set_size(confirm, BUTTON_W, BUTTON_H);
    lv_obj_align(confirm, LV_ALIGN_BOTTOM_RIGHT, -24, -22);
    style_button(confirm, COLOR_BITCOIN, COLOR_BITCOIN);
    lv_obj_set_flex_flow(confirm, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(confirm, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(confirm, 8, 0);
    lv_obj_add_event_cb(confirm, confirm_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *confirm_icon = lv_img_create(confirm);
    lv_img_set_src(confirm_icon, &icon_secure);
    lv_img_set_zoom(confirm_icon, 160);
    lv_obj_set_style_img_recolor(confirm_icon, COLOR_TEXT, 0);
    lv_obj_set_style_img_recolor_opa(confirm_icon, LV_OPA_COVER, 0);

    lv_obj_t *confirm_text = lv_label_create(confirm);
    lv_label_set_text(confirm_text, "CONFIRM & SIGN");
    lv_obj_set_style_text_color(confirm_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(confirm_text, &lv_font_montserrat_16, 0);

    lv_scr_load(scr);
}
