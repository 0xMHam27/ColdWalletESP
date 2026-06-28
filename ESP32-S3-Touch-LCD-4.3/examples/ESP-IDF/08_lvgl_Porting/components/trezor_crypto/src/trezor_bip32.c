#include "trezor_bip32.h"

#include <string.h>

#include "hmac.h"
#include "memzero.h"

#include "esp_random.h"
#include "mbedtls/ecp.h"

#define BIP32_MASTER_DIGEST_LEN 64
#define BIP32_MASTER_KEY_LEN 32
#define BIP32_CHAIN_CODE_LEN 32
#define BIP32_HARDENED_FLAG 0x80000000U
#define BIP32_CKD_DATA_LEN 37
#define BIP32_COMPRESSED_PUBKEY_LEN 33
#define BIP32_PUBLIC_KEY_LEN 65

static void write_be32(uint8_t out[4], uint32_t value)
{
    out[0] = (uint8_t)(value >> 24);
    out[1] = (uint8_t)(value >> 16);
    out[2] = (uint8_t)(value >> 8);
    out[3] = (uint8_t)value;
}

static int esp32_rng_callback(void *ctx, unsigned char *buf, size_t len)
{
    (void)ctx;
    esp_fill_random(buf, len);
    return 0;
}

static bool private_key_to_public_key(const uint8_t private_key[32],
                                      uint8_t *public_key,
                                      size_t public_key_len,
                                      int format,
                                      size_t expected_len)
{
    bool ok = false;
    size_t output_len = 0;
    mbedtls_ecp_group group;
    mbedtls_ecp_point point;
    mbedtls_mpi d;

    mbedtls_ecp_group_init(&group);
    mbedtls_ecp_point_init(&point);
    mbedtls_mpi_init(&d);

    if (mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256K1) != 0) {
        goto cleanup;
    }
    if (mbedtls_mpi_read_binary(&d, private_key, BIP32_MASTER_KEY_LEN) != 0) {
        goto cleanup;
    }
    if (mbedtls_mpi_cmp_int(&d, 0) <= 0 ||
        mbedtls_mpi_cmp_mpi(&d, &group.N) >= 0) {
        goto cleanup;
    }
    if (mbedtls_ecp_mul(&group, &point, &d, &group.G,
                        esp32_rng_callback, NULL) != 0) {
        goto cleanup;
    }

    if (mbedtls_ecp_point_write_binary(&group, &point, format, &output_len,
                                       public_key, public_key_len) != 0 ||
        output_len != expected_len) {
        goto cleanup;
    }

    ok = true;

cleanup:
    mbedtls_mpi_free(&d);
    mbedtls_ecp_point_free(&point);
    mbedtls_ecp_group_free(&group);
    return ok;
}

static bool private_key_to_compressed_pubkey(const uint8_t private_key[32],
                                             uint8_t public_key[33])
{
    return private_key_to_public_key(private_key, public_key,
                                     BIP32_COMPRESSED_PUBKEY_LEN,
                                     MBEDTLS_ECP_PF_COMPRESSED,
                                     BIP32_COMPRESSED_PUBKEY_LEN);
}

static bool add_private_keys_mod_n(uint8_t out[32],
                                   const uint8_t tweak[32],
                                   const uint8_t private_key[32])
{
    bool ok = false;
    mbedtls_ecp_group group;
    mbedtls_mpi child;
    mbedtls_mpi il;
    mbedtls_mpi key;

    mbedtls_ecp_group_init(&group);
    mbedtls_mpi_init(&child);
    mbedtls_mpi_init(&il);
    mbedtls_mpi_init(&key);

    if (mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256K1) != 0) {
        goto cleanup;
    }
    if (mbedtls_mpi_read_binary(&il, tweak, BIP32_MASTER_KEY_LEN) != 0 ||
        mbedtls_mpi_read_binary(&key, private_key, BIP32_MASTER_KEY_LEN) != 0) {
        goto cleanup;
    }
    if (mbedtls_mpi_cmp_int(&il, 0) < 0 ||
        mbedtls_mpi_cmp_mpi(&il, &group.N) >= 0 ||
        mbedtls_mpi_cmp_int(&key, 0) <= 0 ||
        mbedtls_mpi_cmp_mpi(&key, &group.N) >= 0) {
        goto cleanup;
    }
    if (mbedtls_mpi_add_mpi(&child, &il, &key) != 0 ||
        mbedtls_mpi_mod_mpi(&child, &child, &group.N) != 0 ||
        mbedtls_mpi_cmp_int(&child, 0) == 0 ||
        mbedtls_mpi_write_binary(&child, out, BIP32_MASTER_KEY_LEN) != 0) {
        goto cleanup;
    }

    ok = true;

cleanup:
    mbedtls_mpi_free(&key);
    mbedtls_mpi_free(&il);
    mbedtls_mpi_free(&child);
    mbedtls_ecp_group_free(&group);
    return ok;
}

bool hdnode_from_seed(const uint8_t *seed, size_t seed_len,
                      const char *curve, HDNode *node)
{
    static const uint8_t master_key[] = "Bitcoin seed";
    uint8_t digest[BIP32_MASTER_DIGEST_LEN];

    if (seed == NULL || seed_len == 0 || curve == NULL || node == NULL) {
        return false;
    }
    if (strcmp(curve, SECP256K1_NAME) != 0) {
        return false;
    }

    memzero(node, sizeof(*node));

    hmac_sha512(master_key, sizeof(master_key) - 1, seed, seed_len, digest);
    memcpy(node->private_key, digest, BIP32_MASTER_KEY_LEN);
    memcpy(node->chain_code, &digest[BIP32_MASTER_KEY_LEN],
           BIP32_MASTER_KEY_LEN);

    memzero(digest, sizeof(digest));
    return true;
}

bool hdnode_private_ckd(HDNode *node, uint32_t index)
{
    uint8_t data[BIP32_CKD_DATA_LEN];
    uint8_t digest[BIP32_MASTER_DIGEST_LEN];
    uint8_t child_private_key[BIP32_MASTER_KEY_LEN];
    uint32_t parent_depth;
    bool ok = false;

    if (node == NULL) {
        return false;
    }

    memzero(data, sizeof(data));
    memzero(digest, sizeof(digest));
    memzero(child_private_key, sizeof(child_private_key));

    if ((index & BIP32_HARDENED_FLAG) != 0) {
        data[0] = 0x00;
        memcpy(&data[1], node->private_key, BIP32_MASTER_KEY_LEN);
    } else if (!private_key_to_compressed_pubkey(node->private_key, data)) {
        goto cleanup;
    }
    write_be32(&data[33], index);

    hmac_sha512(node->chain_code, BIP32_CHAIN_CODE_LEN,
                data, sizeof(data), digest);

    if (!add_private_keys_mod_n(child_private_key, digest, node->private_key)) {
        goto cleanup;
    }

    parent_depth = node->depth;
    memcpy(node->private_key, child_private_key, BIP32_MASTER_KEY_LEN);
    memcpy(node->chain_code, &digest[BIP32_MASTER_KEY_LEN], BIP32_CHAIN_CODE_LEN);
    node->depth = parent_depth + 1U;
    node->child_num = index;
    node->fingerprint = 0;
    ok = true;

cleanup:
    memzero(child_private_key, sizeof(child_private_key));
    memzero(digest, sizeof(digest));
    memzero(data, sizeof(data));
    return ok;
}

bool hdnode_fill_public_key(HDNode *node)
{
    if (node == NULL) {
        return false;
    }

    memzero(node->public_key, sizeof(node->public_key));
    if (!private_key_to_public_key(node->private_key, node->public_key,
                                   BIP32_PUBLIC_KEY_LEN,
                                   MBEDTLS_ECP_PF_UNCOMPRESSED,
                                   BIP32_PUBLIC_KEY_LEN)) {
        memzero(node->public_key, sizeof(node->public_key));
        return false;
    }

    return node->public_key[0] == 0x04;
}
