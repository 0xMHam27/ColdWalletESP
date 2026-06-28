#include "signed_tx_qr_screen.h"

#include <string.h>

#include "dashboard.h"
#include "extra/libs/qrcode/lv_qrcode.h"
#include "raw_tx_screen.h"
#include "tx_history.h"
#include "wallet/tx_context.h"

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_SUCCESS       lv_color_hex(0x35D07F)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_BACK_BTN      lv_color_hex(0xB0B0B0)

#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define QR_SIZE             220
#define QR_PAD              14
#define ACTION_BTN_W        ((SCREEN_W * 45) / 100)
#define ACTION_BTN_H        54
#define ACTION_BTN_GAP      12

static void finish_and_clear(void)
{
    tx_context_clear();
    dashboard_create();
}

static void back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    finish_and_clear();
}

static void done_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    finish_and_clear();
}

static void show_raw_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    raw_tx_screen_create();
}

void signed_tx_qr_screen_show_failure(const char *message)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "Signing Failed");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -36);

    lv_obj_t *body = lv_label_create(scr);
    lv_label_set_text(body, (message != NULL && message[0] != '\0') ?
                      message : "No signed transaction QR was created.");
    lv_obj_set_style_text_color(body, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(body, &lv_font_montserrat_16, 0);
    lv_obj_align(body, LV_ALIGN_CENTER, 0, 2);

    lv_obj_t *done = lv_btn_create(scr);
    lv_obj_set_size(done, 240, 52);
    lv_obj_align(done, LV_ALIGN_BOTTOM_MID, 0, -28);
    lv_obj_set_style_bg_color(done, COLOR_BITCOIN, 0);
    lv_obj_set_style_bg_opa(done, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(done, 0, 0);
    lv_obj_set_style_shadow_width(done, 0, 0);
    lv_obj_set_style_radius(done, 8, 0);
    lv_obj_add_event_cb(done, done_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *done_text = lv_label_create(done);
    lv_label_set_text(done_text, "DONE");
    lv_obj_set_style_text_color(done_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(done_text, &lv_font_montserrat_16, 0);
    lv_obj_center(done_text);

    lv_scr_load(scr);
}

void signed_tx_qr_screen_create(void)
{
    tx_context_t tx_ctx;
    const char *qr_payload = NULL;
    bool valid_signed_tx = tx_context_get(&tx_ctx) &&
                           tx_ctx.signed_status &&
                           tx_ctx.signed_tx_hex[0] != '\0' &&
                           strlen(tx_ctx.signed_tx_hex) > 10;

    if (valid_signed_tx) {
        qr_payload = tx_ctx.signed_tx_hex;
    } else {
        signed_tx_qr_screen_show_failure(NULL);
        return;
    }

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

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "SIGNED TRANSACTION");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t *qr_box = lv_obj_create(scr);
    lv_obj_set_size(qr_box, QR_SIZE + QR_PAD * 2, QR_SIZE + QR_PAD * 2);
    lv_obj_align(qr_box, LV_ALIGN_TOP_MID, 0, 72);
    lv_obj_set_style_bg_color(qr_box, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(qr_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(qr_box, COLOR_TEXT, 0);
    lv_obj_set_style_border_width(qr_box, 1, 0);
    lv_obj_set_style_radius(qr_box, 8, 0);
    lv_obj_set_style_pad_all(qr_box, 0, 0);
    lv_obj_clear_flag(qr_box, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *qr = lv_qrcode_create(qr_box, QR_SIZE,
                                    lv_color_hex(0x000000),
                                    lv_color_hex(0xFFFFFF));
    if (qr != NULL &&
        lv_qrcode_update(qr, qr_payload, strlen(qr_payload)) == LV_RES_OK) {
        lv_obj_center(qr);
    } else {
        lv_obj_t *error = lv_label_create(qr_box);
        lv_label_set_text(error, "QR unavailable");
        lv_obj_set_style_text_color(error, lv_color_hex(0x000000), 0);
        lv_obj_set_style_text_font(error, &lv_font_montserrat_16, 0);
        lv_obj_center(error);
    }

    lv_obj_t *verified = lv_label_create(scr);
    lv_label_set_text(verified, LV_SYMBOL_OK " Signature Verified");
    lv_obj_set_style_text_color(verified, COLOR_SUCCESS, 0);
    lv_obj_set_style_text_font(verified, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_align(verified, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align_to(verified, qr_box, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);

    lv_obj_t *nonce = lv_label_create(scr);
    lv_label_set_text_fmt(nonce, "Nonce : %s",
                          tx_ctx.nonce[0] != '\0' ? tx_ctx.nonce : "0");
    lv_obj_set_style_text_color(nonce, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(nonce, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_align(nonce, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align_to(nonce, verified, LV_ALIGN_OUT_BOTTOM_MID, 0, 6);

    lv_obj_t *chain = lv_label_create(scr);
    lv_label_set_text(chain, "Chain : BNB Mainnet");
    lv_obj_set_style_text_color(chain, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(chain, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_align(chain, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align_to(chain, nonce, LV_ALIGN_OUT_BOTTOM_MID, 0, 3);

    lv_obj_t *show_raw = lv_btn_create(scr);
    lv_obj_set_size(show_raw, ACTION_BTN_W, ACTION_BTN_H);
    lv_obj_align(show_raw, LV_ALIGN_BOTTOM_MID,
                 -(ACTION_BTN_W / 2 + ACTION_BTN_GAP / 2), -28);
    lv_obj_set_style_bg_color(show_raw, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(show_raw, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(show_raw, COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(show_raw, 1, 0);
    lv_obj_set_style_shadow_width(show_raw, 0, 0);
    lv_obj_set_style_radius(show_raw, 8, 0);
    lv_obj_add_event_cb(show_raw, show_raw_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *show_raw_text = lv_label_create(show_raw);
    lv_label_set_text(show_raw_text, "SHOW RAW TX");
    lv_obj_set_style_text_color(show_raw_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(show_raw_text, &lv_font_montserrat_14, 0);
    lv_obj_center(show_raw_text);

    lv_obj_t *done = lv_btn_create(scr);
    lv_obj_set_size(done, ACTION_BTN_W, ACTION_BTN_H);
    lv_obj_align(done, LV_ALIGN_BOTTOM_MID,
                 ACTION_BTN_W / 2 + ACTION_BTN_GAP / 2, -28);
    lv_obj_set_style_bg_color(done, COLOR_BITCOIN, 0);
    lv_obj_set_style_bg_opa(done, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(done, 0, 0);
    lv_obj_set_style_shadow_width(done, 0, 0);
    lv_obj_set_style_radius(done, 8, 0);
    lv_obj_add_event_cb(done, done_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *done_text = lv_label_create(done);
    lv_label_set_text(done_text, "DONE");
    lv_obj_set_style_text_color(done_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(done_text, &lv_font_montserrat_16, 0);
    lv_obj_center(done_text);

    tx_history_record_exported(&tx_ctx);

    lv_scr_load(scr);
}
