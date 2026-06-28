#include "signed_tx.h"

#include <stdint.h>
#include <string.h>

#include "esp_log.h"
#include "eth_address.h"
#include "rlp.h"
#include "security_utils.h"
#include "signer.h"

#define SIGNED_TX_ADDRESS_BYTES 20
#define SIGNED_TX_HASH_LEN 32
#define SIGNED_TX_SIG_LEN 32
#define SIGNED_TX_RLP_MAX 192
#define SIGNED_TX_CHAIN_ID 56U

static const char *TAG = "signed_tx";

static bool hex_nibble(char c, uint8_t *out)
{
    if (out == NULL) {
        return false;
    }
    if (c >= '0' && c <= '9') {
        *out = (uint8_t)(c - '0');
        return true;
    }
    if (c >= 'a' && c <= 'f') {
        *out = (uint8_t)(c - 'a' + 10);
        return true;
    }
    if (c >= 'A' && c <= 'F') {
        *out = (uint8_t)(c - 'A' + 10);
        return true;
    }
    return false;
}

static bool parse_address(const char address[43], uint8_t out[SIGNED_TX_ADDRESS_BYTES])
{
    if (address == NULL || out == NULL || address[0] != '0' || address[1] != 'x') {
        return false;
    }

    for (size_t i = 0; i < SIGNED_TX_ADDRESS_BYTES; i++) {
        uint8_t hi;
        uint8_t lo;

        if (!hex_nibble(address[2 + i * 2], &hi) ||
            !hex_nibble(address[3 + i * 2], &lo)) {
            return false;
        }
        out[i] = (uint8_t)((hi << 4) | lo);
    }

    return address[42] == '\0';
}

static size_t be_uint64(uint64_t value, uint8_t out[8])
{
    size_t offset = 0;

    if (value == 0) {
        return 0;
    }

    for (int shift = 56; shift >= 0; shift -= 8) {
        uint8_t byte = (uint8_t)(value >> shift);
        if (byte == 0 && offset == 0) {
            continue;
        }
        out[offset++] = byte;
    }

    return offset;
}

static bool write_bytes(uint8_t *out, size_t capacity, size_t *offset,
                        const uint8_t *src, size_t len)
{
    if (out == NULL || offset == NULL || (src == NULL && len > 0)) {
        return false;
    }
    if (*offset > capacity || len > capacity - *offset) {
        return false;
    }

    if (len > 0) {
        memcpy(&out[*offset], src, len);
    }
    *offset += len;
    return true;
}

static bool write_len(uint8_t *out, size_t capacity, size_t *offset,
                      uint8_t short_base, uint8_t long_base, size_t len)
{
    uint8_t len_bytes[sizeof(size_t)];
    size_t len_len = 0;

    if (len < 56) {
        uint8_t prefix = (uint8_t)(short_base + len);
        return write_bytes(out, capacity, offset, &prefix, 1);
    }

    for (int i = (int)sizeof(size_t) - 1; i >= 0; i--) {
        uint8_t byte = (uint8_t)(len >> (i * 8));
        if (byte == 0 && len_len == 0) {
            continue;
        }
        len_bytes[len_len++] = byte;
    }

    uint8_t prefix = (uint8_t)(long_base + len_len);
    return write_bytes(out, capacity, offset, &prefix, 1) &&
           write_bytes(out, capacity, offset, len_bytes, len_len);
}

static bool write_rlp_bytes(uint8_t *out, size_t capacity, size_t *offset,
                            const uint8_t *src, size_t len)
{
    if (len == 1 && src != NULL && src[0] < 0x80) {
        return write_bytes(out, capacity, offset, src, 1);
    }

    return write_len(out, capacity, offset, 0x80, 0xb7, len) &&
           write_bytes(out, capacity, offset, src, len);
}

static bool write_rlp_uint64(uint8_t *out, size_t capacity, size_t *offset,
                             uint64_t value)
{
    uint8_t buf[8];
    size_t len = be_uint64(value, buf);
    return write_rlp_bytes(out, capacity, offset, buf, len);
}

static bool write_rlp_uint_bytes(uint8_t *out, size_t capacity, size_t *offset,
                                 const uint8_t *src, size_t len)
{
    size_t first = 0;

    if (src == NULL) {
        return false;
    }

    while (first < len && src[first] == 0) {
        first++;
    }

    return write_rlp_bytes(out, capacity, offset, &src[first], len - first);
}

static bool encode_signed_rlp(const tx_t *tx,
                              uint64_t v_value,
                              const uint8_t r[SIGNED_TX_SIG_LEN],
                              const uint8_t s[SIGNED_TX_SIG_LEN],
                              uint8_t *out,
                              size_t *out_len)
{
    uint8_t address[SIGNED_TX_ADDRESS_BYTES];
    uint8_t payload[SIGNED_TX_RLP_MAX];
    size_t payload_len = 0;
    size_t out_offset = 0;
    size_t capacity;

    if (tx == NULL || r == NULL || s == NULL || out == NULL || out_len == NULL) {
        return false;
    }

    capacity = *out_len;
    if (capacity == 0 || !parse_address(tx->to, address)) {
        *out_len = 0;
        return false;
    }

    if (!write_rlp_uint64(payload, sizeof(payload), &payload_len, tx->nonce) ||
        !write_rlp_uint64(payload, sizeof(payload), &payload_len, tx->gas_price) ||
        !write_rlp_uint64(payload, sizeof(payload), &payload_len, tx->gas_limit) ||
        !write_rlp_bytes(payload, sizeof(payload), &payload_len, address, sizeof(address)) ||
        !write_rlp_uint64(payload, sizeof(payload), &payload_len, tx->amount_wei) ||
        !write_rlp_bytes(payload, sizeof(payload), &payload_len, NULL, 0) ||
        !write_rlp_uint64(payload, sizeof(payload), &payload_len, v_value) ||
        !write_rlp_uint_bytes(payload, sizeof(payload), &payload_len, r, SIGNED_TX_SIG_LEN) ||
        !write_rlp_uint_bytes(payload, sizeof(payload), &payload_len, s, SIGNED_TX_SIG_LEN)) {
        *out_len = 0;
        return false;
    }

    if (!write_len(out, capacity, &out_offset, 0xc0, 0xf7, payload_len) ||
        !write_bytes(out, capacity, &out_offset, payload, payload_len)) {
        *out_len = 0;
        return false;
    }

    *out_len = out_offset;
    return true;
}

static bool bytes_to_hex(const uint8_t *bytes, size_t bytes_len,
                         char *hex, size_t max_len)
{
    static const char alphabet[] = "0123456789abcdef";
    size_t needed = 2 + bytes_len * 2 + 1;

    if (bytes == NULL || hex == NULL || max_len < needed) {
        return false;
    }

    hex[0] = '0';
    hex[1] = 'x';
    for (size_t i = 0; i < bytes_len; i++) {
        hex[2 + i * 2] = alphabet[bytes[i] >> 4];
        hex[3 + i * 2] = alphabet[bytes[i] & 0x0f];
    }
    hex[2 + bytes_len * 2] = '\0';
    return true;
}

#ifdef DEBUG_TX_VERIFY
static void debug_print_tx_signing(const uint8_t *unsigned_tx,
                                   size_t unsigned_len,
                                   const uint8_t hash[SIGNED_TX_HASH_LEN],
                                   const uint8_t r[SIGNED_TX_SIG_LEN],
                                   const uint8_t s[SIGNED_TX_SIG_LEN],
                                   uint8_t v,
                                   uint64_t eip155_v)
{
    char unsigned_hex[2 + SIGNED_TX_RLP_MAX * 2 + 1];
    char hash_hex[2 + SIGNED_TX_HASH_LEN * 2 + 1];
    char r_hex[2 + SIGNED_TX_SIG_LEN * 2 + 1];
    char s_hex[2 + SIGNED_TX_SIG_LEN * 2 + 1];
    char recovered_address[43];

    if (bytes_to_hex(unsigned_tx, unsigned_len, unsigned_hex,
                     sizeof(unsigned_hex))) {
        ESP_LOGI(TAG, "[TX_DEBUG] unsigned EIP-155 RLP: %s", unsigned_hex);
    }
    if (bytes_to_hex(hash, SIGNED_TX_HASH_LEN, hash_hex, sizeof(hash_hex))) {
        ESP_LOGI(TAG, "[TX_DEBUG] Keccak signing hash: %s", hash_hex);
    }
    if (bytes_to_hex(r, SIGNED_TX_SIG_LEN, r_hex, sizeof(r_hex))) {
        ESP_LOGI(TAG, "[TX_DEBUG] r: %s", r_hex);
    }
    if (bytes_to_hex(s, SIGNED_TX_SIG_LEN, s_hex, sizeof(s_hex))) {
        ESP_LOGI(TAG, "[TX_DEBUG] s: %s", s_hex);
    }
    ESP_LOGI(TAG, "[TX_DEBUG] recid: %u", (unsigned)(v - 27U));
    ESP_LOGI(TAG, "[TX_DEBUG] v: %llu", (unsigned long long)eip155_v);

    if (signer_recover_eth_address(hash, r, s, v, recovered_address)) {
        ESP_LOGI(TAG, "[TX_DEBUG] recovered sender: %s", recovered_address);
    } else {
        ESP_LOGI(TAG, "[TX_DEBUG] recovered sender: unavailable");
    }

    secure_memzero(unsigned_hex, sizeof(unsigned_hex));
    secure_memzero(hash_hex, sizeof(hash_hex));
    secure_memzero(r_hex, sizeof(r_hex));
    secure_memzero(s_hex, sizeof(s_hex));
    secure_memzero(recovered_address, sizeof(recovered_address));
}
#endif

static bool hex_to_bytes(const char *hex, uint8_t *out, size_t out_capacity,
                         size_t *out_len)
{
    size_t hex_len;
    size_t offset = 0;

    if (hex == NULL || out == NULL || out_len == NULL ||
        hex[0] != '0' || hex[1] != 'x') {
        return false;
    }

    hex_len = strlen(hex + 2);
    if ((hex_len % 2U) != 0 || hex_len / 2U > out_capacity) {
        return false;
    }

    for (size_t i = 0; i < hex_len; i += 2U) {
        uint8_t hi;
        uint8_t lo;

        if (!hex_nibble(hex[2 + i], &hi) ||
            !hex_nibble(hex[3 + i], &lo)) {
            return false;
        }
        out[offset++] = (uint8_t)((hi << 4) | lo);
    }

    *out_len = offset;
    return true;
}

static bool read_rlp_len(const uint8_t *bytes, size_t bytes_len, size_t *offset,
                         uint8_t short_base, uint8_t long_base,
                         size_t *payload_len)
{
    uint8_t prefix;
    size_t len_len;
    size_t len = 0;

    if (bytes == NULL || offset == NULL || payload_len == NULL ||
        *offset >= bytes_len) {
        return false;
    }

    prefix = bytes[(*offset)++];
    if (prefix < short_base) {
        return false;
    }
    if (prefix < short_base + 56U) {
        *payload_len = (size_t)(prefix - short_base);
        return *offset + *payload_len <= bytes_len;
    }
    if (prefix < long_base || prefix > long_base + sizeof(size_t)) {
        return false;
    }

    len_len = (size_t)(prefix - long_base);
    if (len_len == 0 || *offset + len_len > bytes_len) {
        return false;
    }

    for (size_t i = 0; i < len_len; i++) {
        len = (len << 8) | bytes[(*offset)++];
    }

    *payload_len = len;
    return *offset + *payload_len <= bytes_len;
}

static bool read_rlp_item(const uint8_t *bytes, size_t bytes_len, size_t *offset,
                          const uint8_t **payload, size_t *payload_len)
{
    uint8_t prefix;

    if (bytes == NULL || offset == NULL || payload == NULL ||
        payload_len == NULL || *offset >= bytes_len) {
        return false;
    }

    prefix = bytes[*offset];
    if (prefix < 0x80) {
        *payload = &bytes[*offset];
        *payload_len = 1;
        (*offset)++;
        return true;
    }

    if (prefix < 0xc0) {
        (*offset)++;
        if (prefix < 0xb8) {
            *payload_len = (size_t)(prefix - 0x80);
        } else {
            (*offset)--;
            if (!read_rlp_len(bytes, bytes_len, offset, 0x80, 0xb7,
                              payload_len)) {
                return false;
            }
        }
        if (*offset + *payload_len > bytes_len) {
            return false;
        }
        *payload = &bytes[*offset];
        *offset += *payload_len;
        return true;
    }

    return false;
}

static bool rlp_uint64(const uint8_t *payload, size_t payload_len,
                       uint64_t *value)
{
    uint64_t out = 0;

    if ((payload == NULL && payload_len > 0) || value == NULL ||
        payload_len > sizeof(uint64_t)) {
        return false;
    }

    for (size_t i = 0; i < payload_len; i++) {
        out = (out << 8) | payload[i];
    }

    *value = out;
    return true;
}

static bool rlp_sig_bytes(const uint8_t *payload, size_t payload_len,
                          uint8_t out[SIGNED_TX_SIG_LEN])
{
    if ((payload == NULL && payload_len > 0) || out == NULL ||
        payload_len == 0 || payload_len > SIGNED_TX_SIG_LEN) {
        return false;
    }

    secure_memzero(out, SIGNED_TX_SIG_LEN);
    memcpy(&out[SIGNED_TX_SIG_LEN - payload_len], payload, payload_len);
    return true;
}

static void address_bytes_to_hex(const uint8_t address[SIGNED_TX_ADDRESS_BYTES],
                                 char out[43])
{
    static const char alphabet[] = "0123456789abcdef";

    out[0] = '0';
    out[1] = 'x';
    for (size_t i = 0; i < SIGNED_TX_ADDRESS_BYTES; i++) {
        out[2 + i * 2] = alphabet[address[i] >> 4];
        out[3 + i * 2] = alphabet[address[i] & 0x0f];
    }
    out[42] = '\0';
}

bool tx_recover_sender_from_signed_hex(const char *signed_hex, char address[43])
{
    uint8_t signed_tx[SIGNED_TX_RLP_MAX];
    uint8_t unsigned_tx[SIGNED_TX_RLP_MAX];
    uint8_t hash[SIGNED_TX_HASH_LEN];
    uint8_t r[SIGNED_TX_SIG_LEN];
    uint8_t s[SIGNED_TX_SIG_LEN];
    size_t signed_len = 0;
    size_t unsigned_len = sizeof(unsigned_tx);
    size_t offset = 0;
    size_t list_len = 0;
    size_t list_end;
    const uint8_t *items[9];
    size_t item_lens[9];
    tx_t tx;
    uint64_t v_value;
    uint8_t recovery_v;
    bool ok = false;

    if (signed_hex == NULL || address == NULL) {
        return false;
    }

    if (!hex_to_bytes(signed_hex, signed_tx, sizeof(signed_tx), &signed_len) ||
        !read_rlp_len(signed_tx, signed_len, &offset, 0xc0, 0xf7, &list_len)) {
        goto cleanup;
    }

    list_end = offset + list_len;
    if (list_end != signed_len) {
        goto cleanup;
    }

    for (size_t i = 0; i < 9U; i++) {
        if (!read_rlp_item(signed_tx, list_end, &offset, &items[i],
                           &item_lens[i])) {
            goto cleanup;
        }
    }
    if (offset != list_end || item_lens[3] != SIGNED_TX_ADDRESS_BYTES ||
        item_lens[5] != 0) {
        goto cleanup;
    }

    if (!rlp_uint64(items[0], item_lens[0], &v_value) ||
        v_value > UINT32_MAX) {
        goto cleanup;
    }
    tx.nonce = (uint32_t)v_value;

    if (!rlp_uint64(items[1], item_lens[1], &tx.gas_price) ||
        !rlp_uint64(items[2], item_lens[2], &tx.gas_limit) ||
        !rlp_uint64(items[4], item_lens[4], &tx.amount_wei) ||
        !rlp_uint64(items[6], item_lens[6], &v_value) ||
        !rlp_sig_bytes(items[7], item_lens[7], r) ||
        !rlp_sig_bytes(items[8], item_lens[8], s)) {
        goto cleanup;
    }

    if (v_value >= 35U) {
        uint64_t eip155_base = v_value - 35U;
        tx.chain_id = (uint32_t)(eip155_base / 2U);
        recovery_v = (uint8_t)(27U + (eip155_base % 2U));
    } else if (v_value == 27U || v_value == 28U) {
        tx.chain_id = SIGNED_TX_CHAIN_ID;
        recovery_v = (uint8_t)v_value;
    } else {
        goto cleanup;
    }

    if (tx.chain_id != SIGNED_TX_CHAIN_ID ||
        (recovery_v != 27U && recovery_v != 28U)) {
        goto cleanup;
    }

    address_bytes_to_hex(items[3], tx.to);
    if (!rlp_encode_transaction(&tx, unsigned_tx, &unsigned_len) ||
        !tx_hash_keccak(unsigned_tx, unsigned_len, hash) ||
        !signer_recover_eth_address(hash, r, s, recovery_v, address)) {
        goto cleanup;
    }

    ok = true;

cleanup:
    secure_memzero(signed_tx, sizeof(signed_tx));
    secure_memzero(unsigned_tx, sizeof(unsigned_tx));
    secure_memzero(hash, sizeof(hash));
    secure_memzero(r, sizeof(r));
    secure_memzero(s, sizeof(s));
    return ok;
}

bool tx_build_signed(const tx_t *tx, char *signed_hex, size_t max_len)
{
    uint8_t unsigned_tx[SIGNED_TX_RLP_MAX];
    uint8_t signed_tx[SIGNED_TX_RLP_MAX];
    uint8_t hash[SIGNED_TX_HASH_LEN];
    uint8_t r[SIGNED_TX_SIG_LEN];
    uint8_t s[SIGNED_TX_SIG_LEN];
    size_t unsigned_len = sizeof(unsigned_tx);
    size_t signed_len = sizeof(signed_tx);
    uint8_t v = 0;
    uint64_t eip155_v;
    bool ok = false;

    if (tx == NULL || signed_hex == NULL || max_len == 0) {
        return false;
    }
    signed_hex[0] = '\0';

    if (!signer_keccak_self_test() || !wallet_eth_address_keccak_self_test()) {
        ESP_LOGE(TAG, "Keccak self-test failed; refusing transaction signing");
        return false;
    }

    if (tx->chain_id != SIGNED_TX_CHAIN_ID) {
        return false;
    }

    if (!rlp_encode_transaction(tx, unsigned_tx, &unsigned_len) ||
        !tx_hash_keccak(unsigned_tx, unsigned_len, hash) ||
        !tx_sign(hash, r, s, &v)) {
        goto cleanup;
    }

    if (v < 27U || v > 28U) {
        goto cleanup;
    }

    eip155_v = (uint64_t)(v - 27U) + ((uint64_t)SIGNED_TX_CHAIN_ID * 2U) + 35U;
#ifdef DEBUG_TX_VERIFY
    debug_print_tx_signing(unsigned_tx, unsigned_len, hash, r, s, v, eip155_v);
#endif
    if (!encode_signed_rlp(tx, eip155_v, r, s, signed_tx, &signed_len) ||
        !bytes_to_hex(signed_tx, signed_len, signed_hex, max_len)) {
        goto cleanup;
    }

    ok = true;

cleanup:
    secure_memzero(unsigned_tx, sizeof(unsigned_tx));
    secure_memzero(signed_tx, sizeof(signed_tx));
    secure_memzero(hash, sizeof(hash));
    secure_memzero(r, sizeof(r));
    secure_memzero(s, sizeof(s));
    return ok;
}
