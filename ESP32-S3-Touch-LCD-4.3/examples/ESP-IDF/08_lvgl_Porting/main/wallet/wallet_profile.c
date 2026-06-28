#include "wallet_profile.h"

#include <stdio.h>
#include <string.h>

#include "nvs.h"

#define WALLET_PROFILE_NVS_NAMESPACE "wallet"
#define WALLET_PROFILE_NVS_NAME_KEY  "profile_name"
#define WALLET_PROFILE_NVS_NONCE_KEY "last_used_nonce"
#define WALLET_PROFILE_DEFAULT_NAME  "My Cold Wallet"

static wallet_profile_t s_wallet_profile = {
    .wallet_name = WALLET_PROFILE_DEFAULT_NAME,
    .last_used_nonce = 0U,
};

static void wallet_profile_set_default(void)
{
    snprintf(s_wallet_profile.wallet_name,
             sizeof(s_wallet_profile.wallet_name),
             "%s",
             WALLET_PROFILE_DEFAULT_NAME);
    s_wallet_profile.last_used_nonce = 0U;
}

bool wallet_profile_load(void)
{
    nvs_handle_t handle;
    size_t name_len = sizeof(s_wallet_profile.wallet_name);
    esp_err_t err = nvs_open(WALLET_PROFILE_NVS_NAMESPACE, NVS_READONLY, &handle);

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        wallet_profile_set_default();
        return true;
    }
    if (err != ESP_OK) {
        wallet_profile_set_default();
        return false;
    }

    err = nvs_get_str(handle, WALLET_PROFILE_NVS_NAME_KEY,
                      s_wallet_profile.wallet_name, &name_len);

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        wallet_profile_set_default();
    } else if (err != ESP_OK ||
        s_wallet_profile.wallet_name[0] == '\0' ||
        name_len > sizeof(s_wallet_profile.wallet_name)) {
        wallet_profile_set_default();
        nvs_close(handle);
        return false;
    }

    s_wallet_profile.wallet_name[sizeof(s_wallet_profile.wallet_name) - 1] = '\0';

    err = nvs_get_u32(handle, WALLET_PROFILE_NVS_NONCE_KEY,
                      &s_wallet_profile.last_used_nonce);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        s_wallet_profile.last_used_nonce = 0U;
    } else if (err != ESP_OK) {
        s_wallet_profile.last_used_nonce = 0U;
        nvs_close(handle);
        return false;
    }

    nvs_close(handle);
    return true;
}

bool wallet_profile_save(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(WALLET_PROFILE_NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err != ESP_OK) {
        return false;
    }

    err = nvs_set_str(handle, WALLET_PROFILE_NVS_NAME_KEY,
                      s_wallet_profile.wallet_name);
    if (err == ESP_OK) {
        err = nvs_set_u32(handle, WALLET_PROFILE_NVS_NONCE_KEY,
                          s_wallet_profile.last_used_nonce);
    }
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }

    nvs_close(handle);
    return err == ESP_OK;
}

const char *wallet_profile_get_name(void)
{
    if (s_wallet_profile.wallet_name[0] == '\0') {
        wallet_profile_set_default();
    }

    return s_wallet_profile.wallet_name;
}

void wallet_profile_set_name(const char *name)
{
    if (name == NULL || name[0] == '\0') {
        wallet_profile_set_default();
        return;
    }

    snprintf(s_wallet_profile.wallet_name,
             sizeof(s_wallet_profile.wallet_name),
             "%s",
             name);
}

uint32_t wallet_profile_get_last_used_nonce(void)
{
    return s_wallet_profile.last_used_nonce;
}

bool wallet_profile_set_last_used_nonce(uint32_t nonce)
{
    s_wallet_profile.last_used_nonce = nonce;
    return wallet_profile_save();
}
