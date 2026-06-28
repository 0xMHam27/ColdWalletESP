/*
 * send_screen.c — Send Screen (Phase 3.1D-A, Final)
 *
 * Offline BNB send form with address/amount inputs, nonce selector,
 * fee, total, and sign action.
 *
 * Layout:
 *   Top Bar:  < BACK | SEND BNB | battery
 *   Form:     Recipient, Amount, Nonce, Fee, Total, Cancel, Sign
 */

#include "send_screen.h"
#include "address_book_screen.h"
#include "review_transaction_screen.h"
#include "dashboard.h"
#include "icon_securesend.h"
#include "wallet/address_book.h"
#include "wallet/account_manager.h"
#include "wallet/tx_context.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include <stdint.h>

#define ALPHA_TEST_MODE 0

static const char *TAG = "send";

/* ---- Colors ---- */
#define COLOR_SCREEN_BG     lv_color_hex(0x0A0A0A)
#define COLOR_CARD_BG       lv_color_hex(0x1E1E1E)
#define COLOR_CARD_BORDER   lv_color_hex(0x2A2A2A)
#define COLOR_TEXT           lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_DIM       lv_color_hex(0xA0A0A0)
#define COLOR_BITCOIN        lv_color_hex(0xF7931A)
#define COLOR_BACK_BTN       lv_color_hex(0xB0B0B0)
#define COLOR_INPUT_BG       lv_color_hex(0x1E1E1E)
#define COLOR_INPUT_BORDER   lv_color_hex(0x2A2A2A)

/* ---- Layout ---- */
#define SCREEN_W            800
#define SCREEN_H            480
#define MARGIN_X            16
#define TOP_BAR_H           50
#define NAV_H               80
#define FORM_X              100
#define FORM_W              600
#define INPUT_H             44
#define LABEL_GAP           6
#define FIELD_GAP           14
#define ROW_GAP             10
#define TX_GAS_LIMIT        21000ULL
#define TX_GAS_PRICE_WEI    3000000000ULL
#define TX_FEE_WEI          (TX_GAS_LIMIT * TX_GAS_PRICE_WEI)
#define WEI_PER_BNB         1000000000000000000ULL

/* ---- Context ---- */
typedef struct {
    lv_obj_t *keyboard;
    lv_obj_t *active_ta;
    lv_obj_t *addr_input;
    lv_obj_t *amt_input;
    lv_obj_t *asset_btn;
    lv_obj_t *asset_label;
    lv_obj_t *asset_dropdown;
    lv_obj_t *total_value;
    lv_obj_t *fee_value;
    lv_obj_t *nonce_value;
    lv_obj_t *toast;
} send_ctx_t;

static send_ctx_t s_ctx;
static char s_selected_contact_name[32];
static char s_selected_contact_address[43];
static char s_manual_address[43];
static char s_amount[17] = "0.00001";
static char s_selected_asset[8] = "BNB";
static uint32_t s_selected_nonce;
static bool s_has_selected_contact;
static bool s_addr_programmatic_update;

/* ---- Helper ---- */
static void make_transparent(lv_obj_t *obj)
{
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_pad_left(obj, 0, 0);
    lv_obj_set_style_pad_right(obj, 0, 0);
    lv_obj_set_style_pad_top(obj, 0, 0);
    lv_obj_set_style_pad_bottom(obj, 0, 0);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

static bool strict_address_valid(const char *address)
{
#if ALPHA_TEST_MODE
    return address != NULL && strlen(address) > 0;
#else
    if (address == NULL ||
        strlen(address) != 42 ||
        strncmp(address, "0x", 2) != 0) {
        return false;
    }

    for (size_t i = 2; i < 42; i++) {
        char c = address[i];
        if (!((c >= '0' && c <= '9') ||
              (c >= 'a' && c <= 'f') ||
              (c >= 'A' && c <= 'F'))) {
            return false;
        }
    }

    return true;
#endif
}

static bool mul_u64(uint64_t a, uint64_t b, uint64_t *out)
{
    if (out == NULL || (a != 0U && b > UINT64_MAX / a)) {
        return false;
    }

    *out = a * b;
    return true;
}

static bool add_u64(uint64_t a, uint64_t b, uint64_t *out)
{
    if (out == NULL || UINT64_MAX - a < b) {
        return false;
    }

    *out = a + b;
    return true;
}

static bool parse_bnb_amount_wei(const char *amount, uint64_t *out)
{
    uint64_t whole = 0;
    uint64_t fraction = 0;
    uint64_t scale = WEI_PER_BNB / 10ULL;
    bool seen_digit = false;
    bool seen_dot = false;

    if (amount == NULL || out == NULL || amount[0] == '\0') {
        return false;
    }

    for (size_t i = 0; amount[i] != '\0'; i++) {
        char c = amount[i];

        if (c == '.') {
            if (seen_dot) {
                return false;
            }
            seen_dot = true;
            continue;
        }

        if (c < '0' || c > '9') {
            return false;
        }

        seen_digit = true;
        if (!seen_dot) {
            if (whole > (UINT64_MAX - (uint64_t)(c - '0')) / 10ULL) {
                return false;
            }
            whole = whole * 10ULL + (uint64_t)(c - '0');
        } else if (scale > 0U) {
            fraction += (uint64_t)(c - '0') * scale;
            scale /= 10ULL;
        }
    }

    if (!seen_digit || whole > UINT64_MAX / WEI_PER_BNB ||
        !mul_u64(whole, WEI_PER_BNB, out) ||
        !add_u64(*out, fraction, out)) {
        return false;
    }

    return true;
}

static void wei_to_bnb_text(uint64_t wei, char *out, size_t out_len)
{
    uint64_t whole;
    uint64_t fraction;
    uint64_t divisor = 100000000000000000ULL;
    char frac[19];
    size_t frac_len = 18;

    if (out == NULL || out_len == 0U) {
        return;
    }

    whole = wei / WEI_PER_BNB;
    fraction = wei % WEI_PER_BNB;

    for (size_t i = 0; i < 18U; i++) {
        frac[i] = (char)('0' + (fraction / divisor) % 10ULL);
        divisor /= 10ULL;
    }
    frac[18] = '\0';

    while (frac_len > 6U && frac[frac_len - 1U] == '0') {
        frac_len--;
    }
    frac[frac_len] = '\0';

    snprintf(out, out_len, "%llu.%s BNB",
             (unsigned long long)whole, frac);
}

#if !ALPHA_TEST_MODE
static bool alpha_amount_valid(const char *amount)
{
    bool seen_digit = false;
    bool seen_nonzero = false;
    bool seen_dot = false;

    if (amount == NULL || amount[0] == '\0') {
        return false;
    }

    for (size_t i = 0; amount[i] != '\0'; i++) {
        char c = amount[i];

        if (c == '.') {
            if (seen_dot) {
                return false;
            }
            seen_dot = true;
            continue;
        }

        if (c < '0' || c > '9') {
            return false;
        }

        seen_digit = true;
        if (c != '0') {
            seen_nonzero = true;
        }
    }

    return seen_digit && seen_nonzero;
}
#endif

static void toast_hide_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    if (s_ctx.toast) {
        lv_obj_add_flag(s_ctx.toast, LV_OBJ_FLAG_HIDDEN);
    }
}

static void show_send_toast(const char *message, uint32_t duration_ms)
{
    lv_timer_t *timer;

    if (s_ctx.toast == NULL) {
        return;
    }

    lv_label_set_text(s_ctx.toast, message);
    lv_obj_clear_flag(s_ctx.toast, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_ctx.toast);

    timer = lv_timer_create(toast_hide_cb, duration_ms, NULL);
    lv_timer_set_repeat_count(timer, 1);
}

/* ---- Update total based on amount + token ---- */
static void update_total(void)
{
    const char *amount = lv_textarea_get_text(s_ctx.amt_input);
    uint64_t amount_wei;
    uint64_t total_wei;
    char fee_buf[32];
    char total_buf[32];

    wei_to_bnb_text(TX_FEE_WEI, fee_buf, sizeof(fee_buf));
    lv_label_set_text(s_ctx.fee_value, fee_buf);

    if (parse_bnb_amount_wei(amount, &amount_wei) &&
        add_u64(amount_wei, TX_FEE_WEI, &total_wei)) {
        wei_to_bnb_text(total_wei, total_buf, sizeof(total_buf));
        lv_label_set_text(s_ctx.total_value, total_buf);
    } else {
        lv_label_set_text(s_ctx.total_value, "--");
    }
}

static void update_nonce_display(void)
{
    if (s_ctx.nonce_value != NULL) {
        lv_label_set_text_fmt(s_ctx.nonce_value, "%lu",
                              (unsigned long)s_selected_nonce);
    }
}

static const char *asset_option_at(size_t index)
{
    static const char *bnb_assets[] = { "BNB", "BTC.B", "USDT" };
    static const char *btc_assets[] = { "BTC" };
    account_type_t active = account_manager_get_active();

    if (active == ACCOUNT_BTC) {
        return index < (sizeof(btc_assets) / sizeof(btc_assets[0])) ?
               btc_assets[index] : NULL;
    }

    return index < (sizeof(bnb_assets) / sizeof(bnb_assets[0])) ?
           bnb_assets[index] : NULL;
}

static size_t asset_option_count(void)
{
    if (account_manager_get_active() == ACCOUNT_BTC) {
        return 1U;
    }

    return 3U;
}

static void update_asset_label(void)
{
    if (s_ctx.asset_label != NULL) {
        lv_label_set_text_fmt(s_ctx.asset_label, "%s " LV_SYMBOL_DOWN,
                              s_selected_asset);
    }
}

static void asset_item_click_cb(lv_event_t *e)
{
    const char *asset = (const char *)lv_event_get_user_data(e);

    if (asset != NULL) {
        snprintf(s_selected_asset, sizeof(s_selected_asset), "%s", asset);
        update_asset_label();
    }

    if (s_ctx.asset_dropdown != NULL) {
        lv_obj_add_flag(s_ctx.asset_dropdown, LV_OBJ_FLAG_HIDDEN);
    }
}

static void asset_btn_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);

    if (s_ctx.asset_dropdown == NULL) {
        return;
    }

    if (lv_obj_has_flag(s_ctx.asset_dropdown, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_clear_flag(s_ctx.asset_dropdown, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(s_ctx.asset_dropdown);
    } else {
        lv_obj_add_flag(s_ctx.asset_dropdown, LV_OBJ_FLAG_HIDDEN);
    }
}

static void nonce_minus_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (s_selected_nonce > 0U) {
        s_selected_nonce--;
        update_nonce_display();
    }
}

static void nonce_plus_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    if (s_selected_nonce < UINT32_MAX) {
        s_selected_nonce++;
        update_nonce_display();
    }
}

/* ---- Keyboard events ---- */
static void keyboard_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_READY) {
        ESP_LOGI(TAG, "[SEND] Keyboard confirmed");
        if (s_ctx.keyboard) {
            lv_obj_add_flag(s_ctx.keyboard, LV_OBJ_FLAG_HIDDEN);
        }
        update_total();
    } else if (code == LV_EVENT_CANCEL) {
        ESP_LOGI(TAG, "[SEND] Keyboard cancelled");
        if (s_ctx.keyboard) {
            lv_obj_add_flag(s_ctx.keyboard, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

/* ---- Text area events ---- */
static void ta_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *ta = lv_event_get_target(e);

    if (code == LV_EVENT_FOCUSED) {
        ESP_LOGI(TAG, "[SEND] Text area focused");
        s_ctx.active_ta = ta;
        if (s_ctx.keyboard == NULL) {
            s_ctx.keyboard = lv_keyboard_create(lv_scr_act());
            lv_obj_set_size(s_ctx.keyboard, SCREEN_W, 200);
            lv_obj_align(s_ctx.keyboard, LV_ALIGN_BOTTOM_MID, 0, -NAV_H);
            lv_obj_set_style_bg_color(s_ctx.keyboard, lv_color_hex(0x2A2A2A), 0);
            lv_obj_set_style_bg_opa(s_ctx.keyboard, LV_OPA_COVER, 0);
            lv_keyboard_set_textarea(s_ctx.keyboard, ta);
            lv_obj_add_event_cb(s_ctx.keyboard, keyboard_event_cb, LV_EVENT_ALL, NULL);
        } else {
            lv_obj_clear_flag(s_ctx.keyboard, LV_OBJ_FLAG_HIDDEN);
            lv_keyboard_set_textarea(s_ctx.keyboard, ta);
        }
    }
}

/* ---- Amount text changed ---- */
static void amt_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_VALUE_CHANGED) {
        const char *text = lv_textarea_get_text(s_ctx.amt_input);
        if (text != NULL) {
            snprintf(s_amount, sizeof(s_amount), "%s", text);
        }
        update_total();
    }
}

static void addr_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_FOCUSED && s_has_selected_contact) {
        s_has_selected_contact = false;
        snprintf(s_manual_address, sizeof(s_manual_address), "%s", s_selected_contact_address);
        send_screen_create();
        return;
    }

    if (code == LV_EVENT_VALUE_CHANGED && !s_addr_programmatic_update) {
        const char *text = lv_textarea_get_text(s_ctx.addr_input);

        if (text != NULL) {
            snprintf(s_manual_address, sizeof(s_manual_address), "%s", text);
        }
        s_has_selected_contact = false;
    }
}

void send_screen_select_contact(uint8_t idx)
{
    contact_t contact;

    address_book_init();
    if (!address_book_get(idx, &contact)) {
        s_has_selected_contact = false;
        memset(s_selected_contact_name, 0, sizeof(s_selected_contact_name));
        memset(s_selected_contact_address, 0, sizeof(s_selected_contact_address));
        return;
    }

    snprintf(s_selected_contact_name, sizeof(s_selected_contact_name), "%s", contact.name);
    snprintf(s_selected_contact_address, sizeof(s_selected_contact_address), "%s", contact.address);
    snprintf(s_manual_address, sizeof(s_manual_address), "%s", contact.address);
    s_has_selected_contact = true;
}

void send_screen_get_review_data(send_review_data_t *out)
{
    if (out == NULL) {
        return;
    }

    memset(out, 0, sizeof(*out));
    out->has_selected_contact = s_has_selected_contact;
    snprintf(out->selected_contact_name, sizeof(out->selected_contact_name),
             "%s", s_selected_contact_name);
    snprintf(out->recipient_address, sizeof(out->recipient_address),
             "%s", s_has_selected_contact ? s_selected_contact_address : s_manual_address);
    snprintf(out->amount, sizeof(out->amount), "%s", s_amount);
}

static void address_book_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    address_book_screen_create(ADDRESS_BOOK_MODE_PICKER);
}

static void selected_address_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    s_has_selected_contact = false;
    snprintf(s_manual_address, sizeof(s_manual_address), "%s", s_selected_contact_address);
    send_screen_create();
}

static void back_click_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    ESP_LOGI(TAG, "[BACK] tapped, returning to dashboard");
    dashboard_create();
}

static void review_click_cb(lv_event_t *e)
{
    const char *recipient_address;
    const char *recipient_name;

    LV_UNUSED(e);
    ESP_LOGI(TAG, "[SEND] Review & Confirm pressed");

    account_manager_load();
    if (account_manager_get_active() != ACCOUNT_BNB) {
        show_send_toast("BNB account required", 1500);
        return;
    }

    const char *amount = lv_textarea_get_text(s_ctx.amt_input);
    if (amount != NULL) {
        snprintf(s_amount, sizeof(s_amount), "%s", amount);
    }

    if (!s_has_selected_contact) {
        const char *address = lv_textarea_get_text(s_ctx.addr_input);
        if (address != NULL) {
            snprintf(s_manual_address, sizeof(s_manual_address), "%s", address);
        }
    }

    recipient_address = s_has_selected_contact ? s_selected_contact_address : s_manual_address;
    recipient_name = s_has_selected_contact ? s_selected_contact_name : "Manual Recipient";

    if (!strict_address_valid(recipient_address)) {
        show_send_toast("Invalid address", 1500);
        return;
    }

#if !ALPHA_TEST_MODE
    if (!alpha_amount_valid(s_amount)) {
        show_send_toast("Invalid amount", 1500);
        return;
    }
#endif

    if (!tx_context_prepare(recipient_name, recipient_address, s_amount) ||
        !tx_context_set_nonce(s_selected_nonce)) {
        show_send_toast("Invalid transaction", 1500);
        return;
    }

    review_transaction_screen_create();
}

/* ============================================================
 * Send screen creation
 * ============================================================ */
void send_screen_create(void)
{
    ESP_LOGI(TAG, "[SEND] Creating send screen (final)");

    memset(&s_ctx, 0, sizeof(s_ctx));
    account_manager_load();
    if (account_manager_get_active() == ACCOUNT_BTC) {
        snprintf(s_selected_asset, sizeof(s_selected_asset), "BTC");
    } else if (strcmp(s_selected_asset, "BNB") != 0 &&
               strcmp(s_selected_asset, "BTC.B") != 0 &&
               strcmp(s_selected_asset, "USDT") != 0) {
        snprintf(s_selected_asset, sizeof(s_selected_asset), "BNB");
    }
    s_selected_nonce = 0U;

    /* --- Screen --- */
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    /* --- Top Bar --- */
    lv_obj_t *back = lv_label_create(scr);
    lv_label_set_text(back, LV_SYMBOL_LEFT " BACK");
    lv_obj_set_style_text_color(back, COLOR_BACK_BTN, 0);
    lv_obj_set_style_text_font(back, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(back, MARGIN_X, 18);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(back, back_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "SEND BNB");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t *battery = lv_label_create(scr);
    lv_label_set_text(battery, LV_SYMBOL_BATTERY_FULL " 97%");
    lv_obj_set_style_text_color(battery, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(battery, &lv_font_montserrat_14, 0);
    lv_obj_align(battery, LV_ALIGN_TOP_RIGHT, -MARGIN_X, 18);

    /* --- Form area --- */
    int form_y = TOP_BAR_H + 20;

    /* ---- To Address ---- */
    lv_obj_t *addr_label = lv_label_create(scr);
    lv_label_set_text(addr_label, "Recipient");
    lv_obj_set_style_text_color(addr_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(addr_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(addr_label, FORM_X, form_y);

    form_y += LABEL_GAP + 18;

    /* Address entry with address-book icon inside */
    lv_obj_t *addr_input = lv_obj_create(scr);
    lv_obj_set_size(addr_input, FORM_W, INPUT_H);
    lv_obj_set_pos(addr_input, FORM_X, form_y);
    lv_obj_set_style_bg_color(addr_input, COLOR_INPUT_BG, 0);
    lv_obj_set_style_bg_opa(addr_input, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(addr_input, COLOR_INPUT_BORDER, 0);
    lv_obj_set_style_border_width(addr_input, 1, 0);
    lv_obj_set_style_radius(addr_input, 8, 0);
    lv_obj_set_style_text_color(addr_input, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(addr_input, &lv_font_montserrat_14, 0);
    lv_obj_set_style_pad_left(addr_input, 12, 0);
    lv_obj_set_style_pad_right(addr_input, 12, 0);
    lv_obj_clear_flag(addr_input, LV_OBJ_FLAG_SCROLLABLE);

    s_ctx.addr_input = lv_textarea_create(addr_input);
    lv_obj_set_size(s_ctx.addr_input, FORM_W - 64, INPUT_H - 2);
    lv_obj_align(s_ctx.addr_input, LV_ALIGN_LEFT_MID, 0, 0);
    lv_textarea_set_one_line(s_ctx.addr_input, true);
    lv_textarea_set_max_length(s_ctx.addr_input, 42);
    lv_textarea_set_text(s_ctx.addr_input, s_manual_address);
    lv_obj_set_style_bg_opa(s_ctx.addr_input, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_ctx.addr_input, 0, 0);
    lv_obj_set_style_radius(s_ctx.addr_input, 0, 0);
    lv_obj_set_style_text_color(s_ctx.addr_input, s_has_selected_contact ? COLOR_TEXT_DIM : COLOR_TEXT, 0);
    lv_obj_set_style_text_font(s_ctx.addr_input, &lv_font_montserrat_14, 0);
    lv_obj_set_style_pad_all(s_ctx.addr_input, 0, 0);
    lv_obj_add_event_cb(s_ctx.addr_input, ta_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(s_ctx.addr_input, addr_event_cb, LV_EVENT_ALL, NULL);

    if (s_has_selected_contact) {
        lv_obj_t *contact_name = lv_label_create(addr_input);
        lv_label_set_text(contact_name, s_selected_contact_name);
        lv_obj_set_style_text_color(contact_name, COLOR_TEXT, 0);
        lv_obj_set_style_text_font(contact_name, &lv_font_montserrat_14, 0);
        lv_obj_align(contact_name, LV_ALIGN_TOP_LEFT, 0, 4);

        lv_obj_t *saved_badge = lv_label_create(addr_input);
        lv_label_set_text(saved_badge, "Saved");
        lv_obj_set_style_text_color(saved_badge, COLOR_BITCOIN, 0);
        lv_obj_set_style_text_font(saved_badge, &lv_font_montserrat_12, 0);
        lv_obj_set_style_bg_color(saved_badge, lv_color_hex(0x2A1A05), 0);
        lv_obj_set_style_bg_opa(saved_badge, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(saved_badge, 4, 0);
        lv_obj_set_style_pad_left(saved_badge, 8, 0);
        lv_obj_set_style_pad_right(saved_badge, 8, 0);
        lv_obj_set_style_pad_top(saved_badge, 4, 0);
        lv_obj_set_style_pad_bottom(saved_badge, 4, 0);
        lv_obj_align_to(saved_badge, contact_name, LV_ALIGN_OUT_RIGHT_MID, 10, 0);

        lv_obj_t *contact_address = lv_label_create(addr_input);
        lv_label_set_text(contact_address, s_selected_contact_address);
        lv_obj_set_style_text_color(contact_address, COLOR_TEXT_DIM, 0);
        lv_obj_set_style_text_font(contact_address, &lv_font_montserrat_12, 0);
        lv_obj_align(contact_address, LV_ALIGN_TOP_LEFT, 0, 24);

        lv_obj_t *manual_tap = lv_obj_create(addr_input);
        lv_obj_set_size(manual_tap, FORM_W - 74, INPUT_H);
        lv_obj_align(manual_tap, LV_ALIGN_LEFT_MID, 0, 0);
        make_transparent(manual_tap);
        lv_obj_add_flag(manual_tap, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(manual_tap, selected_address_click_cb, LV_EVENT_CLICKED, NULL);

        lv_obj_add_flag(s_ctx.addr_input, LV_OBJ_FLAG_HIDDEN);
    }

    lv_obj_t *book_btn = lv_obj_create(addr_input);
    lv_obj_set_size(book_btn, 30, 30);
    lv_obj_align(book_btn, LV_ALIGN_RIGHT_MID, -12, 0);
    lv_obj_set_style_bg_opa(book_btn, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(book_btn, COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(book_btn, 1, 0);
    lv_obj_set_style_radius(book_btn, 6, 0);
    lv_obj_set_style_pad_all(book_btn, 0, 0);
    lv_obj_clear_flag(book_btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(book_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(book_btn, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_add_event_cb(book_btn, address_book_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *book_icon = lv_label_create(book_btn);
    lv_label_set_text(book_icon, LV_SYMBOL_LIST);
    lv_obj_set_style_text_color(book_icon, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(book_icon, &lv_font_montserrat_18, 0);
    lv_obj_center(book_icon);
    lv_obj_add_flag(book_icon, LV_OBJ_FLAG_EVENT_BUBBLE);

    form_y += INPUT_H + FIELD_GAP;

    /* ---- Amount ---- */
    lv_obj_t *amt_label = lv_label_create(scr);
    lv_label_set_text(amt_label, "Amount");
    lv_obj_set_style_text_color(amt_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(amt_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(amt_label, FORM_X, form_y);

    form_y += LABEL_GAP + 18;

    /* ---- Amount field wrapper (amount_box) ---- */
    lv_obj_t *amount_box = lv_obj_create(scr);
    lv_obj_set_size(amount_box, FORM_W, INPUT_H);
    lv_obj_set_pos(amount_box, FORM_X, form_y);
    lv_obj_set_style_bg_color(amount_box, COLOR_INPUT_BG, 0);
    lv_obj_set_style_bg_opa(amount_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(amount_box, COLOR_INPUT_BORDER, 0);
    lv_obj_set_style_border_width(amount_box, 1, 0);
    lv_obj_set_style_radius(amount_box, 8, 0);
    lv_obj_set_style_pad_all(amount_box, 0, 0);
    lv_obj_set_style_pad_left(amount_box, 12, 0);
    lv_obj_set_style_pad_right(amount_box, 8, 0);
    lv_obj_clear_flag(amount_box, LV_OBJ_FLAG_SCROLLABLE);

    /* Amount textarea — transparent, text only */
    s_ctx.amt_input = lv_textarea_create(amount_box);
    lv_obj_set_size(s_ctx.amt_input, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(s_ctx.amt_input, LV_ALIGN_LEFT_MID, 0, 0);
    lv_textarea_set_one_line(s_ctx.amt_input, true);
    lv_textarea_set_text(s_ctx.amt_input, s_amount);
    lv_textarea_set_accepted_chars(s_ctx.amt_input, "0123456789.");
    lv_textarea_set_max_length(s_ctx.amt_input, 16);
    lv_obj_set_style_bg_opa(s_ctx.amt_input, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_ctx.amt_input, 0, 0);
    lv_obj_set_style_radius(s_ctx.amt_input, 0, 0);
    lv_obj_set_style_text_color(s_ctx.amt_input, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(s_ctx.amt_input, &lv_font_montserrat_16, 0);
    lv_obj_set_style_pad_all(s_ctx.amt_input, 0, 0);
    lv_obj_add_event_cb(s_ctx.amt_input, ta_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(s_ctx.amt_input, amt_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    s_ctx.asset_btn = lv_obj_create(amount_box);
    lv_obj_set_size(s_ctx.asset_btn, 96, 32);
    lv_obj_align(s_ctx.asset_btn, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(s_ctx.asset_btn, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(s_ctx.asset_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_ctx.asset_btn, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(s_ctx.asset_btn, 1, 0);
    lv_obj_set_style_radius(s_ctx.asset_btn, 6, 0);
    lv_obj_set_style_pad_all(s_ctx.asset_btn, 0, 0);
    lv_obj_clear_flag(s_ctx.asset_btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_ctx.asset_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_ctx.asset_btn, asset_btn_click_cb, LV_EVENT_CLICKED, NULL);

    s_ctx.asset_label = lv_label_create(s_ctx.asset_btn);
    lv_obj_set_style_text_color(s_ctx.asset_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(s_ctx.asset_label, &lv_font_montserrat_16, 0);
    lv_obj_center(s_ctx.asset_label);
    update_asset_label();

    size_t asset_count = asset_option_count();
    s_ctx.asset_dropdown = lv_obj_create(scr);
    lv_obj_set_size(s_ctx.asset_dropdown, 96, (lv_coord_t)(asset_count * 32U + 8U));
    lv_obj_set_pos(s_ctx.asset_dropdown, FORM_X + FORM_W - 96, form_y + INPUT_H + 4);
    lv_obj_set_style_bg_color(s_ctx.asset_dropdown, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(s_ctx.asset_dropdown, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_ctx.asset_dropdown, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(s_ctx.asset_dropdown, 1, 0);
    lv_obj_set_style_radius(s_ctx.asset_dropdown, 6, 0);
    lv_obj_set_style_pad_all(s_ctx.asset_dropdown, 4, 0);
    lv_obj_clear_flag(s_ctx.asset_dropdown, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_ctx.asset_dropdown, LV_OBJ_FLAG_HIDDEN);

    for (size_t i = 0; i < asset_count; i++) {
        const char *asset = asset_option_at(i);
        lv_obj_t *item = lv_label_create(s_ctx.asset_dropdown);
        lv_label_set_text(item, asset != NULL ? asset : "");
        lv_obj_set_style_text_color(item, COLOR_TEXT, 0);
        lv_obj_set_style_text_font(item, &lv_font_montserrat_14, 0);
        lv_obj_set_pos(item, 8, 4 + (lv_coord_t)(i * 32U));
        lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(item, asset_item_click_cb, LV_EVENT_CLICKED,
                            (void *)asset);
    }

    form_y += INPUT_H + FIELD_GAP + 4;

    /* ---- Nonce selector ---- */
    lv_obj_t *nonce_label = lv_label_create(scr);
    lv_label_set_text(nonce_label, "Nonce");
    lv_obj_set_style_text_color(nonce_label, COLOR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(nonce_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(nonce_label, FORM_X, form_y);

    form_y += LABEL_GAP + 18;

    lv_obj_t *nonce_box = lv_obj_create(scr);
    lv_obj_set_size(nonce_box, FORM_W, 42);
    lv_obj_set_pos(nonce_box, FORM_X, form_y);
    lv_obj_set_style_bg_color(nonce_box, COLOR_INPUT_BG, 0);
    lv_obj_set_style_bg_opa(nonce_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(nonce_box, COLOR_INPUT_BORDER, 0);
    lv_obj_set_style_border_width(nonce_box, 1, 0);
    lv_obj_set_style_radius(nonce_box, 8, 0);
    lv_obj_set_style_pad_all(nonce_box, 0, 0);
    lv_obj_clear_flag(nonce_box, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *minus = lv_btn_create(nonce_box);
    lv_obj_set_size(minus, 58, 32);
    lv_obj_align(minus, LV_ALIGN_LEFT_MID, 10, 0);
    lv_obj_set_style_bg_color(minus, COLOR_CARD_BG, 0);
    lv_obj_set_style_border_color(minus, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(minus, 1, 0);
    lv_obj_set_style_shadow_width(minus, 0, 0);
    lv_obj_set_style_radius(minus, 6, 0);
    lv_obj_add_event_cb(minus, nonce_minus_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *minus_text = lv_label_create(minus);
    lv_label_set_text(minus_text, "-");
    lv_obj_set_style_text_color(minus_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(minus_text, &lv_font_montserrat_18, 0);
    lv_obj_center(minus_text);

    s_ctx.nonce_value = lv_label_create(nonce_box);
    lv_obj_set_style_text_color(s_ctx.nonce_value, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(s_ctx.nonce_value, &lv_font_montserrat_18, 0);
    lv_obj_center(s_ctx.nonce_value);

    lv_obj_t *plus = lv_btn_create(nonce_box);
    lv_obj_set_size(plus, 58, 32);
    lv_obj_align(plus, LV_ALIGN_RIGHT_MID, -10, 0);
    lv_obj_set_style_bg_color(plus, COLOR_CARD_BG, 0);
    lv_obj_set_style_border_color(plus, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(plus, 1, 0);
    lv_obj_set_style_shadow_width(plus, 0, 0);
    lv_obj_set_style_radius(plus, 6, 0);
    lv_obj_add_event_cb(plus, nonce_plus_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *plus_text = lv_label_create(plus);
    lv_label_set_text(plus_text, "+");
    lv_obj_set_style_text_color(plus_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(plus_text, &lv_font_montserrat_18, 0);
    lv_obj_center(plus_text);

    update_nonce_display();

    form_y += 42 + FIELD_GAP + 8;

    lv_obj_t *fee_row = lv_obj_create(scr);
    lv_obj_set_size(fee_row, FORM_W, 28);
    lv_obj_set_pos(fee_row, FORM_X, form_y);
    make_transparent(fee_row);

    lv_obj_t *fee_label = lv_label_create(fee_row);
    lv_label_set_text(fee_label, "Fee");
    lv_obj_set_style_text_color(fee_label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(fee_label, &lv_font_montserrat_14, 0);
    lv_obj_align(fee_label, LV_ALIGN_LEFT_MID, 0, 0);

    s_ctx.fee_value = lv_label_create(fee_row);
    lv_obj_set_style_text_color(s_ctx.fee_value, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(s_ctx.fee_value, &lv_font_montserrat_14, 0);
    lv_obj_align(s_ctx.fee_value, LV_ALIGN_RIGHT_MID, 0, 0);

    form_y += 28 + ROW_GAP;

    lv_obj_t *total_row = lv_obj_create(scr);
    lv_obj_set_size(total_row, FORM_W, 28);
    lv_obj_set_pos(total_row, FORM_X, form_y);
    make_transparent(total_row);

    lv_obj_t *total_label = lv_label_create(total_row);
    lv_label_set_text(total_label, "Total");
    lv_obj_set_style_text_color(total_label, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(total_label, &lv_font_montserrat_14, 0);
    lv_obj_align(total_label, LV_ALIGN_LEFT_MID, 0, 0);

    s_ctx.total_value = lv_label_create(total_row);
    lv_obj_set_style_text_color(s_ctx.total_value, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(s_ctx.total_value, &lv_font_montserrat_14, 0);
    lv_obj_align(s_ctx.total_value, LV_ALIGN_RIGHT_MID, 0, 0);

    update_total();

    form_y += 28 + FIELD_GAP + 8;

    /* ---- Action buttons ---- */
    int btn_w = (FORM_W - 12) / 2;
    int btn_h = 52;

    lv_obj_t *cancel = lv_btn_create(scr);
    lv_obj_set_size(cancel, btn_w, btn_h);
    lv_obj_set_pos(cancel, FORM_X, form_y);
    lv_obj_set_style_bg_color(cancel, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(cancel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(cancel, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(cancel, 1, 0);
    lv_obj_set_style_radius(cancel, 8, 0);
    lv_obj_set_style_shadow_width(cancel, 0, 0);
    lv_obj_add_event_cb(cancel, back_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *cancel_text = lv_label_create(cancel);
    lv_label_set_text(cancel_text, "Cancel");
    lv_obj_set_style_text_color(cancel_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(cancel_text, &lv_font_montserrat_16, 0);
    lv_obj_center(cancel_text);

    lv_obj_t *btn = lv_btn_create(scr);
    lv_obj_set_size(btn, btn_w, btn_h);
    lv_obj_set_pos(btn, FORM_X + btn_w + 12, form_y);
    lv_obj_set_style_bg_color(btn, COLOR_BITCOIN, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);

    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(btn, 10, 0);

    lv_obj_t *btn_icon = lv_img_create(btn);
    lv_img_set_src(btn_icon, &icon_securesend);
    lv_img_set_zoom(btn_icon, 192);
    lv_obj_set_style_img_recolor(btn_icon, COLOR_TEXT, 0);
    lv_obj_set_style_img_recolor_opa(btn_icon, LV_OPA_COVER, 0);

    lv_obj_t *btn_text = lv_label_create(btn);
    lv_label_set_text(btn_text, "Sign");
    lv_obj_set_style_text_color(btn_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(btn_text, &lv_font_montserrat_16, 0);

    lv_obj_add_event_cb(btn, review_click_cb, LV_EVENT_CLICKED, NULL);

    s_ctx.toast = lv_label_create(scr);
    lv_label_set_text(s_ctx.toast, "");
    lv_obj_set_style_text_color(s_ctx.toast, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(s_ctx.toast, &lv_font_montserrat_16, 0);
    lv_obj_set_style_bg_color(s_ctx.toast, COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(s_ctx.toast, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_ctx.toast, COLOR_CARD_BORDER, 0);
    lv_obj_set_style_border_width(s_ctx.toast, 1, 0);
    lv_obj_set_style_radius(s_ctx.toast, 6, 0);
    lv_obj_set_style_pad_left(s_ctx.toast, 14, 0);
    lv_obj_set_style_pad_right(s_ctx.toast, 14, 0);
    lv_obj_set_style_pad_top(s_ctx.toast, 8, 0);
    lv_obj_set_style_pad_bottom(s_ctx.toast, 8, 0);
    lv_obj_align(s_ctx.toast, LV_ALIGN_BOTTOM_MID, 0, -96);
    lv_obj_add_flag(s_ctx.toast, LV_OBJ_FLAG_HIDDEN);

    lv_scr_load(scr);

    ESP_LOGI(TAG, "[SEND] Screen loaded (final)");
}
