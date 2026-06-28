#include "hmac.h"

#include <string.h>

#include "memzero.h"
#include "sha2.h"

#define HMAC_SHA512_BLOCK_LEN 128
#define HMAC_SHA512_DIGEST_LEN 64

void hmac_sha512(const uint8_t *key, size_t key_len,
                 const uint8_t *msg, size_t msg_len,
                 uint8_t hmac[HMAC_SHA512_DIGEST_LEN])
{
    uint8_t key_block[HMAC_SHA512_BLOCK_LEN] = {0};
    uint8_t inner_pad[HMAC_SHA512_BLOCK_LEN];
    uint8_t outer_pad[HMAC_SHA512_BLOCK_LEN];
    uint8_t inner_hash[HMAC_SHA512_DIGEST_LEN];
    SHA512_CTX ctx;

    if (key_len > HMAC_SHA512_BLOCK_LEN) {
        sha512_Raw(key, key_len, key_block);
    } else if (key_len > 0) {
        memcpy(key_block, key, key_len);
    }

    for (size_t i = 0; i < HMAC_SHA512_BLOCK_LEN; i++) {
        inner_pad[i] = key_block[i] ^ 0x36;
        outer_pad[i] = key_block[i] ^ 0x5c;
    }

    sha512_Init(&ctx);
    sha512_Update(&ctx, inner_pad, sizeof(inner_pad));
    sha512_Update(&ctx, msg, msg_len);
    sha512_Final(&ctx, inner_hash);

    sha512_Init(&ctx);
    sha512_Update(&ctx, outer_pad, sizeof(outer_pad));
    sha512_Update(&ctx, inner_hash, sizeof(inner_hash));
    sha512_Final(&ctx, hmac);

    memzero(&ctx, sizeof(ctx));
    memzero(key_block, sizeof(key_block));
    memzero(inner_pad, sizeof(inner_pad));
    memzero(outer_pad, sizeof(outer_pad));
    memzero(inner_hash, sizeof(inner_hash));
}
