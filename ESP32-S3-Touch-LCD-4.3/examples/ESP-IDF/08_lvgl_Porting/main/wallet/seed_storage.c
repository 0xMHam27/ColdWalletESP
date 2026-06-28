#include "seed_storage.h"

#include <stdint.h>
#include <string.h>

#include "address_context.h"
#include "esp_random.h"
#include "mbedtls/aes.h"
#include "nvs.h"
#include "security_utils.h"

#define WALLET_NVS_NAMESPACE "wallet"
#define WALLET_NVS_ENC_MNEMONIC_KEY "enc_mnemonic"
#define WALLET_NVS_PIN_HASH_KEY "pin_hash"

#define PIN_HASH_LEN 32
#define AES_BLOCK_LEN 16
#define WORD_COUNT 12
#define WORD_MAX_LEN 15
#define MNEMONIC_TEXT_MAX_LEN ((WORD_COUNT * WORD_MAX_LEN) + (WORD_COUNT - 1))
#define MNEMONIC_PLAIN_BUF_LEN (MNEMONIC_TEXT_MAX_LEN + 1)
#define MNEMONIC_CIPHER_MAX_LEN \
    (((MNEMONIC_PLAIN_BUF_LEN / AES_BLOCK_LEN) + 1) * AES_BLOCK_LEN)
#define ENC_HEADER_LEN 21
#define ENC_BLOB_MAX_LEN (ENC_HEADER_LEN + MNEMONIC_CIPHER_MAX_LEN)

static const uint8_t ENC_MAGIC[4] = { 'C', 'W', 'E', 'M' };
static const uint8_t ENC_VERSION = 1;

static bool load_pin_hash(uint8_t key[PIN_HASH_LEN])
{
    nvs_handle_t handle;
    size_t key_len = PIN_HASH_LEN;
    esp_err_t err;

    if (key == NULL) {
        return false;
    }

    err = nvs_open(WALLET_NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        return false;
    }

    err = nvs_get_blob(handle, WALLET_NVS_PIN_HASH_KEY, key, &key_len);
    nvs_close(handle);

    if (err != ESP_OK || key_len != PIN_HASH_LEN) {
        secure_memzero(key, PIN_HASH_LEN);
        return false;
    }

    return true;
}

static bool mnemonic_to_text(const char mnemonic[WORD_COUNT][16],
                             char text[MNEMONIC_PLAIN_BUF_LEN])
{
    size_t used = 0;

    if (mnemonic == NULL || text == NULL) {
        return false;
    }

    secure_memzero(text, MNEMONIC_PLAIN_BUF_LEN);

    for (size_t i = 0; i < WORD_COUNT; i++) {
        size_t word_len = strnlen(mnemonic[i], WORD_MAX_LEN + 1);

        if (word_len == 0 || word_len > WORD_MAX_LEN) {
            secure_memzero(text, MNEMONIC_PLAIN_BUF_LEN);
            return false;
        }
        if (used + word_len + (i > 0 ? 1U : 0U) >= MNEMONIC_PLAIN_BUF_LEN) {
            secure_memzero(text, MNEMONIC_PLAIN_BUF_LEN);
            return false;
        }

        if (i > 0) {
            text[used++] = ' ';
        }
        memcpy(&text[used], mnemonic[i], word_len);
        used += word_len;
    }

    text[used] = '\0';
    return true;
}

static bool text_to_mnemonic(const char *text, char mnemonic[WORD_COUNT][16])
{
    size_t word_index = 0;
    size_t char_index = 0;

    if (text == NULL || mnemonic == NULL) {
        return false;
    }

    secure_memzero(mnemonic, WORD_COUNT * 16);

    for (size_t i = 0; text[i] != '\0'; i++) {
        char c = text[i];

        if (c == ' ') {
            if (char_index == 0 || word_index >= WORD_COUNT - 1) {
                secure_memzero(mnemonic, WORD_COUNT * 16);
                return false;
            }
            mnemonic[word_index][char_index] = '\0';
            word_index++;
            char_index = 0;
            continue;
        }

        if (c < 'a' || c > 'z' || char_index >= WORD_MAX_LEN) {
            secure_memzero(mnemonic, WORD_COUNT * 16);
            return false;
        }

        mnemonic[word_index][char_index++] = c;
    }

    if (word_index != WORD_COUNT - 1 || char_index == 0) {
        secure_memzero(mnemonic, WORD_COUNT * 16);
        return false;
    }

    mnemonic[word_index][char_index] = '\0';
    return true;
}

static bool encrypt_mnemonic_text(const char *plain_text,
                                  uint8_t blob[ENC_BLOB_MAX_LEN],
                                  size_t *blob_len)
{
    uint8_t key[PIN_HASH_LEN];
    uint8_t iv[AES_BLOCK_LEN];
    uint8_t aes_iv[AES_BLOCK_LEN];
    uint8_t plain[MNEMONIC_CIPHER_MAX_LEN];
    mbedtls_aes_context aes;
    size_t plain_len;
    size_t padded_len;
    uint8_t pad_len;
    bool ok = false;

    if (plain_text == NULL || blob == NULL || blob_len == NULL) {
        return false;
    }

    secure_memzero(key, sizeof(key));
    secure_memzero(iv, sizeof(iv));
    secure_memzero(aes_iv, sizeof(aes_iv));
    secure_memzero(plain, sizeof(plain));
    secure_memzero(blob, ENC_BLOB_MAX_LEN);
    mbedtls_aes_init(&aes);

    plain_len = strnlen(plain_text, MNEMONIC_PLAIN_BUF_LEN);
    if (plain_len == 0 || plain_len >= MNEMONIC_PLAIN_BUF_LEN ||
        !load_pin_hash(key)) {
        goto cleanup;
    }

    memcpy(plain, plain_text, plain_len);
    pad_len = AES_BLOCK_LEN - (uint8_t)(plain_len % AES_BLOCK_LEN);
    if (pad_len == 0) {
        pad_len = AES_BLOCK_LEN;
    }
    padded_len = plain_len + pad_len;
    if (padded_len > MNEMONIC_CIPHER_MAX_LEN) {
        goto cleanup;
    }
    memset(&plain[plain_len], pad_len, pad_len);

    esp_fill_random(iv, sizeof(iv));
    memcpy(aes_iv, iv, sizeof(aes_iv));
    memcpy(blob, ENC_MAGIC, sizeof(ENC_MAGIC));
    blob[4] = ENC_VERSION;
    memcpy(&blob[5], iv, sizeof(iv));

    if (mbedtls_aes_setkey_enc(&aes, key, 256) != 0 ||
        mbedtls_aes_crypt_cbc(&aes, MBEDTLS_AES_ENCRYPT, padded_len,
                              aes_iv, plain, &blob[ENC_HEADER_LEN]) != 0) {
        goto cleanup;
    }

    *blob_len = ENC_HEADER_LEN + padded_len;
    ok = true;

cleanup:
    mbedtls_aes_free(&aes);
    secure_memzero(key, sizeof(key));
    secure_memzero(iv, sizeof(iv));
    secure_memzero(aes_iv, sizeof(aes_iv));
    secure_memzero(plain, sizeof(plain));
    return ok;
}

static bool decrypt_mnemonic_blob(const uint8_t *blob, size_t blob_len,
                                  char plain_text[MNEMONIC_PLAIN_BUF_LEN])
{
    uint8_t key[PIN_HASH_LEN];
    uint8_t aes_iv[AES_BLOCK_LEN];
    uint8_t plain[MNEMONIC_CIPHER_MAX_LEN];
    mbedtls_aes_context aes;
    size_t cipher_len;
    uint8_t pad_len;
    bool ok = false;

    if (blob == NULL || plain_text == NULL) {
        return false;
    }

    secure_memzero(key, sizeof(key));
    secure_memzero(aes_iv, sizeof(aes_iv));
    secure_memzero(plain, sizeof(plain));
    secure_memzero(plain_text, MNEMONIC_PLAIN_BUF_LEN);
    mbedtls_aes_init(&aes);

    if (blob_len <= ENC_HEADER_LEN ||
        blob_len > ENC_BLOB_MAX_LEN ||
        memcmp(blob, ENC_MAGIC, sizeof(ENC_MAGIC)) != 0 ||
        blob[4] != ENC_VERSION ||
        !load_pin_hash(key)) {
        goto cleanup;
    }

    cipher_len = blob_len - ENC_HEADER_LEN;
    if (cipher_len == 0 || cipher_len > MNEMONIC_CIPHER_MAX_LEN ||
        (cipher_len % AES_BLOCK_LEN) != 0) {
        goto cleanup;
    }

    memcpy(aes_iv, &blob[5], sizeof(aes_iv));
    memcpy(plain, &blob[ENC_HEADER_LEN], cipher_len);

    if (mbedtls_aes_setkey_dec(&aes, key, 256) != 0 ||
        mbedtls_aes_crypt_cbc(&aes, MBEDTLS_AES_DECRYPT, cipher_len,
                              aes_iv, plain, plain) != 0) {
        goto cleanup;
    }

    pad_len = plain[cipher_len - 1];
    if (pad_len == 0 || pad_len > AES_BLOCK_LEN || pad_len > cipher_len) {
        goto cleanup;
    }
    for (size_t i = 0; i < pad_len; i++) {
        if (plain[cipher_len - 1 - i] != pad_len) {
            goto cleanup;
        }
    }

    if (cipher_len - pad_len >= MNEMONIC_PLAIN_BUF_LEN) {
        goto cleanup;
    }
    memcpy(plain_text, plain, cipher_len - pad_len);
    plain_text[cipher_len - pad_len] = '\0';
    ok = true;

cleanup:
    mbedtls_aes_free(&aes);
    secure_memzero(key, sizeof(key));
    secure_memzero(aes_iv, sizeof(aes_iv));
    secure_memzero(plain, sizeof(plain));
    return ok;
}

bool seed_store_encrypted_mnemonic(const char mnemonic[WORD_COUNT][16])
{
    nvs_handle_t handle;
    char plain_text[MNEMONIC_PLAIN_BUF_LEN];
    uint8_t blob[ENC_BLOB_MAX_LEN];
    size_t blob_len = 0;
    esp_err_t err;
    bool ok = false;

    secure_memzero(plain_text, sizeof(plain_text));
    secure_memzero(blob, sizeof(blob));

    if (!mnemonic_to_text(mnemonic, plain_text) ||
        !encrypt_mnemonic_text(plain_text, blob, &blob_len)) {
        goto cleanup;
    }

    err = nvs_open(WALLET_NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        goto cleanup;
    }

    err = nvs_set_blob(handle, WALLET_NVS_ENC_MNEMONIC_KEY, blob, blob_len);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);

    ok = (err == ESP_OK);

cleanup:
    secure_memzero(plain_text, sizeof(plain_text));
    secure_memzero(blob, sizeof(blob));
    return ok;
}

bool seed_load_encrypted_mnemonic(void)
{
    nvs_handle_t handle;
    uint8_t blob[ENC_BLOB_MAX_LEN];
    size_t blob_len = sizeof(blob);
    char plain_text[MNEMONIC_PLAIN_BUF_LEN];
    char mnemonic[WORD_COUNT][16];
    esp_err_t err;
    bool ok = false;

    secure_memzero(blob, sizeof(blob));
    secure_memzero(plain_text, sizeof(plain_text));
    secure_memzero(mnemonic, sizeof(mnemonic));

    err = nvs_open(WALLET_NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        goto cleanup;
    }

    err = nvs_get_blob(handle, WALLET_NVS_ENC_MNEMONIC_KEY, blob, &blob_len);
    nvs_close(handle);
    if (err != ESP_OK) {
        goto cleanup;
    }

    if (!decrypt_mnemonic_blob(blob, blob_len, plain_text) ||
        !text_to_mnemonic(plain_text, mnemonic)) {
        goto cleanup;
    }

    ok = wallet_address_prepare_from_mnemonic(mnemonic);

cleanup:
    if (!ok) {
        wallet_address_clear();
    }
    secure_memzero(blob, sizeof(blob));
    secure_memzero(plain_text, sizeof(plain_text));
    secure_memzero(mnemonic, sizeof(mnemonic));
    return ok;
}

bool seed_load_encrypted_mnemonic_words(char mnemonic[WORD_COUNT][16])
{
    nvs_handle_t handle;
    uint8_t blob[ENC_BLOB_MAX_LEN];
    size_t blob_len = sizeof(blob);
    char plain_text[MNEMONIC_PLAIN_BUF_LEN];
    esp_err_t err;
    bool ok = false;

    if (mnemonic == NULL) {
        return false;
    }

    secure_memzero(blob, sizeof(blob));
    secure_memzero(plain_text, sizeof(plain_text));
    secure_memzero(mnemonic, WORD_COUNT * 16);

    err = nvs_open(WALLET_NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        goto cleanup;
    }

    err = nvs_get_blob(handle, WALLET_NVS_ENC_MNEMONIC_KEY, blob, &blob_len);
    nvs_close(handle);
    if (err != ESP_OK) {
        goto cleanup;
    }

    ok = decrypt_mnemonic_blob(blob, blob_len, plain_text) &&
         text_to_mnemonic(plain_text, mnemonic);

cleanup:
    if (!ok) {
        secure_memzero(mnemonic, WORD_COUNT * 16);
    }
    secure_memzero(blob, sizeof(blob));
    secure_memzero(plain_text, sizeof(plain_text));
    return ok;
}

bool seed_erase_encrypted_mnemonic(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(WALLET_NVS_NAMESPACE, NVS_READWRITE, &handle);

    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return true;
    }
    if (err != ESP_OK) {
        return false;
    }

    err = nvs_erase_key(handle, WALLET_NVS_ENC_MNEMONIC_KEY);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        err = ESP_OK;
    }
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }

    nvs_close(handle);
    return err == ESP_OK;
}
