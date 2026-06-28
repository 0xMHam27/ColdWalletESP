#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    char to[43];
    uint64_t amount_wei;
    uint64_t gas_limit;
    uint64_t gas_price;
    uint32_t nonce;
    uint32_t chain_id;
} tx_t;

bool tx_init(tx_t *tx);
bool tx_set_to(tx_t *tx, const char *address);
bool tx_set_amount(tx_t *tx, uint64_t amount);
bool tx_set_nonce(tx_t *tx, uint32_t nonce);
bool tx_set_chain(tx_t *tx, uint32_t id);
