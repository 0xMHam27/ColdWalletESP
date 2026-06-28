#include "bip32.h"

#include <stdint.h>
#include <string.h>

#include "security_utils.h"

#define BIP32_SEED_LEN 64
#define BIP32_MASTER_KEY_LEN 32
#define BIP32_PUBLIC_KEY_LEN 65
#define BIP32_HARDENED_FLAG 0x80000000U
#define BIP44_PURPOSE_ETH_ACCOUNT_0 (44U | BIP32_HARDENED_FLAG)
#define BIP44_ETH_COIN_TYPE         (60U | BIP32_HARDENED_FLAG)
#define BIP44_ACCOUNT_0             (0U | BIP32_HARDENED_FLAG)
#define BIP44_CHANGE_EXTERNAL       0U
#define BIP44_ADDRESS_INDEX_0       0U

bool wallet_generate_master_node(
    const uint8_t seed[64],
    HDNode *node
)
{
    bool ok;

    if (seed == NULL || node == NULL) {
        return false;
    }

    ok = hdnode_from_seed(seed, BIP32_SEED_LEN, SECP256K1_NAME, node);
    secure_memzero((void *)seed, BIP32_SEED_LEN);
    return ok;
}

bool wallet_bip32_master_node_from_seed(
    const uint8_t seed[64],
    wallet_bip32_master_node_t *node
)
{
    HDNode hdnode;
    bool ok;

    if (seed == NULL || node == NULL) {
        return false;
    }

    secure_memzero(node, sizeof(*node));

    ok = wallet_generate_master_node(seed, &hdnode);
    if (!ok) {
        secure_memzero(&hdnode, sizeof(hdnode));
        return false;
    }

    memcpy(node->private_key, hdnode.private_key, BIP32_MASTER_KEY_LEN);
    memcpy(node->chain_code, hdnode.chain_code, BIP32_MASTER_KEY_LEN);

    secure_memzero(&hdnode, sizeof(hdnode));
    return true;
}

bool wallet_derive_eth_account_0(
    const HDNode *master_node,
    HDNode *child_node
)
{
    static const uint32_t path[] = {
        BIP44_PURPOSE_ETH_ACCOUNT_0,
        BIP44_ETH_COIN_TYPE,
        BIP44_ACCOUNT_0,
        BIP44_CHANGE_EXTERNAL,
        BIP44_ADDRESS_INDEX_0
    };
    HDNode working_node;
    bool ok = false;

    if (master_node == NULL || child_node == NULL) {
        return false;
    }

    secure_memzero(child_node, sizeof(*child_node));
    memcpy(&working_node, master_node, sizeof(working_node));

    for (size_t i = 0; i < sizeof(path) / sizeof(path[0]); i++) {
        if (!hdnode_private_ckd(&working_node, path[i])) {
            goto cleanup;
        }
    }

    memcpy(child_node, &working_node, sizeof(*child_node));
    ok = true;

cleanup:
    secure_memzero(&working_node, sizeof(working_node));
    return ok;
}

bool wallet_get_eth_public_key(
    HDNode *child_node,
    uint8_t public_key[65]
)
{
    if (child_node == NULL || public_key == NULL) {
        return false;
    }

    secure_memzero(public_key, BIP32_PUBLIC_KEY_LEN);

    if (!hdnode_fill_public_key(child_node)) {
        return false;
    }
    if (child_node->public_key[0] != 0x04) {
        secure_memzero(public_key, BIP32_PUBLIC_KEY_LEN);
        return false;
    }

    memcpy(public_key, child_node->public_key, BIP32_PUBLIC_KEY_LEN);
    return true;
}
