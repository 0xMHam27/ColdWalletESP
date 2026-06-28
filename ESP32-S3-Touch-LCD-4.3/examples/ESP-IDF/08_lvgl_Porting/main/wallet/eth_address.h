#pragma once

#include <stdbool.h>
#include <stdint.h>

bool wallet_generate_eth_address(
    const uint8_t public_key[65],
    char address[43]
);
bool wallet_eth_address_keccak_self_test(void);
