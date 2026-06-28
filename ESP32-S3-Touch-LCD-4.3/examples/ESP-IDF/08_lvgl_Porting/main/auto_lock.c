#include "auto_lock.h"

#include "dashboard.h"
#include "pin.h"
#include "session_wipe.h"
#include "esp_log.h"
#include "lvgl.h"

#define AUTO_LOCK_TIMEOUT_MS 30000U
#ifndef LV_SYMBOL_LOCK
#define LV_SYMBOL_LOCK   LV_SYMBOL_EYE_CLOSE
#endif
#ifndef LV_SYMBOL_UNLOCK
#define LV_SYMBOL_UNLOCK LV_SYMBOL_EYE_OPEN
#endif

static const char *TAG = "auto_lock";

bool wallet_locked = false;

static uint32_t s_last_activity_ms = 0;
static bool s_initialized = false;
static bool s_lock_requested = false;
static auto_lock_timeout_t s_timeout = AUTO_LOCK_TIMEOUT_NEVER;
static lv_obj_t *s_observed_screen = NULL;
static lv_obj_t *s_previous_screen = NULL;
static lv_obj_t *s_pin_screen = NULL;

static uint32_t timeout_to_ms(void)
{
    switch (s_timeout) {
        case AUTO_LOCK_TIMEOUT_1_MINUTE:
            return 60000U;
        case AUTO_LOCK_TIMEOUT_5_MINUTES:
            return 300000U;
        case AUTO_LOCK_TIMEOUT_NEVER:
            return 0U;
        case AUTO_LOCK_TIMEOUT_30_SECONDS:
        default:
            return AUTO_LOCK_TIMEOUT_MS;
    }
}

static void unlock_success_cb(void)
{
    auto_lock_restore_previous_screen();
}

static void enter_pin_lock(void)
{
    lv_obj_t *current = lv_scr_act();

    ESP_LOGI(TAG, "Auto Lock -> PIN unlock screen");
    session_wipe_sensitive_data();
    wallet_locked = true;
    s_lock_requested = false;
    s_previous_screen = current;
    pin_set_unlock_success_cb(unlock_success_cb);
    pin_create_mode(PIN_MODE_UNLOCK);
    s_pin_screen = lv_scr_act();
}

void auto_lock_init(void)
{
    s_last_activity_ms = lv_tick_get();
    wallet_locked = false;
    s_lock_requested = false;
    s_timeout = AUTO_LOCK_TIMEOUT_NEVER;
    s_initialized = true;
}

void auto_lock_note_activity(void)
{
    if (!s_initialized || wallet_locked) {
        return;
    }

    s_last_activity_ms = lv_tick_get();
}

void auto_lock_task(void)
{
    lv_obj_t *current;
    uint32_t timeout_ms;
    uint32_t now;

    if (!s_initialized) {
        return;
    }

    if (s_lock_requested && !wallet_locked) {
        enter_pin_lock();
        return;
    }

    current = lv_scr_act();
    if (wallet_locked) {
        return;
    }

    if (current != NULL && current != s_observed_screen) {
        s_observed_screen = current;
        auto_lock_note_activity();
        return;
    }

    timeout_ms = timeout_to_ms();
    if (timeout_ms == 0U) {
        return;
    }

    now = lv_tick_get();
    if (now - s_last_activity_ms < timeout_ms) {
        return;
    }

    enter_pin_lock();
}

bool auto_lock_is_locked(void)
{
    return wallet_locked;
}

void auto_lock_restore_previous_screen(void)
{
    lv_obj_t *target = s_previous_screen;
    lv_obj_t *pin = s_pin_screen;

    wallet_locked = false;
    s_lock_requested = false;
    s_previous_screen = NULL;
    s_pin_screen = NULL;
    auto_lock_note_activity();

    ESP_LOGI(TAG, "Unlock tapped -> restore previous screen");
    if (target == NULL) {
        dashboard_create();
        s_observed_screen = lv_scr_act();
        return;
    }

    lv_scr_load(target);
    s_observed_screen = target;
    if (pin != NULL && pin != target) {
        lv_obj_del_async(pin);
    }
}

void auto_lock_request_lock(void)
{
    if (!s_initialized || wallet_locked) {
        return;
    }

    s_lock_requested = true;
}

void auto_lock_cycle_timeout(void)
{
    if (s_timeout == AUTO_LOCK_TIMEOUT_5_MINUTES) {
        s_timeout = AUTO_LOCK_TIMEOUT_NEVER;
    } else if (s_timeout == AUTO_LOCK_TIMEOUT_NEVER) {
        s_timeout = AUTO_LOCK_TIMEOUT_30_SECONDS;
    } else {
        s_timeout = (auto_lock_timeout_t)(s_timeout + 1);
    }
    auto_lock_note_activity();
}

auto_lock_timeout_t auto_lock_get_timeout(void)
{
    return s_timeout;
}

const char *auto_lock_get_timeout_label(void)
{
    switch (s_timeout) {
        case AUTO_LOCK_TIMEOUT_NEVER:
            return "Never";
        case AUTO_LOCK_TIMEOUT_30_SECONDS:
            return "30 Seconds";
        case AUTO_LOCK_TIMEOUT_1_MINUTE:
            return "1 Minute";
        case AUTO_LOCK_TIMEOUT_5_MINUTES:
            return "5 Minutes";
        default:
            return "Never";
    }
}

const char *auto_lock_get_status_symbol(void)
{
    return wallet_locked ? LV_SYMBOL_LOCK : LV_SYMBOL_UNLOCK;
}
