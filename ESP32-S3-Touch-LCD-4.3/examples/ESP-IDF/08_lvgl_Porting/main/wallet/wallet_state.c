#include "wallet_state.h"

#include "nvs.h"

#include "address_context.h"

#define WALLET_NVS_NAMESPACE "wallet"
#define WALLET_NVS_STATE_KEY "state"

static wallet_state_t s_wallet_state = WALLET_STATE_EMPTY;

wallet_state_t wallet_state_get(void)
{
    return s_wallet_state;
}

void wallet_state_set(wallet_state_t state)
{
    s_wallet_state = (state == WALLET_STATE_READY) ? WALLET_STATE_READY : WALLET_STATE_EMPTY;
}

esp_err_t wallet_state_save(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(WALLET_NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err != ESP_OK) {
        return err;
    }

    err = nvs_set_u8(handle, WALLET_NVS_STATE_KEY, (uint8_t)s_wallet_state);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }

    nvs_close(handle);
    return err;
}

esp_err_t wallet_state_load(void)
{
    nvs_handle_t handle;
    uint8_t stored_state = WALLET_STATE_EMPTY;
    esp_err_t err = nvs_open(WALLET_NVS_NAMESPACE, NVS_READONLY, &handle);

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        s_wallet_state = WALLET_STATE_EMPTY;
        return ESP_OK;
    }
    if (err != ESP_OK) {
        s_wallet_state = WALLET_STATE_EMPTY;
        return err;
    }

    err = nvs_get_u8(handle, WALLET_NVS_STATE_KEY, &stored_state);
    nvs_close(handle);

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        s_wallet_state = WALLET_STATE_EMPTY;
        return ESP_OK;
    }
    if (err != ESP_OK) {
        s_wallet_state = WALLET_STATE_EMPTY;
        return err;
    }

    wallet_state_set((wallet_state_t)stored_state);
    return ESP_OK;
}

esp_err_t wallet_state_erase(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(WALLET_NVS_NAMESPACE, NVS_READWRITE, &handle);

    s_wallet_state = WALLET_STATE_EMPTY;
    wallet_address_clear();

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return ESP_OK;
    }
    if (err != ESP_OK) {
        return err;
    }

    err = nvs_erase_key(handle, WALLET_NVS_STATE_KEY);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        err = ESP_OK;
    }
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }

    nvs_close(handle);
    return err;
}
