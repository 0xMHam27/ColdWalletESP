#include "address_book_screen.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "add_address_screen.h"
#include "edit_address_screen.h"
#include "send_screen.h"
#include "settings_screen.h"
#include "wallet/address_book.h"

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
#define CARD_X              32
#define CARD_W              736
#define CARD_H              64
#define CARD_GAP            12
#define LIST_Y              76

static address_book_mode_t s_mode = ADDRESS_BOOK_MODE_MANAGE;

static void short_address(const char address[43], char out[16])
{
    size_t len = strnlen(address, 43);

    if (len <= 12) {
        snprintf(out, 16, "%s", address);
        return;
    }

    snprintf(out, 16, "%.6s...%.4s", address, &address[len - 4]);
}

static void back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (s_mode == ADDRESS_BOOK_MODE_PICKER) {
        send_screen_create();
        return;
    }

    settings_screen_create();
}

static void add_new_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    add_address_screen_create();
}

static void contact_click_cb(lv_event_t *e)
{
    uint8_t idx = (uint8_t)(uintptr_t)lv_event_get_user_data(e);

    if (s_mode == ADDRESS_BOOK_MODE_MANAGE) {
        edit_address_screen_create(idx);
        return;
    }

    send_screen_select_contact(idx);
    send_screen_create();
}

static void create_contact_card(lv_obj_t *parent, uint8_t idx, const contact_t *contact)
{
    char display_address[16];
    int y = LIST_Y + idx * (CARD_H + CARD_GAP);

    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_size(card, CARD_W, CARD_H);
    lv_obj_set_pos(card, CARD_X, y);
    lv_obj_set_style_bg_color(card, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, contact->favorite ? COLOR_BITCOIN : COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, 8, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(card, contact_click_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)idx);

    if (contact->favorite) {
        lv_obj_t *fav = lv_label_create(card);
        lv_label_set_text(fav, LV_SYMBOL_OK);
        lv_obj_set_style_text_color(fav, COLOR_BITCOIN, 0);
        lv_obj_set_style_text_font(fav, &lv_font_montserrat_16, 0);
        lv_obj_align(fav, LV_ALIGN_LEFT_MID, 18, 0);
        lv_obj_add_flag(fav, LV_OBJ_FLAG_EVENT_BUBBLE);
    }

    lv_obj_t *name = lv_label_create(card);
    lv_label_set_text(name, contact->name);
    lv_obj_set_style_text_color(name, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(name, &lv_font_montserrat_16, 0);
    lv_obj_align(name, LV_ALIGN_TOP_LEFT, contact->favorite ? 54 : 28, 12);
    lv_obj_add_flag(name, LV_OBJ_FLAG_EVENT_BUBBLE);

    short_address(contact->address, display_address);
    lv_obj_t *address = lv_label_create(card);
    lv_label_set_text(address, display_address);
    lv_obj_set_style_text_color(address, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(address, &lv_font_montserrat_12, 0);
    lv_obj_align(address, LV_ALIGN_TOP_LEFT, contact->favorite ? 54 : 28, 36);
    lv_obj_add_flag(address, LV_OBJ_FLAG_EVENT_BUBBLE);

    if (contact->favorite) {
        lv_obj_t *badge = lv_label_create(card);
        lv_label_set_text(badge, "DEFAULT");
        lv_obj_set_style_text_color(badge, COLOR_TEXT, 0);
        lv_obj_set_style_text_font(badge, &lv_font_montserrat_12, 0);
        lv_obj_set_style_bg_color(badge, lv_color_hex(0x3A3A3A), 0);
        lv_obj_set_style_bg_opa(badge, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(badge, 4, 0);
        lv_obj_set_style_pad_left(badge, 8, 0);
        lv_obj_set_style_pad_right(badge, 8, 0);
        lv_obj_set_style_pad_top(badge, 4, 0);
        lv_obj_set_style_pad_bottom(badge, 4, 0);
        lv_obj_align(badge, LV_ALIGN_TOP_RIGHT, -54, 13);
        lv_obj_add_flag(badge, LV_OBJ_FLAG_EVENT_BUBBLE);
    }

    lv_obj_t *chevron = lv_label_create(card);
    lv_label_set_text(chevron, LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_color(chevron, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(chevron, &lv_font_montserrat_20, 0);
    lv_obj_align(chevron, LV_ALIGN_RIGHT_MID, -18, 0);
    lv_obj_add_flag(chevron, LV_OBJ_FLAG_EVENT_BUBBLE);
}

address_book_mode_t address_book_screen_current_mode(void)
{
    return s_mode;
}

void address_book_screen_create(address_book_mode_t mode)
{
    s_mode = mode;

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    address_book_init();

    lv_obj_t *back = lv_label_create(scr);
    lv_label_set_text(back, LV_SYMBOL_LEFT " BACK");
    lv_obj_set_style_text_color(back, COLOR_BACK_BTN, 0);
    lv_obj_set_style_text_font(back, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(back, MARGIN_X, 18);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, back_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "ADDRESS BOOK");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t *add_btn = lv_obj_create(scr);
    lv_obj_set_size(add_btn, 112, 34);
    lv_obj_align(add_btn, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 12);
    lv_obj_set_style_bg_opa(add_btn, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(add_btn, COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(add_btn, 1, 0);
    lv_obj_set_style_radius(add_btn, 6, 0);
    lv_obj_set_style_pad_all(add_btn, 0, 0);
    lv_obj_clear_flag(add_btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(add_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(add_btn, add_new_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *add_label = lv_label_create(add_btn);
    lv_label_set_text(add_label, LV_SYMBOL_PLUS " ADD NEW");
    lv_obj_set_style_text_color(add_label, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(add_label, &lv_font_montserrat_12, 0);
    lv_obj_center(add_label);
    lv_obj_add_flag(add_label, LV_OBJ_FLAG_EVENT_BUBBLE);

    uint8_t count = address_book_count();
    for (uint8_t i = 0; i < count && i < MAX_CONTACTS; i++) {
        contact_t contact;
        if (address_book_get(i, &contact)) {
            create_contact_card(scr, i, &contact);
        }
    }

    if (count == 0) {
        lv_obj_t *empty = lv_obj_create(scr);
        lv_obj_set_size(empty, CARD_W, CARD_H);
        lv_obj_set_pos(empty, CARD_X, LIST_Y);
        lv_obj_set_style_bg_color(empty, COLOR_CARD_BG, 0);
        lv_obj_set_style_bg_opa(empty, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(empty, COLOR_CARD_BORDER, 0);
        lv_obj_set_style_border_width(empty, 1, 0);
        lv_obj_set_style_radius(empty, 8, 0);
        lv_obj_set_style_pad_all(empty, 0, 0);
        lv_obj_clear_flag(empty, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_t *empty_label = lv_label_create(empty);
        lv_label_set_text(empty_label, "No contacts saved");
        lv_obj_set_style_text_color(empty_label, COLOR_TEXT_DIM, 0);
        lv_obj_set_style_text_font(empty_label, &lv_font_montserrat_16, 0);
        lv_obj_center(empty_label);
    }

    lv_scr_load(scr);
}
