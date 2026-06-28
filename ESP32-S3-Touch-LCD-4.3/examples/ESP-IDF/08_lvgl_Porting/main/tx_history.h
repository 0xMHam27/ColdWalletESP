#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "wallet/tx_context.h"

#define TX_HISTORY_MAX_ENTRIES 20
#define TX_HISTORY_ASSET_LEN 8
#define TX_HISTORY_ADDRESS_LEN TX_CONTEXT_ADDRESS_LEN
#define TX_HISTORY_AMOUNT_LEN TX_CONTEXT_AMOUNT_LEN
#define TX_HISTORY_VALUE_LEN TX_CONTEXT_VALUE_LEN
#define TX_HISTORY_RAW_TX_LEN TX_CONTEXT_SIGNED_HEX_LEN

typedef struct {
    char asset_symbol[TX_HISTORY_ASSET_LEN];
    char recipient_address[TX_HISTORY_ADDRESS_LEN];
    char amount[TX_HISTORY_AMOUNT_LEN];
    uint32_t nonce;
    char fee[TX_HISTORY_VALUE_LEN];
    char raw_tx[TX_HISTORY_RAW_TX_LEN];
    bool exported;
} tx_history_entry_t;

size_t tx_history_count(void);
const tx_history_entry_t *tx_history_get_newest(size_t index);
bool tx_history_record_exported(const tx_context_t *tx_ctx);
