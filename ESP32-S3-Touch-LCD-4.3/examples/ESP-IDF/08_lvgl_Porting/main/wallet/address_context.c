#include "address_context.h"

#include <string.h>

#include "bip32.h"
#include "eth_address.h"
#include "security_utils.h"
#include "seed.h"
#include "signer.h"

#define ETH_ADDRESS_LEN 43

static char s_eth_address[ETH_ADDRESS_LEN];
static bool s_eth_address_ready;

static bool is_lower_hex_char(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
}

bool wallet_address_set_eth(const char address[43])
{
    if (address == NULL || address[0] != '0' || address[1] != 'x') {
        return false;
    }

    for (size_t i = 2; i < ETH_ADDRESS_LEN - 1; i++) {
        if (!is_lower_hex_char(address[i])) {
            return false;
        }
    }
    if (address[ETH_ADDRESS_LEN - 1] != '\0') {
        return false;
    }

    memcpy(s_eth_address, address, ETH_ADDRESS_LEN);
    s_eth_address_ready = true;
    return true;
}

bool wallet_address_get_eth(char address[43])
{
    if (address == NULL || !s_eth_address_ready) {
        return false;
    }

    memcpy(address, s_eth_address, ETH_ADDRESS_LEN);
    return true;
}

bool wallet_address_prepare_from_mnemonic(const char mnemonic[12][16])
{
    uint8_t seed[64];
    HDNode master_node;
    HDNode child_node;
    uint8_t public_key[65];
    char address[ETH_ADDRESS_LEN];
    bool ok = false;

    secure_memzero(seed, sizeof(seed));
    secure_memzero(&master_node, sizeof(master_node));
    secure_memzero(&child_node, sizeof(child_node));
    secure_memzero(public_key, sizeof(public_key));
    secure_memzero(address, sizeof(address));
    wallet_address_clear();

    if (mnemonic == NULL) {
        goto cleanup;
    }
    if (!wallet_generate_seed(mnemonic, seed)) {
        goto cleanup;
    }
    if (!wallet_generate_master_node(seed, &master_node)) {
        goto cleanup;
    }
    if (!wallet_derive_eth_account_0(&master_node, &child_node)) {
        goto cleanup;
    }
    if (!wallet_get_eth_public_key(&child_node, public_key) ||
        !wallet_generate_eth_address(public_key, address) ||
        !signer_set_account_private_key(child_node.private_key) ||
        !signer_verify_matches_address(address)) {
        goto cleanup;
    }

    ok = wallet_address_set_eth(address);

cleanup:
    secure_memzero(seed, sizeof(seed));
    secure_memzero(&master_node, sizeof(master_node));
    secure_memzero(&child_node, sizeof(child_node));
    secure_memzero(public_key, sizeof(public_key));
    secure_memzero(address, sizeof(address));
    return ok;
}

void wallet_address_clear(void)
{
    signer_clear_account_private_key();
    secure_memzero(s_eth_address, sizeof(s_eth_address));
    s_eth_address_ready = false;
}
