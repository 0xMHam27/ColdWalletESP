/*
 * pin.h — PIN Entry Screen for ColdWalletESP (LVGL v8)
 */
#pragma once

#include "esp_err.h"
#include "lvgl.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    PIN_MODE_UNLOCK = 0,
    PIN_MODE_CREATE,
    PIN_MODE_CONFIRM
} pin_mode_t;

/**
 * Create and show the PIN entry screen.
 * Call this after splash screen completes.
 */
void pin_create(void);
void pin_create_mode(pin_mode_t mode);
void pin_set_confirm_success_cb(void (*cb)(void));
void pin_set_unlock_success_cb(void (*cb)(void));
void pin_set_unlock_failure_cb(void (*cb)(void));
esp_err_t pin_save_hash(const char *pin);
esp_err_t pin_load_hash(uint8_t hash[32]);
bool pin_verify(const char *pin);
esp_err_t pin_clear_hash(void);
void pin_clear_retry_state(void);
