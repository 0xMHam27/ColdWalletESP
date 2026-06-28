#include "eth_address.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "security_utils.h"

#define ETH_PUBLIC_KEY_LEN 65
#define ETH_ADDRESS_LEN 43
#define KECCAK_RATE 136
#define KECCAK_STATE_WORDS 25

static const uint64_t KECCAK_ROUND_CONSTANTS[24] = {
    0x0000000000000001ULL, 0x0000000000008082ULL,
    0x800000000000808AULL, 0x8000000080008000ULL,
    0x000000000000808BULL, 0x0000000080000001ULL,
    0x8000000080008081ULL, 0x8000000000008009ULL,
    0x000000000000008AULL, 0x0000000000000088ULL,
    0x0000000080008009ULL, 0x000000008000000AULL,
    0x000000008000808BULL, 0x800000000000008BULL,
    0x8000000000008089ULL, 0x8000000000008003ULL,
    0x8000000000008002ULL, 0x8000000000000080ULL,
    0x000000000000800AULL, 0x800000008000000AULL,
    0x8000000080008081ULL, 0x8000000000008080ULL,
    0x0000000080000001ULL, 0x8000000080008008ULL
};

static const uint8_t KECCAK_ROTATION_OFFSETS[25] = {
     0,  1, 62, 28, 27,
    36, 44,  6, 55, 20,
     3, 10, 43, 25, 39,
    41, 45, 15, 21,  8,
    18,  2, 61, 56, 14
};

static uint64_t rotl64(uint64_t value, uint8_t shift)
{
    return shift == 0 ? value : ((value << shift) | (value >> (64U - shift)));
}

static uint64_t load_le64(const uint8_t *src)
{
    uint64_t value = 0;

    for (size_t i = 0; i < 8; i++) {
        value |= ((uint64_t)src[i]) << (8U * i);
    }

    return value;
}

static void store_le64(uint8_t *dst, uint64_t value)
{
    for (size_t i = 0; i < 8; i++) {
        dst[i] = (uint8_t)(value >> (8U * i));
    }
}

static void keccak_f1600(uint64_t state[25])
{
    uint64_t c[5];
    uint64_t d[5];
    uint64_t b[25];

    for (size_t round = 0; round < 24; round++) {
        for (size_t x = 0; x < 5; x++) {
            c[x] = state[x] ^ state[x + 5] ^ state[x + 10] ^
                   state[x + 15] ^ state[x + 20];
        }
        for (size_t x = 0; x < 5; x++) {
            d[x] = c[(x + 4) % 5] ^ rotl64(c[(x + 1) % 5], 1);
        }
        for (size_t x = 0; x < 5; x++) {
            for (size_t y = 0; y < 5; y++) {
                state[x + 5 * y] ^= d[x];
            }
        }

        for (size_t x = 0; x < 5; x++) {
            for (size_t y = 0; y < 5; y++) {
                size_t index = x + 5 * y;
                size_t new_x = y;
                size_t new_y = (2 * x + 3 * y) % 5;
                b[new_x + 5 * new_y] =
                    rotl64(state[index], KECCAK_ROTATION_OFFSETS[index]);
            }
        }

        for (size_t x = 0; x < 5; x++) {
            for (size_t y = 0; y < 5; y++) {
                state[x + 5 * y] = b[x + 5 * y] ^
                    ((~b[((x + 1) % 5) + 5 * y]) &
                     b[((x + 2) % 5) + 5 * y]);
            }
        }

        state[0] ^= KECCAK_ROUND_CONSTANTS[round];
    }

    secure_memzero(c, sizeof(c));
    secure_memzero(d, sizeof(d));
    secure_memzero(b, sizeof(b));
}

static void keccak256(const uint8_t *input, size_t input_len, uint8_t hash[32])
{
    uint64_t state[KECCAK_STATE_WORDS];
    uint8_t block[KECCAK_RATE];
    size_t offset = 0;

    secure_memzero(state, sizeof(state));

    while (input_len - offset >= KECCAK_RATE) {
        for (size_t i = 0; i < KECCAK_RATE / 8; i++) {
            state[i] ^= load_le64(&input[offset + i * 8]);
        }
        keccak_f1600(state);
        offset += KECCAK_RATE;
    }

    secure_memzero(block, sizeof(block));
    for (size_t i = 0; i < input_len - offset; i++) {
        block[i] = input[offset + i];
    }
    block[input_len - offset] = 0x01;
    block[KECCAK_RATE - 1] |= 0x80;

    for (size_t i = 0; i < KECCAK_RATE / 8; i++) {
        state[i] ^= load_le64(&block[i * 8]);
    }
    keccak_f1600(state);

    for (size_t i = 0; i < 4; i++) {
        store_le64(&hash[i * 8], state[i]);
    }

    secure_memzero(block, sizeof(block));
    secure_memzero(state, sizeof(state));
}

bool wallet_eth_address_keccak_self_test(void)
{
    static const uint8_t expected_empty[32] = {
        0xc5, 0xd2, 0x46, 0x01, 0x86, 0xf7, 0x23, 0x3c,
        0x92, 0x7e, 0x7d, 0xb2, 0xdc, 0xc7, 0x03, 0xc0,
        0xe5, 0x00, 0xb6, 0x53, 0xca, 0x82, 0x27, 0x3b,
        0x7b, 0xfa, 0xd8, 0x04, 0x5d, 0x85, 0xa4, 0x70
    };
    static const uint8_t expected_hello[32] = {
        0x1c, 0x8a, 0xff, 0x95, 0x06, 0x85, 0xc2, 0xed,
        0x4b, 0xc3, 0x17, 0x4f, 0x34, 0x72, 0x28, 0x7b,
        0x56, 0xd9, 0x51, 0x7b, 0x9c, 0x94, 0x81, 0x27,
        0x31, 0x9a, 0x09, 0xa7, 0xa3, 0x6d, 0xea, 0xc8
    };
    static const uint8_t hello[] = "hello";
    uint8_t hash[32];
    bool ok;

    keccak256(NULL, 0, hash);
    ok = memcmp(hash, expected_empty, sizeof(hash)) == 0;
    keccak256(hello, sizeof(hello) - 1, hash);
    ok = ok && memcmp(hash, expected_hello, sizeof(hash)) == 0;

    secure_memzero(hash, sizeof(hash));
    return ok;
}

bool wallet_generate_eth_address(
    const uint8_t public_key[65],
    char address[43]
)
{
    static const char hex[] = "0123456789abcdef";
    uint8_t hash[32];

    if (public_key == NULL || address == NULL || public_key[0] != 0x04) {
        return false;
    }

    keccak256(&public_key[1], ETH_PUBLIC_KEY_LEN - 1, hash);

    address[0] = '0';
    address[1] = 'x';
    for (size_t i = 0; i < 20; i++) {
        uint8_t byte = hash[12 + i];
        address[2 + i * 2] = hex[byte >> 4];
        address[3 + i * 2] = hex[byte & 0x0F];
    }
    address[ETH_ADDRESS_LEN - 1] = '\0';

    secure_memzero(hash, sizeof(hash));
    return true;
}
