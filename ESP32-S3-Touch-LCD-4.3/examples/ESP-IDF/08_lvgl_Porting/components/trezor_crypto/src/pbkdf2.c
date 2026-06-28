#include "pbkdf2.h"

#include <string.h>

#include "hmac.h"
#include "memzero.h"

#define PBKDF2_SHA512_DIGEST_LEN 64

static void write_be32(uint32_t value, uint8_t out[4])
{
    out[0] = (uint8_t)(value >> 24);
    out[1] = (uint8_t)(value >> 16);
    out[2] = (uint8_t)(value >> 8);
    out[3] = (uint8_t)value;
}

void pbkdf2_hmac_sha512(const uint8_t *pass, size_t pass_len,
                        const uint8_t *salt, size_t salt_len,
                        uint32_t iterations,
                        uint8_t *key, size_t key_len)
{
    uint8_t salt_block[256];
    uint8_t u[PBKDF2_SHA512_DIGEST_LEN];
    uint8_t t[PBKDF2_SHA512_DIGEST_LEN];
    uint32_t block_index = 1;
    size_t offset = 0;

    if (pass == NULL || salt == NULL || key == NULL || iterations == 0 ||
        salt_len > sizeof(salt_block) - 4) {
        return;
    }

    while (offset < key_len) {
        size_t chunk_len = key_len - offset;

        memcpy(salt_block, salt, salt_len);
        write_be32(block_index, &salt_block[salt_len]);

        hmac_sha512(pass, pass_len, salt_block, salt_len + 4, u);
        memcpy(t, u, sizeof(t));

        for (uint32_t i = 1; i < iterations; i++) {
            hmac_sha512(pass, pass_len, u, sizeof(u), u);
            for (size_t j = 0; j < sizeof(t); j++) {
                t[j] ^= u[j];
            }
        }

        if (chunk_len > sizeof(t)) {
            chunk_len = sizeof(t);
        }
        memcpy(&key[offset], t, chunk_len);
        offset += chunk_len;
        block_index++;
    }

    memzero(salt_block, sizeof(salt_block));
    memzero(u, sizeof(u));
    memzero(t, sizeof(t));
}
