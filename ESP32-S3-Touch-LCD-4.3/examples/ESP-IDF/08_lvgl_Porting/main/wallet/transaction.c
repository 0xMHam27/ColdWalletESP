#include "transaction.h"

#include <string.h>

#define TX_ETH_ADDRESS_LEN 43
#define TX_DEFAULT_GAS_LIMIT 21000ULL
#define TX_DEFAULT_CHAIN_ID 56U

static bool is_valid_eth_address(const char *address)
{
    return address != NULL &&
           strlen(address) > 2 &&
           strncmp(address, "0x", 2) == 0 &&
           strnlen(address, TX_ETH_ADDRESS_LEN + 1) < TX_ETH_ADDRESS_LEN + 1;
}

bool tx_init(tx_t *tx)
{
    if (tx == NULL) {
        return false;
    }

    memset(tx, 0, sizeof(*tx));
    tx->gas_limit = TX_DEFAULT_GAS_LIMIT;
    tx->chain_id = TX_DEFAULT_CHAIN_ID;
    return true;
}

bool tx_set_to(tx_t *tx, const char *address)
{
    if (tx == NULL || !is_valid_eth_address(address)) {
        return false;
    }

    memset(tx->to, 0, sizeof(tx->to));
    strncpy(tx->to, address, sizeof(tx->to) - 1);
    return true;
}

bool tx_set_amount(tx_t *tx, uint64_t amount)
{
    if (tx == NULL) {
        return false;
    }

    tx->amount_wei = amount;
    return true;
}

bool tx_set_nonce(tx_t *tx, uint32_t nonce)
{
    if (tx == NULL) {
        return false;
    }

    tx->nonce = nonce;
    return true;
}

bool tx_set_chain(tx_t *tx, uint32_t id)
{
    if (tx == NULL) {
        return false;
    }

    tx->chain_id = id;
    return true;
}
