#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "transaction.h"

#define TX_CONTEXT_NAME_LEN 32
#define TX_CONTEXT_ADDRESS_LEN 43
#define TX_CONTEXT_AMOUNT_LEN 17
#define TX_CONTEXT_VALUE_LEN 32
#define TX_CONTEXT_SIGNED_HEX_LEN 512

typedef struct {
    tx_t current_tx;
    char recipient_name[TX_CONTEXT_NAME_LEN];
    char recipient_address[TX_CONTEXT_ADDRESS_LEN];
    char amount[TX_CONTEXT_AMOUNT_LEN];
    char nonce[TX_CONTEXT_VALUE_LEN];
    char gas_price_wei[TX_CONTEXT_VALUE_LEN];
    char gas_limit[TX_CONTEXT_VALUE_LEN];
    char chain_id[TX_CONTEXT_VALUE_LEN];
    char fee[TX_CONTEXT_VALUE_LEN];
    char total[TX_CONTEXT_VALUE_LEN];
    char signed_tx_hex[TX_CONTEXT_SIGNED_HEX_LEN];
    bool signed_status;
    bool ready;
} tx_context_t;

void tx_context_clear(void);
void tx_context_session_wipe(void);
bool tx_context_prepare(const char *recipient_name,
                        const char *recipient_address,
                        const char *amount);
bool tx_context_set_nonce(uint32_t nonce);
bool tx_context_get(tx_context_t *out);
bool tx_context_sign_current(void);
