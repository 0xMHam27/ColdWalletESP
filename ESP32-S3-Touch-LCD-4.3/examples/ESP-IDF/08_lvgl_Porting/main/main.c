/*
 * SPDX-FileCopyrightText: 2023-2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include <string.h>

#include "waveshare_rgb_lcd_port.h"
#include "splash.h"
#include "pin.h"
#include "welcome_screen.h"
#include "auto_lock.h"
#include "wallet/address_book.h"
#include "wallet/account_manager.h"
#include "wallet/eth_address.h"
#include "wallet/signer.h"
#include "wallet/wallet_state.h"
#include "entropy_test.h"
#include "nvs_flash.h"

static const char *MAIN_TAG = "main";

static const char *REAL_SEND_TEST_CONTACT_NAME = "Simulasi Address";
static const char *REAL_SEND_TEST_CONTACT_ADDRESS = "0x20Df9B2429709e6c072F2cF4E42a6e92984b7523";

/* Timer to transition from splash to wallet-state route */
static lv_timer_t *nav_timer = NULL;

static void log_keccak_self_test(void)
{
    bool ok = signer_keccak_self_test() && wallet_eth_address_keccak_self_test();

    ESP_LOGI(MAIN_TAG, "Keccak-256(\"\") =");
    ESP_LOGI(MAIN_TAG, "c5d2460186f7233c927e7db2dcc703c0e500b653ca82273b7bfad8045d85a470");
    ESP_LOGI(MAIN_TAG, "Keccak-256(\"hello\") =");
    ESP_LOGI(MAIN_TAG, "1c8aff950685c2ed4bc3174f3472287b56d9517b9c948127319a09a7a36deac8");
    ESP_LOGI(MAIN_TAG, "KECCAK_SELF_TEST: %s", ok ? "PASS" : "FAIL");
}

static void ensure_real_send_test_contact(void)
{
    contact_t contact;
    uint8_t count = 0;

    if (!address_book_init()) {
        return;
    }

    count = address_book_count();
    for (uint8_t i = 0; i < count; i++) {
        if (address_book_get(i, &contact) &&
            strcmp(contact.address, REAL_SEND_TEST_CONTACT_ADDRESS) == 0) {
            return;
        }
    }

    if (address_book_add(REAL_SEND_TEST_CONTACT_NAME, REAL_SEND_TEST_CONTACT_ADDRESS)) {
        address_book_save();
    }
}

static void nav_after_splash_cb(lv_timer_t *timer)
{
    lv_timer_del(timer);
    nav_timer = NULL;

    if (lvgl_port_lock(-1)) {
        wallet_state_load();
        if (wallet_state_get() == WALLET_STATE_EMPTY) {
            ESP_LOGI(MAIN_TAG, "[NAV] Splash complete, loading Welcome screen");
            welcome_screen_create();
        } else {
            pin_create_mode(PIN_MODE_UNLOCK);
        }
        lvgl_port_unlock();
    }
}

void app_main()
{
    ESP_LOGI(MAIN_TAG, "[BOOT] ColdWalletESP starting");
    log_keccak_self_test();
    entropy_test_run_once();

    esp_err_t nvs_err = nvs_flash_init();
    if (nvs_err == ESP_ERR_NVS_NO_FREE_PAGES || nvs_err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        nvs_err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(nvs_err);

    account_manager_load();
    account_manager_set_active(ACCOUNT_BNB);
    account_manager_save();
    ensure_real_send_test_contact();

    waveshare_esp32_s3_rgb_lcd_init();
    auto_lock_init();

    ESP_LOGI(MAIN_TAG, "[SPLASH] Displaying splash screen");
    if (lvgl_port_lock(-1)) {
        splash_create();
        lvgl_port_unlock();
    }

    /* Transition after splash completes (10 seconds) */
    nav_timer = lv_timer_create(nav_after_splash_cb, 10000, NULL);
    lv_timer_set_repeat_count(nav_timer, 1);

    ESP_LOGI(MAIN_TAG, "[BOOT] Init complete, waiting for splash");
}
