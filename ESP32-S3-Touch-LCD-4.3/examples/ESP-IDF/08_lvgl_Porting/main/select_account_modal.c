#include "select_account_modal.h"

#include <string.h>

#include "switch_account_loader.h"
#include "wallet/account_manager.h"
#include "wallet/address_context.h"

#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_ROW_BG        lv_color_hex(0x151515)

#define MODAL_W             560
#define MODAL_H             330
#define ROW_W               500
#define ROW_H               76
#define ETH_ADDRESS_LEN     43

typedef struct
{
    lv_obj_t *modal;
    lv_obj_t *info_popup;
} select_account_modal_ctx_t;

static select_account_modal_ctx_t s_ctx;

static void close_info_popup(void)
{
    if (s_ctx.info_popup != NULL) {
        lv_obj_del(s_ctx.info_popup);
        s_ctx.info_popup = NULL;
    }
}

static void select_account_modal_close(void)
{
    close_info_popup();
    if (s_ctx.modal != NULL) {
        lv_obj_del(s_ctx.modal);
    }
    memset(&s_ctx, 0, sizeof(s_ctx));
}

static void cancel_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    select_account_modal_close();
}

static void info_ok_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    select_account_modal_close();
}

static void show_info_popup(const char *title_text, const char *message_text)
{
    close_info_popup();

    s_ctx.info_popup = lv_obj_create(lv_scr_act());
    lv_obj_set_size(s_ctx.info_popup, 360, 180);
    lv_obj_center(s_ctx.info_popup);
    lv_obj_set_style_bg_color(s_ctx.info_popup, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(s_ctx.info_popup, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_ctx.info_popup, 12, 0);
    lv_obj_set_style_border_color(s_ctx.info_popup, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(s_ctx.info_popup, 1, 0);
    lv_obj_set_style_pad_all(s_ctx.info_popup, 18, 0);
    lv_obj_clear_flag(s_ctx.info_popup, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(s_ctx.info_popup);
    lv_label_set_text(title, title_text);
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 6);

    lv_obj_t *message = lv_label_create(s_ctx.info_popup);
    lv_label_set_text(message, message_text);
    lv_obj_set_style_text_color(message, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(message, &lv_font_montserrat_16, 0);
    lv_obj_align(message, LV_ALIGN_CENTER, 0, 8);

    lv_obj_t *ok_btn = lv_btn_create(s_ctx.info_popup);
    lv_obj_set_size(ok_btn, 160, 42);
    lv_obj_align(ok_btn, LV_ALIGN_BOTTOM_MID, 0, -4);
    lv_obj_set_style_bg_color(ok_btn, COLOR_BITCOIN, 0);
    lv_obj_set_style_bg_opa(ok_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(ok_btn, 8, 0);
    lv_obj_set_style_border_width(ok_btn, 0, 0);
    lv_obj_set_style_shadow_width(ok_btn, 0, 0);
    lv_obj_add_event_cb(ok_btn, info_ok_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *ok_text = lv_label_create(ok_btn);
    lv_label_set_text(ok_text, "OK");
    lv_obj_set_style_text_color(ok_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(ok_text, &lv_font_montserrat_16, 0);
    lv_obj_center(ok_text);
}

static void select_account(account_type_t type)
{
    account_manager_load();

    if (account_manager_get_active() == type) {
        show_info_popup("Already Active", "OK");
        return;
    }

    account_manager_set_active(type);
    account_manager_save();
    select_account_modal_close();
    switch_account_loader_create();
}

static void bnb_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    select_account(ACCOUNT_BNB);
}

static void btc_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    select_account(ACCOUNT_BTC);
}

static lv_obj_t *create_account_row(lv_obj_t *parent, int y, const char *name,
                                    const char *detail, lv_event_cb_t cb)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, ROW_W, ROW_H);
    lv_obj_set_pos(row, 30, y);
    lv_obj_set_style_bg_color(row, COLOR_ROW_BG, 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(row, 8, 0);
    lv_obj_set_style_border_color(row, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(row, 1, 0);
    lv_obj_set_style_pad_all(row, 12, 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(row, cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *name_label = lv_label_create(row);
    lv_label_set_text(name_label, name);
    lv_obj_set_style_text_color(name_label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(name_label, &lv_font_montserrat_16, 0);
    lv_obj_align(name_label, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_add_flag(name_label, LV_OBJ_FLAG_EVENT_BUBBLE);

    lv_obj_t *detail_label = lv_label_create(row);
    lv_label_set_text(detail_label, detail);
    lv_obj_set_style_text_color(detail_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(detail_label, &lv_font_montserrat_14, 0);
    lv_obj_align(detail_label, LV_ALIGN_TOP_LEFT, 0, 28);
    lv_obj_add_flag(detail_label, LV_OBJ_FLAG_EVENT_BUBBLE);

    lv_obj_t *arrow = lv_label_create(row);
    lv_label_set_text(arrow, LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_color(arrow, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(arrow, &lv_font_montserrat_16, 0);
    lv_obj_align(arrow, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_add_flag(arrow, LV_OBJ_FLAG_EVENT_BUBBLE);

    return row;
}

void select_account_modal_create(void)
{
    char bnb_address[ETH_ADDRESS_LEN];
    const char *bnb_text = "No wallet initialized";

    select_account_modal_close();

    if (wallet_address_get_eth(bnb_address)) {
        bnb_text = bnb_address;
    }

    account_manager_load();

    s_ctx.modal = lv_obj_create(lv_scr_act());
    lv_obj_set_size(s_ctx.modal, MODAL_W, MODAL_H);
    lv_obj_center(s_ctx.modal);
    lv_obj_set_style_bg_color(s_ctx.modal, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(s_ctx.modal, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_ctx.modal, 12, 0);
    lv_obj_set_style_border_color(s_ctx.modal, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(s_ctx.modal, 1, 0);
    lv_obj_set_style_pad_all(s_ctx.modal, 18, 0);
    lv_obj_clear_flag(s_ctx.modal, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(s_ctx.modal);
    lv_label_set_text(title, "Select Account");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 0);

    create_account_row(s_ctx.modal, 54, "BNB Smart Chain", bnb_text, bnb_click_cb);
    create_account_row(s_ctx.modal, 142, "Bitcoin Native", "(Not created yet)", btc_click_cb);

    lv_obj_t *cancel_btn = lv_btn_create(s_ctx.modal);
    lv_obj_set_size(cancel_btn, 210, 46);
    lv_obj_align(cancel_btn, LV_ALIGN_BOTTOM_MID, 0, -4);
    lv_obj_set_style_bg_color(cancel_btn, COLOR_ROW_BG, 0);
    lv_obj_set_style_bg_opa(cancel_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(cancel_btn, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(cancel_btn, 1, 0);
    lv_obj_set_style_radius(cancel_btn, 8, 0);
    lv_obj_set_style_shadow_width(cancel_btn, 0, 0);
    lv_obj_add_event_cb(cancel_btn, cancel_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *cancel_text = lv_label_create(cancel_btn);
    lv_label_set_text(cancel_text, "CANCEL");
    lv_obj_set_style_text_color(cancel_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(cancel_text, &lv_font_montserrat_16, 0);
    lv_obj_center(cancel_text);
}
