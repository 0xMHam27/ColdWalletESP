#include "auto_lock.h"

#include "screens/scr_dashboard.h"
#include "screens/scr_lock.h"
#include <cstdio>

static constexpr uint32_t AUTO_LOCK_TIMEOUT_MS = 30000;

bool wallet_locked = false;

static uint32_t s_last_activity_ms = 0;
static bool s_initialized = false;
static lv_obj_t* s_previous_screen = nullptr;

void auto_lock_init(void)
{
    s_last_activity_ms = lv_tick_get();
    wallet_locked = false;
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
    if (!s_initialized || wallet_locked) {
        return;
    }

    uint32_t now = lv_tick_get();
    if (now - s_last_activity_ms < AUTO_LOCK_TIMEOUT_MS) {
        return;
    }

    printf("[AUTO_LOCK] 30s inactivity timeout -> lock screen\n");
    wallet_locked = true;
    s_previous_screen = lv_screen_active();
    lv_obj_t* lock = scr_lock_create();
    lv_screen_load_anim(lock, LV_SCR_LOAD_ANIM_FADE_IN, 200, 0, false);
}

bool auto_lock_is_locked(void)
{
    return wallet_locked;
}

void auto_lock_restore_previous_screen(void)
{
    lv_obj_t* target = s_previous_screen;

    wallet_locked = false;
    s_previous_screen = nullptr;
    auto_lock_note_activity();

    if (target == nullptr) {
        target = scr_dashboard_create();
    }

    printf("[AUTO_LOCK] Unlock tapped -> restore previous screen\n");
    lv_screen_load_anim(target, LV_SCR_LOAD_ANIM_FADE_IN, 200, 0, true);
}
