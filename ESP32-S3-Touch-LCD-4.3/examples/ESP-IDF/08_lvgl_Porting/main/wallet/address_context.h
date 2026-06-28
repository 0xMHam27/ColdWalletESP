#pragma once

#include <stdbool.h>

bool wallet_address_set_eth(const char address[43]);
bool wallet_address_get_eth(char address[43]);
bool wallet_address_prepare_from_mnemonic(const char mnemonic[12][16]);
void wallet_address_clear(void);
