#ifndef __TREZOR_BIP32_H__
#define __TREZOR_BIP32_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SECP256K1_NAME "secp256k1"

typedef struct {
    uint32_t depth;
    uint32_t child_num;
    uint32_t fingerprint;
    uint8_t private_key[32];
    uint8_t chain_code[32];
    uint8_t public_key[65];
} HDNode;

bool hdnode_from_seed(const uint8_t *seed, size_t seed_len,
                      const char *curve, HDNode *node);

bool hdnode_private_ckd(HDNode *node, uint32_t index);

bool hdnode_fill_public_key(HDNode *node);

#endif
