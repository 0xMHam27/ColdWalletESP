#include "raw_tx_screen.h"

#include <stdio.h>
#include <string.h>

#include "signed_tx_qr_screen.h"
#include "wallet/tx_context.h"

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
#define RAW_CHUNK_LEN       80
#define BUTTON_W            180
#define BUTTON_H            52

static size_t s_raw_page;

static void back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    signed_tx_qr_screen_create();
}

static void prev_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);

    if (s_raw_page > 0) {
        s_raw_page--;
        raw_tx_screen_create();
    }
}

static void next_click_cb(lv_event_t *e)
{
    size_t total_pages = (size_t)lv_event_get_user_data(e);

    if (s_raw_page + 1U < total_pages) {
        s_raw_page++;
        raw_tx_screen_create();
    }
}

static void copy_chunk(char out[RAW_CHUNK_LEN + 1], const char *src,
                       size_t signed_len, size_t page)
{
    size_t start = page * RAW_CHUNK_LEN;
    size_t copy_len = 0;

    if (src == NULL || out == NULL || start >= signed_len) {
        out[0] = '\0';
        return;
    }

    copy_len = signed_len - start;
    if (copy_len > RAW_CHUNK_LEN) {
        copy_len = RAW_CHUNK_LEN;
    }
    memcpy(out, &src[start], copy_len);
    out[copy_len] = '\0';
}

static void style_button(lv_obj_t *button, lv_color_t bg, lv_color_t border)
{
    lv_obj_set_style_bg_color(button, bg, 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(button, border, 0);
    lv_obj_set_style_border_width(button, 1, 0);
    lv_obj_set_style_shadow_width(button, 0, 0);
    lv_obj_set_style_radius(button, 8, 0);
    lv_obj_set_style_pad_all(button, 0, 0);
    lv_obj_clear_flag(button, LV_OBJ_FLAG_SCROLLABLE);
}

static void set_button_disabled(lv_obj_t *button, bool disabled)
{
    if (disabled) {
        lv_obj_add_state(button, LV_STATE_DISABLED);
        lv_obj_clear_flag(button, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_opa(button, LV_OPA_40, LV_STATE_DISABLED);
        lv_obj_set_style_border_opa(button, LV_OPA_40, LV_STATE_DISABLED);
    }
}

void raw_tx_screen_create(void)
{
    tx_context_t tx_ctx;
    size_t signed_len;
    size_t total_pages;
    char part_text[48];
    char chunk[RAW_CHUNK_LEN + 1];

    if (!tx_context_get(&tx_ctx) ||
        !tx_ctx.signed_status ||
        tx_ctx.signed_tx_hex[0] == '\0') {
        signed_tx_qr_screen_create();
        return;
    }

    signed_len = strlen(tx_ctx.signed_tx_hex);
    total_pages = (signed_len + RAW_CHUNK_LEN - 1U) / RAW_CHUNK_LEN;
    if (total_pages == 0) {
        total_pages = 1;
    }
    if (s_raw_page >= total_pages) {
        s_raw_page = total_pages - 1U;
    }
    copy_chunk(chunk, tx_ctx.signed_tx_hex, signed_len, s_raw_page);
    snprintf(part_text, sizeof(part_text), "Part %u / %u",
             (unsigned int)(s_raw_page + 1U), (unsigned int)total_pages);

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
    lv_label_set_text(title, "RAW SIGNED TX");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t *part = lv_label_create(scr);
    lv_label_set_text(part, part_text);
    lv_obj_set_style_text_color(part, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(part, &lv_font_montserrat_18, 0);
    lv_obj_align(part, LV_ALIGN_TOP_MID, 0, 58);

    lv_obj_t *text_box = lv_obj_create(scr);
    lv_obj_set_size(text_box, 752, 190);
    lv_obj_set_pos(text_box, 24, 104);
    lv_obj_set_style_bg_color(text_box, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(text_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(text_box, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(text_box, 1, 0);
    lv_obj_set_style_radius(text_box, 8, 0);
    lv_obj_set_style_pad_all(text_box, 18, 0);
    lv_obj_set_scroll_dir(text_box, LV_DIR_VER);

    lv_obj_t *chunk_label = lv_label_create(text_box);
    lv_label_set_text(chunk_label, chunk);
    lv_obj_set_style_text_color(chunk_label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(chunk_label, &lv_font_montserrat_18, 0);
    lv_label_set_long_mode(chunk_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(chunk_label, 700);
    lv_obj_set_pos(chunk_label, 0, 0);

    lv_obj_t *prev = lv_btn_create(scr);
    lv_obj_set_size(prev, BUTTON_W, BUTTON_H);
    lv_obj_align(prev, LV_ALIGN_BOTTOM_MID, -110, -92);
    style_button(prev, COLOR_CARD_BG, COLOR_CARD_BORDER);
    lv_obj_add_event_cb(prev, prev_click_cb, LV_EVENT_CLICKED, NULL);
    set_button_disabled(prev, s_raw_page == 0);

    lv_obj_t *prev_text = lv_label_create(prev);
    lv_label_set_text(prev_text, "PREV");
    lv_obj_set_style_text_color(prev_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(prev_text, &lv_font_montserrat_16, 0);
    lv_obj_center(prev_text);

    lv_obj_t *next = lv_btn_create(scr);
    lv_obj_set_size(next, BUTTON_W, BUTTON_H);
    lv_obj_align(next, LV_ALIGN_BOTTOM_MID, 110, -92);
    style_button(next, COLOR_BITCOIN, COLOR_BITCOIN);
    lv_obj_add_event_cb(next, next_click_cb, LV_EVENT_CLICKED,
                        (void *)total_pages);
    set_button_disabled(next, s_raw_page + 1U >= total_pages);

    lv_obj_t *next_text = lv_label_create(next);
    lv_label_set_text(next_text, "NEXT");
    lv_obj_set_style_text_color(next_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(next_text, &lv_font_montserrat_16, 0);
    lv_obj_center(next_text);

    lv_obj_t *back_btn = lv_btn_create(scr);
    lv_obj_set_size(back_btn, 240, BUTTON_H);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_MID, 0, -24);
    style_button(back_btn, COLOR_CARD_BG, COLOR_BITCOIN);
    lv_obj_add_event_cb(back_btn, back_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *back_text = lv_label_create(back_btn);
    lv_label_set_text(back_text, "BACK");
    lv_obj_set_style_text_color(back_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(back_text, &lv_font_montserrat_16, 0);
    lv_obj_center(back_text);

    lv_scr_load(scr);
}
