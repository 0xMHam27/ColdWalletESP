#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "trezor_bip32.h"

typedef struct {
    uint8_t private_key[32];
    uint8_t chain_code[32];
} wallet_bip32_master_node_t;

bool wallet_generate_master_node(
    const uint8_t seed[64],
    HDNode *node
);

bool wallet_bip32_master_node_from_seed(
    const uint8_t seed[64],
    wallet_bip32_master_node_t *node
);

bool wallet_derive_eth_account_0(
    const HDNode *master_node,
    HDNode *child_node
);

bool wallet_get_eth_public_key(
    HDNode *child_node,
    uint8_t public_key[65]
);
