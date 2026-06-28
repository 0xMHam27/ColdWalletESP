#include "account_manager.h"

#include <string.h>

#include "address_context.h"
#include "nvs.h"

#define ACCOUNT_MANAGER_NVS_NAMESPACE "wallet"
#define ACCOUNT_MANAGER_NVS_KEY       "active_account"
#define ACCOUNT_MANAGER_BTC_PLACEHOLDER "bc1qxxxxxxxxxxxxxxxx"
#define ACCOUNT_MANAGER_NO_BNB_ADDRESS "No wallet initialized"

static account_state_t s_account_state = {
    .active = ACCOUNT_BNB,
    .bnb_address = ACCOUNT_MANAGER_NO_BNB_ADDRESS,
    .btc_address = ACCOUNT_MANAGER_BTC_PLACEHOLDER,
};

static bool account_manager_is_valid_type(account_type_t type)
{
    return type == ACCOUNT_BNB || type == ACCOUNT_BTC;
}

static void account_manager_refresh_addresses(void)
{
    char eth_address[43];

    if (wallet_address_get_eth(eth_address)) {
        memcpy(s_account_state.bnb_address, eth_address, sizeof(s_account_state.bnb_address));
    } else {
        strncpy(s_account_state.bnb_address,
                ACCOUNT_MANAGER_NO_BNB_ADDRESS,
                sizeof(s_account_state.bnb_address) - 1);
        s_account_state.bnb_address[sizeof(s_account_state.bnb_address) - 1] = '\0';
    }

    strncpy(s_account_state.btc_address,
            ACCOUNT_MANAGER_BTC_PLACEHOLDER,
            sizeof(s_account_state.btc_address) - 1);
    s_account_state.btc_address[sizeof(s_account_state.btc_address) - 1] = '\0';
}

bool account_manager_load(void)
{
    nvs_handle_t handle;
    uint8_t active = ACCOUNT_BNB;
    esp_err_t err = nvs_open(ACCOUNT_MANAGER_NVS_NAMESPACE, NVS_READONLY, &handle);

    account_manager_refresh_addresses();

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        s_account_state.active = ACCOUNT_BNB;
        return true;
    }
    if (err != ESP_OK) {
        s_account_state.active = ACCOUNT_BNB;
        return false;
    }

    err = nvs_get_u8(handle, ACCOUNT_MANAGER_NVS_KEY, &active);
    nvs_close(handle);

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        s_account_state.active = ACCOUNT_BNB;
        return true;
    }
    if (err != ESP_OK || !account_manager_is_valid_type((account_type_t)active)) {
        s_account_state.active = ACCOUNT_BNB;
        return false;
    }

    s_account_state.active = (account_type_t)active;
    return true;
}

bool account_manager_save(void)
{
    nvs_handle_t handle;
    esp_err_t err;

    if (!account_manager_is_valid_type(s_account_state.active)) {
        s_account_state.active = ACCOUNT_BNB;
    }

    err = nvs_open(ACCOUNT_MANAGER_NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        return false;
    }

    err = nvs_set_u8(handle, ACCOUNT_MANAGER_NVS_KEY, (uint8_t)s_account_state.active);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }

    nvs_close(handle);
    return err == ESP_OK;
}

account_type_t account_manager_get_active(void)
{
    if (!account_manager_is_valid_type(s_account_state.active)) {
        s_account_state.active = ACCOUNT_BNB;
    }

    return s_account_state.active;
}

void account_manager_set_active(account_type_t type)
{
    if (!account_manager_is_valid_type(type)) {
        return;
    }

    s_account_state.active = type;
}

const char *account_manager_get_address(void)
{
    account_manager_refresh_addresses();

    if (account_manager_get_active() == ACCOUNT_BTC) {
        return s_account_state.btc_address;
    }

    return s_account_state.bnb_address;
}

const char *account_manager_get_network_name(void)
{
    if (account_manager_get_active() == ACCOUNT_BTC) {
        return "Bitcoin Native";
    }

    return "BNB Smart Chain";
}
