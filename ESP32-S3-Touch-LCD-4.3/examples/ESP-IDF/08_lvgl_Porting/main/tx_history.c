#include "tx_history.h"

#include <stdio.h>
#include <string.h>

static tx_history_entry_t s_entries[TX_HISTORY_MAX_ENTRIES];
static size_t s_count;

static uint32_t parse_nonce(const char *text)
{
    uint32_t nonce = 0;

    if (text == NULL) {
        return 0;
    }

    for (size_t i = 0; text[i] != '\0'; i++) {
        if (text[i] < '0' || text[i] > '9') {
            break;
        }
        nonce = nonce * 10U + (uint32_t)(text[i] - '0');
    }

    return nonce;
}

size_t tx_history_count(void)
{
    return s_count;
}

const tx_history_entry_t *tx_history_get_newest(size_t index)
{
    if (index >= s_count) {
        return NULL;
    }

    return &s_entries[s_count - 1U - index];
}

bool tx_history_record_exported(const tx_context_t *tx_ctx)
{
    tx_history_entry_t entry;

    if (tx_ctx == NULL || !tx_ctx->signed_status ||
        tx_ctx->signed_tx_hex[0] == '\0') {
        return false;
    }

    if (s_count > 0 &&
        strncmp(s_entries[s_count - 1U].raw_tx, tx_ctx->signed_tx_hex,
                TX_HISTORY_RAW_TX_LEN) == 0) {
        return true;
    }

    if (s_count == TX_HISTORY_MAX_ENTRIES) {
        memmove(&s_entries[0], &s_entries[1],
                sizeof(s_entries[0]) * (TX_HISTORY_MAX_ENTRIES - 1U));
        s_count--;
    }

    memset(&entry, 0, sizeof(entry));
    snprintf(entry.asset_symbol, sizeof(entry.asset_symbol), "BNB");
    snprintf(entry.recipient_address, sizeof(entry.recipient_address), "%s",
             tx_ctx->recipient_address);
    snprintf(entry.amount, sizeof(entry.amount), "%s", tx_ctx->amount);
    entry.nonce = parse_nonce(tx_ctx->nonce);
    snprintf(entry.fee, sizeof(entry.fee), "%s", tx_ctx->fee);
    snprintf(entry.raw_tx, sizeof(entry.raw_tx), "%s", tx_ctx->signed_tx_hex);
    entry.exported = true;

    s_entries[s_count++] = entry;
    return true;
}
