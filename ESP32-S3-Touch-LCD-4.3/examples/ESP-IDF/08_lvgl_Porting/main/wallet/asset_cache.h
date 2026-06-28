#pragma once

#include <stdbool.h>

typedef struct
{
    char btc_native[32];
    char btc_bep20[32];
    char bnb[32];
    char usdt[32];
} asset_cache_t;

bool asset_cache_load(void);
bool asset_cache_save(void);

const char *asset_cache_get_btc_native(void);
const char *asset_cache_get_btcb(void);
const char *asset_cache_get_bnb(void);
const char *asset_cache_get_usdt(void);

void asset_cache_set_btc_native(const char *v);
void asset_cache_set_btcb(const char *v);
void asset_cache_set_bnb(const char *v);
void asset_cache_set_usdt(const char *v);
