#include "review_transaction_screen.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "confirmation_screen.h"
#include "send_screen.h"
#include "icon_securesend.h"
#include "wallet/tx_context.h"

#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_ROW_SEP       lv_color_hex(0x303030)
#define COLOR_TEXT          lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM      lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_BACK_BTN      lv_color_hex(0xB0B0B0)

#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define CARD_X              24
#define CARD_Y              74
#define CARD_W              752
#define CARD_H              332
#define ROW_X               28
#define ROW_W               696
#define ROW_H               28
#define ROW_LABEL_W         220

static void make_transparent(lv_obj_t *obj)
{
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

static void back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    send_screen_create();
}

static void confirm_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    confirmation_screen_create();
}

static void add_separator(lv_obj_t *parent, int y)
{
    lv_obj_t *sep = lv_obj_create(parent);
    lv_obj_remove_style_all(sep);
    lv_obj_set_size(sep, ROW_W, 1);
    lv_obj_set_pos(sep, ROW_X, y);
    lv_obj_set_style_bg_color(sep, COLOR_ROW_SEP, 0);
    lv_obj_set_style_bg_opa(sep, LV_OPA_COVER, 0);
}

static lv_obj_t *add_row(lv_obj_t *parent, int y, const char *label_text)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, ROW_W, ROW_H);
    lv_obj_set_pos(row, ROW_X, y);
    make_transparent(row);

    lv_obj_t *label = lv_label_create(row);
    lv_label_set_text(label, label_text);
    lv_obj_set_style_text_color(label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
    lv_obj_align(label, LV_ALIGN_LEFT_MID, 0, 0);

    return row;
}

static void add_value(lv_obj_t *row, const char *text, lv_color_t color)
{
    lv_obj_t *value = lv_label_create(row);
    lv_label_set_text(value, text);
    lv_obj_set_style_text_color(value, color, 0);
    lv_obj_set_style_text_font(value, &lv_font_montserrat_16, 0);
    lv_label_set_long_mode(value, LV_LABEL_LONG_DOT);
    lv_obj_set_width(value, ROW_W - ROW_LABEL_W);
    lv_obj_align(value, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_RIGHT, 0);
}

static void add_to_value(lv_obj_t *row, const tx_context_t *ctx)
{
    lv_obj_t *name = lv_label_create(row);
    lv_label_set_text(name, ctx->recipient_name);
    lv_obj_set_style_text_color(name, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(name, &lv_font_montserrat_16, 0);
    lv_label_set_long_mode(name, LV_LABEL_LONG_DOT);
    lv_obj_set_width(name, ROW_W - ROW_LABEL_W);
    lv_obj_align(name, LV_ALIGN_TOP_RIGHT, 0, 1);
    lv_obj_set_style_text_align(name, LV_TEXT_ALIGN_RIGHT, 0);

    lv_obj_t *address = lv_label_create(row);
    lv_label_set_text(address, ctx->recipient_address);
    lv_obj_set_style_text_color(address, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(address, &lv_font_montserrat_12, 0);
    lv_label_set_long_mode(address, LV_LABEL_LONG_DOT);
    lv_obj_set_width(address, ROW_W - ROW_LABEL_W - 30);
    lv_obj_align(address, LV_ALIGN_BOTTOM_RIGHT, -30, -1);
    lv_obj_set_style_text_align(address, LV_TEXT_ALIGN_RIGHT, 0);

    lv_obj_t *copy = lv_label_create(row);
    lv_label_set_text(copy, LV_SYMBOL_COPY);
    lv_obj_set_style_text_color(copy, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(copy, &lv_font_montserrat_18, 0);
    lv_obj_align(copy, LV_ALIGN_BOTTOM_RIGHT, 0, -1);
}

void review_transaction_screen_create(void)
{
    tx_context_t tx_ctx;
    char amount_text[32];

    if (!tx_context_get(&tx_ctx)) {
        send_screen_create();
        return;
    }

    snprintf(amount_text, sizeof(amount_text), "%s BNB", tx_ctx.amount);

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
    lv_obj_set_pos(card, CARD_X, CARD_Y);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, 8, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(card);
    lv_label_set_text(title, "REVIEW TRANSACTION");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_18, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 16);

    add_separator(card, 40);

    lv_obj_t *row = add_row(card, 44, "From");
    add_value(row, "My Cold Wallet", COLOR_TEXT);
    add_separator(card, 78);

    row = add_row(card, 82, "To");
    add_to_value(row, &tx_ctx);
    add_separator(card, 124);

    row = add_row(card, 126, "Amount");
    add_value(row, amount_text, COLOR_TEXT);
    add_separator(card, 156);

    row = add_row(card, 160, "Nonce");
    add_value(row, tx_ctx.nonce, COLOR_TEXT);
    add_separator(card, 190);

    row = add_row(card, 194, "Gas Price");
    add_value(row, tx_ctx.gas_price_wei, COLOR_TEXT);
    add_separator(card, 224);

    row = add_row(card, 228, "Gas Limit");
    add_value(row, tx_ctx.gas_limit, COLOR_TEXT);
    add_separator(card, 258);

    row = add_row(card, 262, "Chain ID");
    add_value(row, tx_ctx.chain_id, COLOR_TEXT);
    add_separator(card, 292);

    row = add_row(card, 296, "Estimated Fee");
    add_value(row, tx_ctx.fee, COLOR_TEXT);

    lv_obj_t *confirm = lv_btn_create(scr);
    lv_obj_set_size(confirm, CARD_W, 52);
    lv_obj_set_pos(confirm, CARD_X, SCREEN_H - 64);
    lv_obj_set_style_bg_color(confirm, COLOR_BITCOIN, 0);
    lv_obj_set_style_bg_opa(confirm, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(confirm, 8, 0);
    lv_obj_set_style_border_width(confirm, 0, 0);
    lv_obj_set_style_shadow_width(confirm, 0, 0);
    lv_obj_set_flex_flow(confirm, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(confirm, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(confirm, 10, 0);
    lv_obj_add_event_cb(confirm, confirm_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *confirm_icon = lv_img_create(confirm);
    lv_img_set_src(confirm_icon, &icon_securesend);
    lv_img_set_zoom(confirm_icon, 192);
    lv_obj_set_style_img_recolor(confirm_icon, COLOR_TEXT, 0);
    lv_obj_set_style_img_recolor_opa(confirm_icon, LV_OPA_COVER, 0);

    lv_obj_t *confirm_text = lv_label_create(confirm);
    lv_label_set_text(confirm_text, "CONFIRM TRANSACTION");
    lv_obj_set_style_text_color(confirm_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(confirm_text, &lv_font_montserrat_18, 0);

    lv_scr_load(scr);
}
