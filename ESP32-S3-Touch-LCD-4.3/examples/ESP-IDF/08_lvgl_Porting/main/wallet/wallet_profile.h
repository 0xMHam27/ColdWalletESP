#pragma once

#include <stdbool.h>
#include <stdint.h>

#define WALLET_PROFILE_NAME_LEN 32

typedef struct
{
    char wallet_name[WALLET_PROFILE_NAME_LEN];
    uint32_t last_used_nonce;
} wallet_profile_t;

bool wallet_profile_load(void);
bool wallet_profile_save(void);
const char *wallet_profile_get_name(void);
void wallet_profile_set_name(const char *name);
uint32_t wallet_profile_get_last_used_nonce(void);
bool wallet_profile_set_last_used_nonce(uint32_t nonce);
