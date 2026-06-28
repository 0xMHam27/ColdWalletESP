#include "asset_cache.h"

#include <string.h>

#include "nvs.h"

#define ASSET_CACHE_NVS_NAMESPACE "wallet"
#define ASSET_CACHE_NVS_KEY       "assets"

static asset_cache_t s_asset_cache = {
    .btc_native = "0.0",
    .btc_bep20 = "0.0",
    .bnb = "0.0",
    .usdt = "0.0",
};

static void asset_cache_set_text(char out[32], const char *value)
{
    if (value == NULL || value[0] == '\0') {
        value = "0.0";
    }

    strncpy(out, value, 31);
    out[31] = '\0';
}

static void asset_cache_set_default(void)
{
    asset_cache_set_text(s_asset_cache.btc_native, "0.0");
    asset_cache_set_text(s_asset_cache.btc_bep20, "0.0");
    asset_cache_set_text(s_asset_cache.bnb, "0.0");
    asset_cache_set_text(s_asset_cache.usdt, "0.0");
}

bool asset_cache_load(void)
{
    nvs_handle_t handle;
    size_t blob_len = sizeof(s_asset_cache);
    esp_err_t err = nvs_open(ASSET_CACHE_NVS_NAMESPACE, NVS_READONLY, &handle);

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        asset_cache_set_default();
        return true;
    }
    if (err != ESP_OK) {
        asset_cache_set_default();
        return false;
    }

    err = nvs_get_blob(handle, ASSET_CACHE_NVS_KEY, &s_asset_cache, &blob_len);
    nvs_close(handle);

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        asset_cache_set_default();
        return true;
    }
    if (err != ESP_OK || blob_len != sizeof(s_asset_cache)) {
        asset_cache_set_default();
        return false;
    }

    s_asset_cache.btc_native[31] = '\0';
    s_asset_cache.btc_bep20[31] = '\0';
    s_asset_cache.bnb[31] = '\0';
    s_asset_cache.usdt[31] = '\0';

    if (s_asset_cache.btc_native[0] == '\0') {
        asset_cache_set_btc_native("0.0");
    }
    if (s_asset_cache.btc_bep20[0] == '\0') {
        asset_cache_set_btcb("0.0");
    }
    if (s_asset_cache.bnb[0] == '\0') {
        asset_cache_set_bnb("0.0");
    }
    if (s_asset_cache.usdt[0] == '\0') {
        asset_cache_set_usdt("0.0");
    }

    return true;
}

bool asset_cache_save(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(ASSET_CACHE_NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err != ESP_OK) {
        return false;
    }

    err = nvs_set_blob(handle, ASSET_CACHE_NVS_KEY,
                       &s_asset_cache, sizeof(s_asset_cache));
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }

    nvs_close(handle);
    return err == ESP_OK;
}

const char *asset_cache_get_btc_native(void)
{
    return s_asset_cache.btc_native;
}

const char *asset_cache_get_btcb(void)
{
    return s_asset_cache.btc_bep20;
}

const char *asset_cache_get_bnb(void)
{
    return s_asset_cache.bnb;
}

const char *asset_cache_get_usdt(void)
{
    return s_asset_cache.usdt;
}

void asset_cache_set_btc_native(const char *v)
{
    asset_cache_set_text(s_asset_cache.btc_native, v);
}

void asset_cache_set_btcb(const char *v)
{
    asset_cache_set_text(s_asset_cache.btc_bep20, v);
}

void asset_cache_set_bnb(const char *v)
{
    asset_cache_set_text(s_asset_cache.bnb, v);
}

void asset_cache_set_usdt(const char *v)
{
    asset_cache_set_text(s_asset_cache.usdt, v);
}
