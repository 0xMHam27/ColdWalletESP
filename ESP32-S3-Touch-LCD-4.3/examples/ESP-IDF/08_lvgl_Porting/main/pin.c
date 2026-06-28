/*
 * pin.c — PIN Entry Screen for ColdWalletESP (LVGL v8)
 *
 * Phase 2.3B — Wrong PIN Full Error State
 * Layout values LOCKED from hardware validation.
 *
 * TODO: Convert error_icon_pin.png to C array for hardware.
 *       Currently using placeholder circle for error icon.
 */

#include "pin.h"
#include "lvgl_port.h"
#include "btc_logo_pin.h"
#include "dashboard.h"
#include "seed_confirm_screen.h"
#include "wallet/account_manager.h"
#include "wallet/security_utils.h"
#include "wallet/seed_storage.h"
#include "wallet/wallet_state.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "nvs.h"
#include "mbedtls/sha256.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define PIN_NVS_NAMESPACE "wallet"
#define PIN_NVS_HASH_KEY  "pin_hash"
#define PIN_NVS_RETRY_KEY "retry_count"
#define PIN_NVS_LOCK_KEY  "lock_until"
#define PIN_HASH_LEN      32
#define PIN_LOCK_30_MS    30000ULL
#define PIN_LOCK_5M_MS    300000ULL

/* ---- Colors ---- */
#define COLOR_SCREEN_BG     lv_color_hex(0x0E0E0E)
#define COLOR_BITCOIN       lv_color_hex(0xF7931A)
#define COLOR_TEXT           lv_color_hex(0xFFFFFF)
#define COLOR_TEXT_SECONDARY lv_color_hex(0xA0A0A0)
#define COLOR_SURFACE       lv_color_hex(0x1E1E1E)
#define COLOR_BTN_BORDER    lv_color_hex(0x2A2A2A)
#define COLOR_INACTIVE      lv_color_hex(0x555555)
#define COLOR_ERROR         lv_color_hex(0xFF3B30)
#define COLOR_SUCCESS       lv_color_hex(0x22C55E)

/* ---- Layout (LOCKED) ---- */
#define LOGO_RENDER_W   22
#define LOGO_RENDER_H   35
#define RING_SIZE       64
#define DOT_DIA         14
#define DOT_GAP         16
#define BTN_W           82
#define BTN_H           52
#define KEYPAD_ROW_GAP  9
#define KEYPAD_COL_GAP  16
#define FLEX_ROW_GAP    12
#define ROOT_Y_OFFSET   0
#define FOOTER_OPA      178
#define BAT_RIGHT       -20
#define BAT_TOP         16

/* ---- Wrong PIN timing ---- */
#define SHAKE_DURATION_MS   300
#define COUNTDOWN_MS        4000
#define FADE_KEYPAD_MS      120
#define FADE_ERROR_MS       150
#define COUNTDOWN_LINE_W    180
#define COUNTDOWN_LINE_H    3
#define ERROR_ICON_SIZE     64
#define SUCCESS_ICON_SIZE   64

/* ---- Success timing ---- */
#define FADE_SUCCESS_MS     200
#define SUCCESS_TRANSITION_MS 1200

/* ---- Button table ---- */
typedef struct {
    const char *label;
    char value;
} btn_def_t;

typedef enum {
    PIN_UNLOCK_BAD_PIN = 0,
    PIN_UNLOCK_OK,
    PIN_UNLOCK_STORAGE_ERROR
} pin_unlock_result_t;

static const btn_def_t BTN_ROW1[3] = { {"1",'1'}, {"2",'2'}, {"3",'3'} };
static const btn_def_t BTN_ROW2[3] = { {"4",'4'}, {"5",'5'}, {"6",'6'} };
static const btn_def_t BTN_ROW3[3] = { {"7",'7'}, {"8",'8'}, {"9",'9'} };
static const btn_def_t BTN_ROW4[3] = { {LV_SYMBOL_BACKSPACE,'D'}, {"0",'0'}, {"OK",'O'} };

/* ---- State ---- */
typedef struct {
    lv_obj_t *dots[6];
    lv_obj_t *shake_group;
    lv_obj_t *keypad;
    lv_obj_t *error_area;
    lv_obj_t *error_text;
    lv_obj_t *inline_error;
    lv_obj_t *countdown_line;
    lv_obj_t *success_area;
    lv_timer_t *reset_timer;
    lv_timer_t *error_fade_timer;
    lv_timer_t *transition_timer;
    lv_timer_t *lock_timer;
    uint64_t lock_until_ms;
    int pin_length;
    int pin_target_len;
    char pin_buffer[7];
    pin_mode_t mode;
} pin_ctx_t;

static pin_ctx_t ctx;
static char create_pin_buffer[7];
static void (*s_confirm_success_cb)(void) = NULL;
static void (*s_unlock_success_cb)(void) = NULL;
static void (*s_unlock_failure_cb)(void) = NULL;

static void wrong_pin_reset_cb(lv_timer_t *timer);
static void wrong_pin_fade_cb(lv_timer_t *timer);
static void show_wallet_storage_error(void);

void pin_set_confirm_success_cb(void (*cb)(void))
{
    s_confirm_success_cb = cb;
}

void pin_set_unlock_success_cb(void (*cb)(void))
{
    s_unlock_success_cb = cb;
}

void pin_set_unlock_failure_cb(void (*cb)(void))
{
    s_unlock_failure_cb = cb;
}

static esp_err_t pin_hash_compute(const char *pin, uint8_t hash[PIN_HASH_LEN])
{
    if (pin == NULL || hash == NULL || strlen(pin) != 6) {
        return ESP_ERR_INVALID_ARG;
    }

    mbedtls_sha256((const unsigned char *)pin, 6, hash, 0);
    return ESP_OK;
}

esp_err_t pin_save_hash(const char *pin)
{
    nvs_handle_t handle;
    uint8_t hash[PIN_HASH_LEN];
    esp_err_t err = pin_hash_compute(pin, hash);

    if (err != ESP_OK) {
        return err;
    }

    err = nvs_open(PIN_NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err == ESP_OK) {
        err = nvs_set_blob(handle, PIN_NVS_HASH_KEY, hash, sizeof(hash));
        if (err == ESP_OK) {
            err = nvs_commit(handle);
        }
        nvs_close(handle);
    }

    secure_memzero(hash, sizeof(hash));
    return err;
}

esp_err_t pin_load_hash(uint8_t hash[PIN_HASH_LEN])
{
    nvs_handle_t handle;
    size_t hash_len = PIN_HASH_LEN;
    esp_err_t err;

    if (hash == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    err = nvs_open(PIN_NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        return err;
    }

    err = nvs_get_blob(handle, PIN_NVS_HASH_KEY, hash, &hash_len);
    nvs_close(handle);

    if (err != ESP_OK) {
        return err;
    }
    if (hash_len != PIN_HASH_LEN) {
        secure_memzero(hash, PIN_HASH_LEN);
        return ESP_ERR_INVALID_SIZE;
    }

    return ESP_OK;
}

bool pin_verify(const char *pin)
{
    uint8_t entered_hash[PIN_HASH_LEN];
    uint8_t stored_hash[PIN_HASH_LEN];
    uint8_t diff = 0;

    if (pin_hash_compute(pin, entered_hash) != ESP_OK) {
        return false;
    }
    if (pin_load_hash(stored_hash) != ESP_OK) {
        secure_memzero(entered_hash, sizeof(entered_hash));
        return false;
    }

    for (int i = 0; i < PIN_HASH_LEN; i++) {
        diff |= entered_hash[i] ^ stored_hash[i];
    }

    secure_memzero(entered_hash, sizeof(entered_hash));
    secure_memzero(stored_hash, sizeof(stored_hash));
    return diff == 0;
}

esp_err_t pin_clear_hash(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(PIN_NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return ESP_OK;
    }
    if (err != ESP_OK) {
        return err;
    }

    err = nvs_erase_key(handle, PIN_NVS_HASH_KEY);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        err = ESP_OK;
    }
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }

    nvs_close(handle);
    return err;
}

static uint64_t now_ms(void)
{
    return (uint64_t)(esp_timer_get_time() / 1000ULL);
}

static esp_err_t pin_nvs_set_u8(const char *key, uint8_t value)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(PIN_NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err != ESP_OK) {
        return err;
    }

    err = nvs_set_u8(handle, key, value);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }

    nvs_close(handle);
    return err;
}

static uint8_t pin_retry_load(void)
{
    nvs_handle_t handle;
    uint8_t retry_count = 0;

    if (nvs_open(PIN_NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK) {
        return 0;
    }

    if (nvs_get_u8(handle, PIN_NVS_RETRY_KEY, &retry_count) != ESP_OK) {
        retry_count = 0;
    }

    nvs_close(handle);
    return retry_count;
}

static void pin_retry_save(uint8_t retry_count)
{
    pin_nvs_set_u8(PIN_NVS_RETRY_KEY, retry_count);
}

static uint64_t pin_lock_until_load(void)
{
    nvs_handle_t handle;
    uint64_t lock_until_ms = 0;

    if (nvs_open(PIN_NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK) {
        return 0;
    }

    if (nvs_get_u64(handle, PIN_NVS_LOCK_KEY, &lock_until_ms) != ESP_OK) {
        lock_until_ms = 0;
    }

    nvs_close(handle);
    return lock_until_ms;
}

static void pin_lock_until_save(uint64_t lock_until_ms)
{
    nvs_handle_t handle;

    if (nvs_open(PIN_NVS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK) {
        return;
    }

    if (nvs_set_u64(handle, PIN_NVS_LOCK_KEY, lock_until_ms) == ESP_OK) {
        nvs_commit(handle);
    }

    nvs_close(handle);
}

static void pin_erase_key(const char *key)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(PIN_NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err != ESP_OK) {
        return;
    }

    err = nvs_erase_key(handle, key);
    if (err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND) {
        nvs_commit(handle);
    }

    nvs_close(handle);
}

static void pin_retry_reset(void)
{
    pin_erase_key(PIN_NVS_RETRY_KEY);
    pin_erase_key(PIN_NVS_LOCK_KEY);
    ctx.lock_until_ms = 0;
}

void pin_clear_retry_state(void)
{
    pin_retry_reset();
}

static void pin_auto_reset_wallet(void)
{
    seed_erase_encrypted_mnemonic();
    wallet_state_erase();
    pin_clear_hash();
    pin_retry_reset();
    esp_restart();
}

/* ---- Helper: transparent container ---- */
static void set_transparent(lv_obj_t *obj)
{
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

/* ---- Dot animation (LVGL v8: transform_zoom) ---- */
static void dot_anim_exec_cb(void *obj, int32_t val)
{
    lv_obj_set_style_transform_zoom((lv_obj_t *)obj, val, 0);
}

static void animate_dot(lv_obj_t *dot)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, dot);
    lv_anim_set_values(&a, 204, 256);
    lv_anim_set_time(&a, 100);
    lv_anim_set_exec_cb(&a, dot_anim_exec_cb);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}

/* ---- Dot visual states ---- */
static void dot_set_filled(int index)
{
    if (index < 0 || index >= ctx.pin_target_len) return;
    lv_obj_set_style_bg_color(ctx.dots[index], COLOR_BITCOIN, 0);
    animate_dot(ctx.dots[index]);
}

static void dot_set_empty(int index)
{
    if (index < 0 || index >= ctx.pin_target_len) return;
    lv_obj_set_style_bg_color(ctx.dots[index], COLOR_SCREEN_BG, 0);
}

static void dots_set_all_error(void)
{
    for (int i = 0; i < ctx.pin_target_len; i++) {
        lv_obj_set_style_bg_color(ctx.dots[i], COLOR_ERROR, 0);
    }
}

static void dots_set_all_empty(void)
{
    for (int i = 0; i < ctx.pin_target_len; i++) {
        lv_obj_set_style_bg_color(ctx.dots[i], COLOR_SCREEN_BG, 0);
    }
}

/* ---- Shake animation ---- */
static void shake_exec_cb(void *obj, int32_t progress)
{
    int32_t pos;
    if (progress < 64) {
        pos = -8 * progress / 64;
    } else if (progress < 128) {
        pos = -8 + 16 * (progress - 64) / 64;
    } else if (progress < 192) {
        pos = 8 - 16 * (progress - 128) / 64;
    } else {
        pos = -8 + 8 * (progress - 192) / 64;
    }
    lv_obj_set_x((lv_obj_t *)obj, pos);
}

static void start_shake(void)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, ctx.shake_group);
    lv_anim_set_values(&a, 0, 256);
    lv_anim_set_time(&a, SHAKE_DURATION_MS);
    lv_anim_set_exec_cb(&a, shake_exec_cb);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);
    lv_anim_start(&a);
}

/* ---- Fade helpers (LVGL v8) ---- */
static void fade_exec_cb(void *obj, int32_t val)
{
    lv_obj_set_style_opa((lv_obj_t *)obj, val, 0);
}

static void fade_in(lv_obj_t *obj, int duration)
{
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_values(&a, LV_OPA_TRANSP, LV_OPA_COVER);
    lv_anim_set_time(&a, duration);
    lv_anim_set_exec_cb(&a, fade_exec_cb);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}

static void fade_out(lv_obj_t *obj, int duration)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_values(&a, LV_OPA_COVER, LV_OPA_TRANSP);
    lv_anim_set_time(&a, duration);
    lv_anim_set_exec_cb(&a, fade_exec_cb);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
    lv_anim_start(&a);
}

/* ---- Success state ---- */
static void dots_set_all_success(void)
{
    for (int i = 0; i < ctx.pin_target_len; i++) {
        lv_obj_set_style_bg_color(ctx.dots[i], COLOR_SUCCESS, 0);
    }
}

static pin_unlock_result_t unlock_with_pin(void)
{
    bool valid = (ctx.pin_length == 6 && pin_verify(ctx.pin_buffer));
    pin_unlock_result_t result = PIN_UNLOCK_BAD_PIN;

    if (valid) {
        result = seed_load_encrypted_mnemonic() ?
                 PIN_UNLOCK_OK : PIN_UNLOCK_STORAGE_ERROR;
    }

    secure_memzero(ctx.pin_buffer, sizeof(ctx.pin_buffer));
    return result;
}

static void success_transition_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    ctx.transition_timer = NULL;
    account_manager_set_active(ACCOUNT_BNB);
    account_manager_save();
    if (s_unlock_success_cb) {
        void (*cb)(void) = s_unlock_success_cb;
        s_unlock_success_cb = NULL;
        cb();
    } else {
        dashboard_create();
    }
}

static void trigger_success(void)
{
    dots_set_all_success();
    fade_out(ctx.keypad, FADE_KEYPAD_MS);
    fade_in(ctx.success_area, FADE_SUCCESS_MS);

    ctx.transition_timer = lv_timer_create(success_transition_cb, SUCCESS_TRANSITION_MS, NULL);
    lv_timer_set_repeat_count(ctx.transition_timer, 1);
}

static void wallet_storage_reset_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    pin_auto_reset_wallet();
}

static void show_wallet_storage_error(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, 800, 480);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *card = lv_obj_create(scr);
    lv_obj_set_size(card, 520, 270);
    lv_obj_center(card);
    lv_obj_set_style_bg_color(card, COLOR_SURFACE, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, COLOR_BTN_BORDER, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, 10, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *icon = lv_obj_create(card);
    lv_obj_set_size(icon, 64, 64);
    lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, 28);
    lv_obj_set_style_bg_color(icon, COLOR_ERROR, 0);
    lv_obj_set_style_bg_opa(icon, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(icon, 0, 0);
    lv_obj_set_style_radius(icon, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(icon, 0, 0);
    lv_obj_clear_flag(icon, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *mark = lv_label_create(icon);
    lv_label_set_text(mark, "!");
    lv_obj_set_style_text_color(mark, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(mark, &lv_font_montserrat_24, 0);
    lv_obj_center(mark);

    lv_obj_t *title = lv_label_create(card);
    lv_label_set_text(title, "Wallet data missing");
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 112);

    lv_obj_t *message = lv_label_create(card);
    lv_label_set_text(message, "Please reset or restore wallet");
    lv_obj_set_style_text_color(message, COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(message, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(message, LV_ALIGN_TOP_MID, 0, 146);

    lv_obj_t *reset = lv_btn_create(card);
    lv_obj_set_size(reset, 300, 52);
    lv_obj_align(reset, LV_ALIGN_BOTTOM_MID, 0, -24);
    lv_obj_set_style_bg_color(reset, COLOR_ERROR, 0);
    lv_obj_set_style_bg_opa(reset, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(reset, 0, 0);
    lv_obj_set_style_shadow_width(reset, 0, 0);
    lv_obj_set_style_radius(reset, 8, 0);
    lv_obj_add_event_cb(reset, wallet_storage_reset_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *reset_text = lv_label_create(reset);
    lv_label_set_text(reset_text, "RESET WALLET");
    lv_obj_set_style_text_color(reset_text, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(reset_text, &lv_font_montserrat_16, 0);
    lv_obj_center(reset_text);

    lv_scr_load(scr);
}

/* ---- Countdown line animation ---- */
static void countdown_exec_cb(void *obj, int32_t val)
{
    lv_obj_set_width((lv_obj_t *)obj, val);
}

static void start_countdown_line(void)
{
    lv_obj_set_width(ctx.countdown_line, COUNTDOWN_LINE_W);
    lv_obj_clear_flag(ctx.countdown_line, LV_OBJ_FLAG_HIDDEN);

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, ctx.countdown_line);
    lv_anim_set_values(&a, COUNTDOWN_LINE_W, 0);
    lv_anim_set_time(&a, COUNTDOWN_MS);
    lv_anim_set_exec_cb(&a, countdown_exec_cb);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);
    lv_anim_start(&a);
}

static bool pin_lock_active(void)
{
    if (ctx.lock_until_ms == 0) {
        return false;
    }

    if (now_ms() < ctx.lock_until_ms) {
        return true;
    }

    pin_erase_key(PIN_NVS_LOCK_KEY);
    ctx.lock_until_ms = 0;
    return false;
}

static void set_lock_text(void)
{
    uint64_t remaining_ms;
    uint32_t remaining_sec;

    if (!ctx.error_text || !pin_lock_active()) {
        return;
    }

    remaining_ms = ctx.lock_until_ms - now_ms();
    remaining_sec = (uint32_t)((remaining_ms + 999ULL) / 1000ULL);

    lv_label_set_text_fmt(ctx.error_text, "Try again in\n%02u:%02u",
                          (unsigned int)(remaining_sec / 60U),
                          (unsigned int)(remaining_sec % 60U));
}

static void lock_timer_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    if (!pin_lock_active()) {
        if (ctx.lock_timer) {
            lv_timer_del(ctx.lock_timer);
            ctx.lock_timer = NULL;
        }
        if (ctx.error_text) {
            lv_label_set_text(ctx.error_text, "Incorrect PIN");
        }
        wrong_pin_reset_cb(NULL);
        return;
    }

    set_lock_text();
}

static void start_input_lock(uint64_t duration_ms)
{
    ctx.lock_until_ms = now_ms() + duration_ms;
    pin_lock_until_save(ctx.lock_until_ms);
    set_lock_text();

    if (ctx.lock_timer) {
        lv_timer_del(ctx.lock_timer);
    }
    ctx.lock_timer = lv_timer_create(lock_timer_cb, 1000, NULL);
}

/* ---- Wrong PIN State ---- */
static void wrong_pin_reset_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    if (ctx.error_fade_timer) {
        lv_timer_del(ctx.error_fade_timer);
        ctx.error_fade_timer = NULL;
    }

    if (pin_lock_active()) {
        set_lock_text();
        return;
    }

    lv_obj_add_flag(ctx.error_area, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_opa(ctx.error_area, LV_OPA_COVER, 0);

    dots_set_all_empty();

    ctx.pin_length = 0;
    secure_memzero(ctx.pin_buffer, sizeof(ctx.pin_buffer));

    lv_obj_clear_flag(ctx.keypad, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_opa(ctx.keypad, LV_OPA_COVER, 0);

    ctx.reset_timer = NULL;
}

static void wrong_pin_fade_cb(lv_timer_t *timer)
{
    LV_UNUSED(timer);

    ctx.error_fade_timer = NULL;

    if (pin_lock_active()) {
        return;
    }

    fade_out(ctx.error_area, FADE_ERROR_MS);
}

static void trigger_wrong_pin(uint64_t lock_duration_ms)
{
    dots_set_all_error();
    start_shake();

    fade_out(ctx.keypad, FADE_KEYPAD_MS);

    fade_in(ctx.error_area, FADE_ERROR_MS);

    start_countdown_line();

    if (lock_duration_ms > 0) {
        start_input_lock(lock_duration_ms);
    }

    if (ctx.reset_timer) {
        lv_timer_del(ctx.reset_timer);
    }
    if (ctx.error_fade_timer) {
        lv_timer_del(ctx.error_fade_timer);
    }
    ctx.error_fade_timer = lv_timer_create(wrong_pin_fade_cb,
                                           COUNTDOWN_MS - FADE_ERROR_MS,
                                           NULL);
    lv_timer_set_repeat_count(ctx.error_fade_timer, 1);

    ctx.reset_timer = lv_timer_create(wrong_pin_reset_cb, COUNTDOWN_MS, NULL);
    lv_timer_set_repeat_count(ctx.reset_timer, 1);
}

static void handle_unlock_failure(void)
{
    uint8_t retry_count = pin_retry_load();
    uint64_t lock_duration_ms = 0;

    if (retry_count < UINT8_MAX) {
        retry_count++;
    }

    pin_retry_save(retry_count);

    if (retry_count >= 7) {
        pin_auto_reset_wallet();
        return;
    }
    if (retry_count == 3) {
        lock_duration_ms = PIN_LOCK_30_MS;
    } else if (retry_count == 6) {
        lock_duration_ms = PIN_LOCK_5M_MS;
    }

    trigger_wrong_pin(lock_duration_ms);
}

static void reset_pin_entry(void)
{
    ctx.pin_length = 0;
    secure_memzero(ctx.pin_buffer, sizeof(ctx.pin_buffer));
    dots_set_all_empty();
}

static void trigger_confirm_error(void)
{
    lv_label_set_text(ctx.inline_error, "PINs do not match. Try again.");
    lv_obj_set_style_text_color(ctx.inline_error, COLOR_ERROR, 0);
    reset_pin_entry();
}

static void handle_complete_pin(void)
{
    if (ctx.mode == PIN_MODE_UNLOCK) {
        pin_unlock_result_t result = unlock_with_pin();

        if (result == PIN_UNLOCK_OK) {
            pin_retry_reset();
            s_unlock_failure_cb = NULL;
            trigger_success();
        } else if (result == PIN_UNLOCK_STORAGE_ERROR) {
            reset_pin_entry();
            show_wallet_storage_error();
        } else {
            if (s_unlock_failure_cb) {
                void (*cb)(void) = s_unlock_failure_cb;
                s_unlock_failure_cb = NULL;
                s_unlock_success_cb = NULL;
                cb();
            } else {
                handle_unlock_failure();
            }
        }
        return;
    }

    if (ctx.mode == PIN_MODE_CREATE) {
        memcpy(create_pin_buffer, ctx.pin_buffer, sizeof(create_pin_buffer));
        secure_memzero(ctx.pin_buffer, sizeof(ctx.pin_buffer));
        pin_create_mode(PIN_MODE_CONFIRM);
        return;
    }

    if (strcmp(create_pin_buffer, ctx.pin_buffer) == 0) {
        if (pin_save_hash(ctx.pin_buffer) != ESP_OK) {
            lv_label_set_text(ctx.inline_error, "Unable to save PIN. Try again.");
            lv_obj_set_style_text_color(ctx.inline_error, COLOR_ERROR, 0);
            secure_memzero(create_pin_buffer, sizeof(create_pin_buffer));
            reset_pin_entry();
            return;
        }
        secure_memzero(ctx.pin_buffer, sizeof(ctx.pin_buffer));
        secure_memzero(create_pin_buffer, sizeof(create_pin_buffer));
        if (s_confirm_success_cb) {
            void (*cb)(void) = s_confirm_success_cb;
            s_confirm_success_cb = NULL;
            cb();
        } else {
            seed_confirm_screen_create();
        }
    } else {
        trigger_confirm_error();
    }
}

/* ---- Key callback ---- */
static void on_btn_clicked(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;

    lv_obj_t *btn = (lv_obj_t *)lv_event_get_target(e);
    char key = (char)(size_t)lv_obj_get_user_data(btn);

    if (ctx.reset_timer != NULL || pin_lock_active()) return;

    if (key == 'D') {
        if (ctx.pin_length > 0) {
            ctx.pin_length--;
            dot_set_empty(ctx.pin_length);
            ctx.pin_buffer[ctx.pin_length] = '\0';
            if (ctx.inline_error) {
                lv_label_set_text(ctx.inline_error, "");
            }
        }
    } else if (key == 'O') {
        if (ctx.pin_length == ctx.pin_target_len) {
            handle_complete_pin();
        }
    } else if (key >= '0' && key <= '9') {
        if (ctx.pin_length < ctx.pin_target_len) {
            dot_set_filled(ctx.pin_length);
            ctx.pin_buffer[ctx.pin_length] = key;
            ctx.pin_length++;
            ctx.pin_buffer[ctx.pin_length] = '\0';
            if (ctx.inline_error) {
                lv_label_set_text(ctx.inline_error, "");
            }
            if (ctx.pin_length == ctx.pin_target_len && ctx.mode != PIN_MODE_UNLOCK) {
                handle_complete_pin();
            }
        }
    }
}

/* ---- Helper: create keypad button ---- */
static void create_btn(lv_obj_t *parent, const btn_def_t *def)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, BTN_W, BTN_H);

    lv_obj_set_style_bg_color(btn, COLOR_SURFACE, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_border_color(btn, COLOR_BTN_BORDER, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);

    lv_obj_set_style_bg_color(btn, lv_color_hex(0x2A2A2A), LV_STATE_PRESSED);
    lv_obj_set_style_border_color(btn, lv_color_hex(0x888888), LV_STATE_PRESSED);

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, def->label);
    lv_obj_center(lbl);
    lv_obj_set_style_text_color(lbl, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_24, 0);

    if (def->value == 'D') {
        lv_obj_set_style_text_color(lbl, COLOR_BITCOIN, 0);
    }
    if (def->value == 'O') {
        lv_obj_set_style_text_color(lbl, COLOR_BITCOIN, 0);
        lv_obj_set_style_border_color(btn, COLOR_BITCOIN, 0);
        lv_obj_set_style_border_width(btn, 2, 0);
    }

    lv_obj_add_event_cb(btn, on_btn_clicked, LV_EVENT_CLICKED, NULL);
    lv_obj_set_user_data(btn, (void *)(size_t)def->value);
}

/* ---- Helper: create keypad row ---- */
static void create_row(lv_obj_t *parent, const btn_def_t btns[3])
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    set_transparent(row);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, KEYPAD_COL_GAP, 0);

    for (int i = 0; i < 3; i++) {
        create_btn(row, &btns[i]);
    }
}

void pin_create(void)
{
    pin_create_mode(PIN_MODE_UNLOCK);
}

/* ---- Create PIN screen ---- */
void pin_create_mode(pin_mode_t mode)
{
    memset(&ctx, 0, sizeof(ctx));
    ctx.mode = mode;
    ctx.pin_target_len = 6;
    ctx.transition_timer = NULL;

    /* --- Screen --- */
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_size(scr, 800, 480);
    lv_obj_set_style_bg_color(scr, COLOR_SCREEN_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    /* --- Root --- */
    lv_obj_t *root = lv_obj_create(scr);
    lv_obj_set_size(root, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    set_transparent(root);
    lv_obj_align(root, LV_ALIGN_CENTER, 0, ROOT_Y_OFFSET);
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(root, FLEX_ROW_GAP, 0);

    /* --- Shake group --- */
    ctx.shake_group = lv_obj_create(root);
    lv_obj_set_size(ctx.shake_group, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    set_transparent(ctx.shake_group);
    lv_obj_set_flex_flow(ctx.shake_group, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ctx.shake_group, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(ctx.shake_group, FLEX_ROW_GAP, 0);

    /* --- Ring + Logo --- */
    lv_obj_t *ring = lv_obj_create(ctx.shake_group);
    lv_obj_set_size(ring, RING_SIZE, RING_SIZE);
    lv_obj_set_style_bg_opa(ring, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(ring, COLOR_BITCOIN, 0);
    lv_obj_set_style_border_width(ring, 2, 0);
    lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(ring, 0, 0);
    lv_obj_clear_flag(ring, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *logo = lv_img_create(ring);
    lv_img_set_src(logo, &btc_logo_pin);
    lv_obj_set_pos(logo,
                   (RING_SIZE - LOGO_RENDER_W) / 2,
                   (RING_SIZE - LOGO_RENDER_H) / 2);

    /* --- Title --- */
    lv_obj_t *title = lv_label_create(ctx.shake_group);
    if (mode == PIN_MODE_CREATE) {
        lv_label_set_text(title, "CREATE PIN");
    } else if (mode == PIN_MODE_CONFIRM) {
        lv_label_set_text(title, "CONFIRM PIN");
    } else {
        lv_label_set_text(title, "ENTER PIN");
    }
    lv_obj_set_style_text_color(title, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

    /* --- Subtitle --- */
    lv_obj_t *sub = lv_label_create(ctx.shake_group);
    if (mode == PIN_MODE_CREATE) {
        lv_label_set_text(sub, "Create a 6-digit PIN");
    } else if (mode == PIN_MODE_CONFIRM) {
        lv_label_set_text(sub, "Re-enter your 6-digit PIN");
    } else {
        lv_label_set_text(sub, "Enter your 6-digit PIN to unlock");
    }
    lv_obj_set_style_text_color(sub, COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(sub, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_align(sub, LV_TEXT_ALIGN_CENTER, 0);

    /* --- PIN Dots --- */
    lv_obj_t *dots_row = lv_obj_create(ctx.shake_group);
    lv_obj_set_size(dots_row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    set_transparent(dots_row);
    lv_obj_set_flex_flow(dots_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(dots_row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(dots_row, DOT_GAP, 0);

    for (int i = 0; i < ctx.pin_target_len; i++) {
        ctx.dots[i] = lv_obj_create(dots_row);
        lv_obj_set_size(ctx.dots[i], DOT_DIA, DOT_DIA);
        lv_obj_set_style_radius(ctx.dots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(ctx.dots[i], COLOR_SCREEN_BG, 0);
        lv_obj_set_style_bg_opa(ctx.dots[i], LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(ctx.dots[i], COLOR_INACTIVE, 0);
        lv_obj_set_style_border_width(ctx.dots[i], 2, 0);
        lv_obj_set_style_pad_all(ctx.dots[i], 0, 0);
        lv_obj_clear_flag(ctx.dots[i], LV_OBJ_FLAG_SCROLLABLE);
    }

    ctx.inline_error = lv_label_create(ctx.shake_group);
    lv_label_set_text(ctx.inline_error, "");
    lv_obj_set_style_text_color(ctx.inline_error, COLOR_ERROR, 0);
    lv_obj_set_style_text_font(ctx.inline_error, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_align(ctx.inline_error, LV_TEXT_ALIGN_CENTER, 0);

    /* --- Keypad --- */
    ctx.keypad = lv_obj_create(root);
    lv_obj_set_size(ctx.keypad, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    set_transparent(ctx.keypad);
    lv_obj_set_flex_flow(ctx.keypad, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ctx.keypad, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(ctx.keypad, KEYPAD_ROW_GAP, 0);

    create_row(ctx.keypad, BTN_ROW1);
    create_row(ctx.keypad, BTN_ROW2);
    create_row(ctx.keypad, BTN_ROW3);
    create_row(ctx.keypad, BTN_ROW4);

    /* --- Error area — ABSOLUTE POSITIONING on screen --- */
    ctx.error_area = lv_obj_create(scr);  /* child of SCREEN, not root */
    lv_obj_set_size(ctx.error_area, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    set_transparent(ctx.error_area);
    lv_obj_set_flex_flow(ctx.error_area, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ctx.error_area, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(ctx.error_area, 16, 0);
    lv_obj_align(ctx.error_area, LV_ALIGN_CENTER, 0, 25);
    lv_obj_add_flag(ctx.error_area, LV_OBJ_FLAG_HIDDEN);

    /* Error icon: placeholder circle (TODO: convert error_icon_pin.png to C array) */
    lv_obj_t *err_circle = lv_obj_create(ctx.error_area);
    lv_obj_set_size(err_circle, ERROR_ICON_SIZE, ERROR_ICON_SIZE);
    lv_obj_set_style_radius(err_circle, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(err_circle, COLOR_ERROR, 0);
    lv_obj_set_style_bg_opa(err_circle, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(err_circle, 0, 0);
    lv_obj_set_style_pad_all(err_circle, 0, 0);
    lv_obj_clear_flag(err_circle, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *err_mark = lv_label_create(err_circle);
    lv_label_set_text(err_mark, "!");
    lv_obj_set_style_text_color(err_mark, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(err_mark, &lv_font_montserrat_24, 0);
    lv_obj_center(err_mark);

    /* Error text */
    ctx.error_text = lv_label_create(ctx.error_area);
    lv_label_set_text(ctx.error_text, "Incorrect PIN");
    lv_obj_set_style_text_color(ctx.error_text, COLOR_ERROR, 0);
    lv_obj_set_style_text_font(ctx.error_text, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_align(ctx.error_text, LV_TEXT_ALIGN_CENTER, 0);

    /* Countdown line */
    ctx.countdown_line = lv_obj_create(ctx.error_area);
    lv_obj_set_size(ctx.countdown_line, COUNTDOWN_LINE_W, COUNTDOWN_LINE_H);
    lv_obj_set_style_bg_color(ctx.countdown_line, COLOR_ERROR, 0);
    lv_obj_set_style_bg_opa(ctx.countdown_line, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(ctx.countdown_line, 1, 0);
    lv_obj_set_style_border_width(ctx.countdown_line, 0, 0);
    lv_obj_set_style_pad_all(ctx.countdown_line, 0, 0);
    lv_obj_clear_flag(ctx.countdown_line, LV_OBJ_FLAG_SCROLLABLE);

    /* --- Success area — ABSOLUTE POSITIONING on screen --- */
    ctx.success_area = lv_obj_create(scr);
    lv_obj_set_size(ctx.success_area, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    set_transparent(ctx.success_area);
    lv_obj_set_flex_flow(ctx.success_area, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(ctx.success_area, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(ctx.success_area, 16, 0);
    lv_obj_align(ctx.success_area, LV_ALIGN_CENTER, 0, 25);
    lv_obj_add_flag(ctx.success_area, LV_OBJ_FLAG_HIDDEN);

    /* Success icon: placeholder green circle */
    lv_obj_t *succ_circle = lv_obj_create(ctx.success_area);
    lv_obj_set_size(succ_circle, SUCCESS_ICON_SIZE, SUCCESS_ICON_SIZE);
    lv_obj_set_style_radius(succ_circle, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(succ_circle, COLOR_SUCCESS, 0);
    lv_obj_set_style_bg_opa(succ_circle, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(succ_circle, 0, 0);
    lv_obj_set_style_pad_all(succ_circle, 0, 0);
    lv_obj_clear_flag(succ_circle, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *succ_mark = lv_label_create(succ_circle);
    lv_label_set_text(succ_mark, LV_SYMBOL_OK);
    lv_obj_set_style_text_color(succ_mark, COLOR_TEXT, 0);
    lv_obj_set_style_text_font(succ_mark, &lv_font_montserrat_24, 0);
    lv_obj_center(succ_mark);

    /* Success text */
    lv_obj_t *succ_text = lv_label_create(ctx.success_area);
    lv_label_set_text(succ_text, "PIN Verified");
    lv_obj_set_style_text_color(succ_text, COLOR_SUCCESS, 0);
    lv_obj_set_style_text_font(succ_text, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_align(succ_text, LV_TEXT_ALIGN_CENTER, 0);

    /* Success subtext */
    lv_obj_t *succ_subtext = lv_label_create(ctx.success_area);
    lv_label_set_text(succ_subtext, "Unlocking Wallet...");
    lv_obj_set_style_text_color(succ_subtext, COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(succ_subtext, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_align(succ_subtext, LV_TEXT_ALIGN_CENTER, 0);

    /* --- Footer --- */
    lv_obj_t *footer = lv_label_create(root);
    lv_label_set_text(footer, LV_SYMBOL_EYE_CLOSE "  Offline Secure Mode");
    lv_obj_set_style_text_color(footer, COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(footer, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_align(footer, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_opa(footer, FOOTER_OPA, 0);

    /* --- Battery --- */
    lv_obj_t *bat = lv_label_create(scr);
    lv_label_set_text(bat, LV_SYMBOL_BATTERY_FULL " 85%");
    lv_obj_set_style_text_color(bat, COLOR_BITCOIN, 0);
    lv_obj_set_style_text_font(bat, &lv_font_montserrat_14, 0);
    lv_obj_align(bat, LV_ALIGN_TOP_RIGHT, BAT_RIGHT, BAT_TOP);

    lv_scr_load(scr);

    if (mode == PIN_MODE_UNLOCK) {
        ctx.lock_until_ms = pin_lock_until_load();
        if (pin_lock_active()) {
            dots_set_all_error();
            fade_out(ctx.keypad, FADE_KEYPAD_MS);
            fade_in(ctx.error_area, FADE_ERROR_MS);
            start_countdown_line();
            start_input_lock(ctx.lock_until_ms - now_ms());
        }
    }

}
