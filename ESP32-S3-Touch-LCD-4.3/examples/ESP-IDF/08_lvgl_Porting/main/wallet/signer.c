#include "signer.h"

#include <string.h>

#include "esp_random.h"
#include "mbedtls/bignum.h"
#include "mbedtls/ecdsa.h"
#include "mbedtls/ecp.h"
#include "eth_address.h"
#include "security_utils.h"

#define SIGNER_HASH_LEN 32
#define SIGNER_PRIVATE_KEY_LEN 32
#define SIGNER_PUBLIC_KEY_LEN 65
#define SIGNER_EIP155_CHAIN_ID 56U
#define KECCAK_RATE 136
#define KECCAK_STATE_WORDS 25

static uint8_t s_account_private_key[SIGNER_PRIVATE_KEY_LEN];
static uint8_t s_account_public_key[SIGNER_PUBLIC_KEY_LEN];
static bool s_account_private_key_ready;
static bool s_account_public_key_ready;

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

static int signer_rng(void *ctx, unsigned char *buf, size_t len)
{
    (void)ctx;
    esp_fill_random(buf, len);
    return 0;
}

static bool write_public_key(mbedtls_ecp_group *group,
                             const mbedtls_mpi *private_key,
                             uint8_t public_key[SIGNER_PUBLIC_KEY_LEN])
{
    mbedtls_ecp_point q;
    size_t olen = 0;
    bool ok = false;

    if (group == NULL || private_key == NULL || public_key == NULL) {
        return false;
    }

    mbedtls_ecp_point_init(&q);
    if (mbedtls_ecp_mul(group, &q, private_key, &group->G,
                        signer_rng, NULL) != 0 ||
        mbedtls_ecp_point_write_binary(group, &q,
                                       MBEDTLS_ECP_PF_UNCOMPRESSED,
                                       &olen,
                                       public_key,
                                       SIGNER_PUBLIC_KEY_LEN) != 0 ||
        olen != SIGNER_PUBLIC_KEY_LEN ||
        public_key[0] != 0x04) {
        goto cleanup;
    }

    ok = true;

cleanup:
    mbedtls_ecp_point_free(&q);
    return ok;
}

static char lower_hex_char(char c)
{
    if (c >= 'A' && c <= 'F') {
        return (char)(c - 'A' + 'a');
    }
    return c;
}

static bool address_equal_lowercase(const char *a, const char *b)
{
    if (a == NULL || b == NULL) {
        return false;
    }

    for (size_t i = 0; i < 43U; i++) {
        if (lower_hex_char(a[i]) != lower_hex_char(b[i])) {
            return false;
        }
        if (a[i] == '\0') {
            return i == 42U;
        }
    }

    return false;
}

static bool mpi_is_odd(const mbedtls_mpi *value)
{
    return value != NULL && mbedtls_mpi_get_bit(value, 0) != 0;
}

static bool is_low_s(const mbedtls_ecp_group *group, const mbedtls_mpi *s)
{
    mbedtls_mpi half_n;
    bool ok = false;

    if (group == NULL || s == NULL) {
        return false;
    }

    mbedtls_mpi_init(&half_n);
    if (mbedtls_mpi_copy(&half_n, &group->N) == 0 &&
        mbedtls_mpi_shift_r(&half_n, 1) == 0 &&
        mbedtls_mpi_cmp_mpi(s, &half_n) <= 0) {
        ok = true;
    }
    mbedtls_mpi_free(&half_n);
    return ok;
}

static bool normalize_low_s(const mbedtls_ecp_group *group, mbedtls_mpi *s)
{
    if (group == NULL || s == NULL) {
        return false;
    }

    if (is_low_s(group, s)) {
        return true;
    }

    return mbedtls_mpi_sub_mpi(s, &group->N, s) == 0;
}

static bool recover_public_key(const mbedtls_ecp_group *source_group,
                               const uint8_t hash[SIGNER_HASH_LEN],
                               const mbedtls_mpi *r,
                               const mbedtls_mpi *s,
                               uint8_t recid,
                               uint8_t public_key[SIGNER_PUBLIC_KEY_LEN])
{
    mbedtls_ecp_group group;
    mbedtls_ecp_point r_point;
    mbedtls_ecp_point q;
    mbedtls_mpi x;
    mbedtls_mpi alpha;
    mbedtls_mpi exponent;
    mbedtls_mpi e;
    mbedtls_mpi r_inv;
    mbedtls_mpi u1;
    mbedtls_mpi u2;
    size_t olen = 0;
    bool ok = false;

    if (source_group == NULL || hash == NULL || r == NULL || s == NULL ||
        public_key == NULL || recid > 1U) {
        return false;
    }

    mbedtls_ecp_group_init(&group);
    mbedtls_ecp_point_init(&r_point);
    mbedtls_ecp_point_init(&q);
    mbedtls_mpi_init(&x);
    mbedtls_mpi_init(&alpha);
    mbedtls_mpi_init(&exponent);
    mbedtls_mpi_init(&e);
    mbedtls_mpi_init(&r_inv);
    mbedtls_mpi_init(&u1);
    mbedtls_mpi_init(&u2);

    if (mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256K1) != 0 ||
        mbedtls_mpi_cmp_mpi(&group.N, &source_group->N) != 0 ||
        mbedtls_mpi_cmp_int(r, 1) < 0 ||
        mbedtls_mpi_cmp_mpi(r, &group.N) >= 0 ||
        mbedtls_mpi_cmp_int(s, 1) < 0 ||
        mbedtls_mpi_cmp_mpi(s, &group.N) >= 0) {
        goto cleanup;
    }

    if (mbedtls_mpi_copy(&x, r) != 0 ||
        mbedtls_mpi_cmp_mpi(&x, &group.P) >= 0) {
        goto cleanup;
    }

    if (mbedtls_mpi_mul_mpi(&alpha, &x, &x) != 0 ||
        mbedtls_mpi_mod_mpi(&alpha, &alpha, &group.P) != 0 ||
        mbedtls_mpi_mul_mpi(&alpha, &alpha, &x) != 0 ||
        mbedtls_mpi_add_int(&alpha, &alpha, 7) != 0 ||
        mbedtls_mpi_mod_mpi(&alpha, &alpha, &group.P) != 0 ||
        mbedtls_mpi_add_int(&exponent, &group.P, 1) != 0 ||
        mbedtls_mpi_shift_r(&exponent, 2) != 0 ||
        mbedtls_mpi_exp_mod(&r_point.MBEDTLS_PRIVATE(Y), &alpha, &exponent, &group.P, NULL) != 0 ||
        mbedtls_mpi_copy(&r_point.MBEDTLS_PRIVATE(X), &x) != 0 ||
        mbedtls_mpi_lset(&r_point.MBEDTLS_PRIVATE(Z), 1) != 0) {
        goto cleanup;
    }

    if (mpi_is_odd(&r_point.MBEDTLS_PRIVATE(Y)) != (recid != 0U) &&
        mbedtls_mpi_sub_mpi(&r_point.MBEDTLS_PRIVATE(Y), &group.P,
                            &r_point.MBEDTLS_PRIVATE(Y)) != 0) {
        goto cleanup;
    }

    if (mbedtls_ecp_check_pubkey(&group, &r_point) != 0 ||
        mbedtls_mpi_read_binary(&e, hash, SIGNER_HASH_LEN) != 0 ||
        mbedtls_mpi_mod_mpi(&e, &e, &group.N) != 0 ||
        mbedtls_mpi_inv_mod(&r_inv, r, &group.N) != 0 ||
        mbedtls_mpi_mul_mpi(&u1, &e, &r_inv) != 0 ||
        mbedtls_mpi_mod_mpi(&u1, &u1, &group.N) != 0 ||
        (mbedtls_mpi_cmp_int(&u1, 0) != 0 &&
         mbedtls_mpi_sub_mpi(&u1, &group.N, &u1) != 0) ||
        mbedtls_mpi_mul_mpi(&u2, s, &r_inv) != 0 ||
        mbedtls_mpi_mod_mpi(&u2, &u2, &group.N) != 0 ||
        mbedtls_ecp_muladd(&group, &q, &u1, &group.G, &u2, &r_point) != 0 ||
        mbedtls_ecp_point_write_binary(&group, &q,
                                       MBEDTLS_ECP_PF_UNCOMPRESSED,
                                       &olen,
                                       public_key,
                                       SIGNER_PUBLIC_KEY_LEN) != 0 ||
        olen != SIGNER_PUBLIC_KEY_LEN ||
        public_key[0] != 0x04) {
        goto cleanup;
    }

    ok = true;

cleanup:
    mbedtls_mpi_free(&u2);
    mbedtls_mpi_free(&u1);
    mbedtls_mpi_free(&r_inv);
    mbedtls_mpi_free(&e);
    mbedtls_mpi_free(&exponent);
    mbedtls_mpi_free(&alpha);
    mbedtls_mpi_free(&x);
    mbedtls_ecp_point_free(&q);
    mbedtls_ecp_point_free(&r_point);
    mbedtls_ecp_group_free(&group);
    return ok;
}

static bool find_recovery_v(const mbedtls_ecp_group *group,
                            const uint8_t hash[SIGNER_HASH_LEN],
                            const mbedtls_mpi *r,
                            const mbedtls_mpi *s,
                            uint8_t *v)
{
    uint8_t recovered[SIGNER_PUBLIC_KEY_LEN];

    if (group == NULL || hash == NULL || r == NULL || s == NULL || v == NULL ||
        !s_account_public_key_ready) {
        return false;
    }

    for (uint8_t recid = 0; recid <= 1U; recid++) {
        secure_memzero(recovered, sizeof(recovered));
        if (recover_public_key(group, hash, r, s, recid, recovered) &&
            memcmp(recovered, s_account_public_key, SIGNER_PUBLIC_KEY_LEN) == 0) {
            *v = (uint8_t)(27U + recid);
            secure_memzero(recovered, sizeof(recovered));
            return true;
        }
    }

    secure_memzero(recovered, sizeof(recovered));
    return false;
}

static bool signature_audit(const mbedtls_ecp_group *group,
                            const mbedtls_mpi *s,
                            uint8_t v,
                            const uint8_t r_bytes[SIGNER_HASH_LEN],
                            const uint8_t s_bytes[SIGNER_HASH_LEN])
{
    uint64_t eip155_v;

    if (group == NULL || s == NULL || r_bytes == NULL || s_bytes == NULL ||
        (v != 27U && v != 28U)) {
        return false;
    }

    eip155_v = (uint64_t)(v - 27U) +
               ((uint64_t)SIGNER_EIP155_CHAIN_ID * 2U) + 35U;
    return (eip155_v == 147U || eip155_v == 148U) &&
           is_low_s(group, s);
}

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

static void keccak_f1600(uint64_t state[KECCAK_STATE_WORDS])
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

bool tx_hash_keccak(const uint8_t *unsigned_tx, size_t unsigned_tx_len, uint8_t hash[32])
{
    uint64_t state[KECCAK_STATE_WORDS];
    uint8_t block[KECCAK_RATE];
    size_t offset = 0;

    if (hash == NULL || (unsigned_tx == NULL && unsigned_tx_len > 0)) {
        return false;
    }

    secure_memzero(hash, SIGNER_HASH_LEN);
    secure_memzero(state, sizeof(state));

    while (unsigned_tx_len - offset >= KECCAK_RATE) {
        for (size_t i = 0; i < KECCAK_RATE / 8; i++) {
            state[i] ^= load_le64(&unsigned_tx[offset + i * 8]);
        }
        keccak_f1600(state);
        offset += KECCAK_RATE;
    }

    secure_memzero(block, sizeof(block));
    for (size_t i = 0; i < unsigned_tx_len - offset; i++) {
        block[i] = unsigned_tx[offset + i];
    }
    block[unsigned_tx_len - offset] = 0x01;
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
    return true;
}

bool signer_keccak_self_test(void)
{
    static const uint8_t expected_empty[SIGNER_HASH_LEN] = {
        0xc5, 0xd2, 0x46, 0x01, 0x86, 0xf7, 0x23, 0x3c,
        0x92, 0x7e, 0x7d, 0xb2, 0xdc, 0xc7, 0x03, 0xc0,
        0xe5, 0x00, 0xb6, 0x53, 0xca, 0x82, 0x27, 0x3b,
        0x7b, 0xfa, 0xd8, 0x04, 0x5d, 0x85, 0xa4, 0x70
    };
    static const uint8_t expected_hello[SIGNER_HASH_LEN] = {
        0x1c, 0x8a, 0xff, 0x95, 0x06, 0x85, 0xc2, 0xed,
        0x4b, 0xc3, 0x17, 0x4f, 0x34, 0x72, 0x28, 0x7b,
        0x56, 0xd9, 0x51, 0x7b, 0x9c, 0x94, 0x81, 0x27,
        0x31, 0x9a, 0x09, 0xa7, 0xa3, 0x6d, 0xea, 0xc8
    };
    static const uint8_t hello[] = "hello";
    uint8_t hash[SIGNER_HASH_LEN];
    bool ok;

    ok = tx_hash_keccak(NULL, 0, hash) &&
         memcmp(hash, expected_empty, SIGNER_HASH_LEN) == 0 &&
         tx_hash_keccak(hello, sizeof(hello) - 1, hash) &&
         memcmp(hash, expected_hello, SIGNER_HASH_LEN) == 0;

    secure_memzero(hash, sizeof(hash));
    return ok;
}

bool signer_set_account_private_key(const uint8_t private_key[32])
{
    mbedtls_ecp_group group;
    mbedtls_mpi d;
    bool ok = false;

    if (private_key == NULL) {
        signer_clear_account_private_key();
        return false;
    }

    mbedtls_ecp_group_init(&group);
    mbedtls_mpi_init(&d);

    if (mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256K1) != 0 ||
        mbedtls_mpi_read_binary(&d, private_key, SIGNER_PRIVATE_KEY_LEN) != 0 ||
        mbedtls_mpi_cmp_int(&d, 0) <= 0 ||
        mbedtls_mpi_cmp_mpi(&d, &group.N) >= 0) {
        signer_clear_account_private_key();
        goto cleanup;
    }

    if (!write_public_key(&group, &d, s_account_public_key)) {
        signer_clear_account_private_key();
        goto cleanup;
    }

    memcpy(s_account_private_key, private_key, SIGNER_PRIVATE_KEY_LEN);
    s_account_private_key_ready = true;
    s_account_public_key_ready = true;
    ok = true;

cleanup:
    mbedtls_mpi_free(&d);
    mbedtls_ecp_group_free(&group);
    return ok;
}

void signer_clear_account_private_key(void)
{
    secure_memzero(s_account_private_key, sizeof(s_account_private_key));
    secure_memzero(s_account_public_key, sizeof(s_account_public_key));
    s_account_private_key_ready = false;
    s_account_public_key_ready = false;
}

void signer_session_wipe_private_key(void)
{
    memset(s_account_private_key, 0, sizeof(s_account_private_key));
    memset(s_account_public_key, 0, sizeof(s_account_public_key));
    s_account_private_key_ready = false;
    s_account_public_key_ready = false;
}

bool signer_get_account_eth_address(char address[43])
{
    if (address == NULL || !s_account_public_key_ready) {
        return false;
    }

    return wallet_generate_eth_address(s_account_public_key, address);
}

bool signer_verify_matches_address(const char *expected_address)
{
    mbedtls_ecp_group group;
    mbedtls_mpi d;
    uint8_t public_key[SIGNER_PUBLIC_KEY_LEN];
    char signer_address[43];
    bool ok = false;

    if (expected_address == NULL || !s_account_private_key_ready) {
        return false;
    }

    mbedtls_ecp_group_init(&group);
    mbedtls_mpi_init(&d);
    secure_memzero(public_key, sizeof(public_key));
    secure_memzero(signer_address, sizeof(signer_address));

    if (mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256K1) != 0 ||
        mbedtls_mpi_read_binary(&d, s_account_private_key,
                                SIGNER_PRIVATE_KEY_LEN) != 0 ||
        mbedtls_mpi_cmp_int(&d, 0) <= 0 ||
        mbedtls_mpi_cmp_mpi(&d, &group.N) >= 0 ||
        !write_public_key(&group, &d, public_key) ||
        !wallet_generate_eth_address(public_key, signer_address) ||
        !address_equal_lowercase(expected_address, signer_address)) {
        goto cleanup;
    }

    ok = true;

cleanup:
    secure_memzero(public_key, sizeof(public_key));
    secure_memzero(signer_address, sizeof(signer_address));
    mbedtls_mpi_free(&d);
    mbedtls_ecp_group_free(&group);
    return ok;
}

bool signer_recover_eth_address(const uint8_t hash[32],
                                const uint8_t r[32],
                                const uint8_t s[32],
                                uint8_t v,
                                char address[43])
{
    mbedtls_ecp_group group;
    mbedtls_mpi sig_r;
    mbedtls_mpi sig_s;
    uint8_t public_key[SIGNER_PUBLIC_KEY_LEN];
    bool ok = false;

    if (hash == NULL || r == NULL || s == NULL || address == NULL ||
        (v != 27U && v != 28U)) {
        return false;
    }

    mbedtls_ecp_group_init(&group);
    mbedtls_mpi_init(&sig_r);
    mbedtls_mpi_init(&sig_s);
    secure_memzero(public_key, sizeof(public_key));

    if (mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256K1) != 0 ||
        mbedtls_mpi_read_binary(&sig_r, r, SIGNER_HASH_LEN) != 0 ||
        mbedtls_mpi_read_binary(&sig_s, s, SIGNER_HASH_LEN) != 0 ||
        !recover_public_key(&group, hash, &sig_r, &sig_s,
                            (uint8_t)(v - 27U), public_key) ||
        !wallet_generate_eth_address(public_key, address)) {
        goto cleanup;
    }

    ok = true;

cleanup:
    secure_memzero(public_key, sizeof(public_key));
    mbedtls_mpi_free(&sig_s);
    mbedtls_mpi_free(&sig_r);
    mbedtls_ecp_group_free(&group);
    return ok;
}

bool tx_sign(const uint8_t hash[32], uint8_t r[32], uint8_t s[32], uint8_t *v)
{
    mbedtls_ecp_group group;
    mbedtls_mpi d;
    mbedtls_mpi sig_r;
    mbedtls_mpi sig_s;
    bool ok = false;

    if (hash == NULL || r == NULL || s == NULL || v == NULL ||
        !s_account_private_key_ready) {
        return false;
    }

    secure_memzero(r, SIGNER_HASH_LEN);
    secure_memzero(s, SIGNER_HASH_LEN);
    *v = 0;

    mbedtls_ecp_group_init(&group);
    mbedtls_mpi_init(&d);
    mbedtls_mpi_init(&sig_r);
    mbedtls_mpi_init(&sig_s);

    if (mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256K1) != 0 ||
        mbedtls_mpi_read_binary(&d, s_account_private_key, SIGNER_PRIVATE_KEY_LEN) != 0 ||
        mbedtls_mpi_cmp_int(&d, 0) <= 0 ||
        mbedtls_mpi_cmp_mpi(&d, &group.N) >= 0 ||
        mbedtls_ecdsa_sign(&group, &sig_r, &sig_s, &d, hash, SIGNER_HASH_LEN,
                           signer_rng, NULL) != 0 ||
        !normalize_low_s(&group, &sig_s) ||
        !find_recovery_v(&group, hash, &sig_r, &sig_s, v) ||
        mbedtls_mpi_write_binary(&sig_r, r, SIGNER_HASH_LEN) != 0 ||
        mbedtls_mpi_write_binary(&sig_s, s, SIGNER_HASH_LEN) != 0 ||
        !signature_audit(&group, &sig_s, *v, r, s)) {
        secure_memzero(r, SIGNER_HASH_LEN);
        secure_memzero(s, SIGNER_HASH_LEN);
        *v = 0;
        goto cleanup;
    }

    ok = true;

cleanup:
    mbedtls_mpi_free(&sig_s);
    mbedtls_mpi_free(&sig_r);
    mbedtls_mpi_free(&d);
    mbedtls_ecp_group_free(&group);
    return ok;
}
