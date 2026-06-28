#pragma once

#include "esp_err.h"

typedef enum {
    WALLET_STATE_EMPTY = 0,
    WALLET_STATE_READY = 1
} wallet_state_t;

wallet_state_t wallet_state_get(void);
void wallet_state_set(wallet_state_t state);
esp_err_t wallet_state_save(void);
esp_err_t wallet_state_load(void);
esp_err_t wallet_state_erase(void);
