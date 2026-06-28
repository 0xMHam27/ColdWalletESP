/**
 * @file main.cpp
 * ColdWalletESP Desktop Simulator Entry Point
 *
 * LVGL v9.2.2 + SDL2 backend
 * Resolution: 800x480
 */

#include "lvgl/lvgl.h"
#include "hal/hal.h"
#include "app/navigation/nav.h"
#include "app/models/wallet_state.h"
#include "app/ui/theme/theme_wallet.h"
#include "app/ui/services/auto_lock.h"
#include "app/ui/screens/scr_splash.h"
#include "app/ui/screens/scr_pin.h"
#include "app/ui/screens/scr_welcome.h"


#include <cstdio>

#define SIM_HOR_RES 800
#define SIM_VER_RES 480

int main(int argc, char* argv[])
{
    LV_UNUSED(argc);
    LV_UNUSED(argv);

    printf("ColdWalletESP Desktop Simulator\n");
    printf("Resolution: %dx%d\n", SIM_HOR_RES, SIM_VER_RES);
    printf("LVGL: %d.%d.%d\n",
           lv_version_major(), lv_version_minor(), lv_version_patch());

    /* 1. Initialize LVGL core */
    lv_init();

    /* 2. Initialize HAL (SDL2 window + display + inputs) */
    lv_display_t* disp = hal_init(SIM_HOR_RES, SIM_VER_RES);
    if (!disp) {
        printf("ERROR: Failed to initialize display\n");
        return 1;
    }

    /* 3. Initialize custom theme */
    theme_wallet_init(disp);

    /* 4. Initialize navigation stack */
    nav_init();
    auto_lock_init();

    /* 5. Show splash screen (boot sequence) */
    lv_obj_t* splash = scr_splash_create();
    nav_push(splash, NAV_TRANS_NONE);

    /* After splash completes, route from wallet state. */
    scr_splash_set_on_complete([](void* user_data) {
        LV_UNUSED(user_data);
        if (wallet_state_get() == WALLET_STATE_EMPTY) {
            printf("[NAV] Splash complete -> welcome\n");
            lv_obj_t* welcome = welcome_screen_create();
            nav_reset(welcome, NAV_TRANS_FADE);
            return;
        }

        printf("[NAV] Splash complete -> PIN\n");
        lv_obj_t* pin = scr_pin_create();
        nav_reset(pin, NAV_TRANS_FADE);
    }, nullptr);

    printf("Simulator running...\n");

    /* 6. Main loop */
    while (1) {
        auto_lock_task();
        uint32_t ms = lv_timer_handler();
        if (ms == LV_NO_TIMER_READY) {
            ms = LV_DEF_REFR_PERIOD;
        }
        lv_delay_ms(ms);
    }

    return 0;
}
