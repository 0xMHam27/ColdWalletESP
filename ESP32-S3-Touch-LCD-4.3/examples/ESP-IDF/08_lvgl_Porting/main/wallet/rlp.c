#include "rlp.h"

#include <string.h>

#define RLP_ETH_ADDRESS_BYTES 20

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

static bool parse_address(const char address[43], uint8_t out[RLP_ETH_ADDRESS_BYTES])
{
    if (address == NULL || out == NULL || address[0] != '0' || address[1] != 'x') {
        return false;
    }

    for (size_t i = 0; i < RLP_ETH_ADDRESS_BYTES; i++) {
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

bool rlp_encode_transaction(const tx_t *tx, uint8_t *out, size_t *out_len)
{
    uint8_t address[RLP_ETH_ADDRESS_BYTES];
    uint8_t payload[128];
    size_t payload_len = 0;
    size_t out_offset = 0;
    size_t capacity;

    if (tx == NULL || out == NULL || out_len == NULL) {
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
        !write_rlp_uint64(payload, sizeof(payload), &payload_len, tx->chain_id) ||
        !write_rlp_uint64(payload, sizeof(payload), &payload_len, 0) ||
        !write_rlp_uint64(payload, sizeof(payload), &payload_len, 0)) {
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
