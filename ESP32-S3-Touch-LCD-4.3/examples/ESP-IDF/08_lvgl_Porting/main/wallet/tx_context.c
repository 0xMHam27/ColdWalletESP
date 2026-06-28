#include "tx_context.h"

#include <stdio.h>
#include <string.h>

#ifdef DEBUG_TX_VERIFY
#include "esp_log.h"
#endif
#include "security_utils.h"
#include "address_context.h"
#include "account_manager.h"
#include "signed_tx.h"
#include "signer.h"

#define TX_DEFAULT_GAS_LIMIT 21000ULL
#define TX_DEFAULT_CHAIN_ID 56U
#define TX_MANUAL_GAS_PRICE_WEI 3000000000ULL
#define TX_MANUAL_NONCE 0U
#define WEI_PER_BNB 1000000000000000000ULL

static tx_context_t s_tx_context;
#ifdef DEBUG_TX_VERIFY
static const char *TAG = "tx_context";
#endif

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

static bool add_u64(uint64_t a, uint64_t b, uint64_t *out)
{
    if (out == NULL || UINT64_MAX - a < b) {
        return false;
    }

    *out = a + b;
    return true;
}

static bool mul_u64(uint64_t a, uint64_t b, uint64_t *out)
{
    if (out == NULL || (a != 0 && b > UINT64_MAX / a)) {
        return false;
    }

    *out = a * b;
    return true;
}

static bool is_valid_address_prefix(const char *address)
{
    return address != NULL && address[0] == '0' && address[1] == 'x';
}

static bool parse_bnb_amount_wei(const char *amount, uint64_t *out)
{
    uint64_t whole = 0;
    uint64_t fraction = 0;
    uint64_t scale = WEI_PER_BNB / 10ULL;
    bool seen_digit = false;
    bool seen_dot = false;

    if (amount == NULL || out == NULL || amount[0] == '\0') {
        return false;
    }

    for (size_t i = 0; amount[i] != '\0'; i++) {
        char c = amount[i];

        if (c == '.') {
            if (seen_dot) {
                return false;
            }
            seen_dot = true;
            continue;
        }

        if (c < '0' || c > '9') {
            return false;
        }

        seen_digit = true;
        if (!seen_dot) {
            if (whole > (UINT64_MAX - (uint64_t)(c - '0')) / 10ULL) {
                return false;
            }
            whole = whole * 10ULL + (uint64_t)(c - '0');
        } else if (scale > 0) {
            fraction += (uint64_t)(c - '0') * scale;
            scale /= 10ULL;
        }
    }

    if (!seen_digit || whole > UINT64_MAX / WEI_PER_BNB) {
        return false;
    }

    if (!mul_u64(whole, WEI_PER_BNB, out) || !add_u64(*out, fraction, out)) {
        return false;
    }

    return *out > 0;
}

static void wei_to_bnb_text(uint64_t wei, char *out, size_t out_len)
{
    uint64_t whole;
    uint64_t fraction;
    uint64_t divisor = 100000000000000000ULL;
    char frac[19];
    size_t frac_len = 18;

    if (out == NULL || out_len == 0) {
        return;
    }

    whole = wei / WEI_PER_BNB;
    fraction = wei % WEI_PER_BNB;

    for (size_t i = 0; i < 18; i++) {
        frac[i] = (char)('0' + (fraction / divisor) % 10ULL);
        divisor /= 10ULL;
    }
    frac[18] = '\0';

    while (frac_len > 6 && frac[frac_len - 1] == '0') {
        frac_len--;
    }
    frac[frac_len] = '\0';

    snprintf(out, out_len, "%llu.%s BNB",
             (unsigned long long)whole, frac);
}

void tx_context_clear(void)
{
    secure_memzero(&s_tx_context, sizeof(s_tx_context));
}

void tx_context_session_wipe(void)
{
    memset(&s_tx_context, 0, sizeof(s_tx_context));
}

bool tx_context_prepare(const char *recipient_name,
                        const char *recipient_address,
                        const char *amount)
{
    tx_t tx;
    uint64_t amount_wei;
    uint64_t fee_wei;
    uint64_t total_wei;

    tx_context_clear();

    if (!is_valid_address_prefix(recipient_address) ||
        !parse_bnb_amount_wei(amount, &amount_wei) ||
        !tx_init(&tx) ||
        !tx_set_to(&tx, recipient_address)) {
        return false;
    }

    tx.gas_limit = TX_DEFAULT_GAS_LIMIT;
    tx.gas_price = TX_MANUAL_GAS_PRICE_WEI;
    if (!mul_u64(tx.gas_limit, tx.gas_price, &fee_wei) ||
        !add_u64(amount_wei, fee_wei, &total_wei) ||
        !tx_set_amount(&tx, amount_wei) ||
        !tx_set_nonce(&tx, TX_MANUAL_NONCE) ||
        !tx_set_chain(&tx, TX_DEFAULT_CHAIN_ID)) {
        return false;
    }

    s_tx_context.current_tx = tx;
    snprintf(s_tx_context.recipient_name, sizeof(s_tx_context.recipient_name),
             "%s", (recipient_name != NULL && recipient_name[0] != '\0') ?
             recipient_name : "Manual Recipient");
    snprintf(s_tx_context.recipient_address, sizeof(s_tx_context.recipient_address),
             "%s", recipient_address);
    snprintf(s_tx_context.amount, sizeof(s_tx_context.amount), "%s", amount);
    snprintf(s_tx_context.nonce, sizeof(s_tx_context.nonce),
             "%lu", (unsigned long)tx.nonce);
    snprintf(s_tx_context.gas_price_wei, sizeof(s_tx_context.gas_price_wei),
             "%llu", (unsigned long long)tx.gas_price);
    snprintf(s_tx_context.gas_limit, sizeof(s_tx_context.gas_limit),
             "%llu", (unsigned long long)tx.gas_limit);
    snprintf(s_tx_context.chain_id, sizeof(s_tx_context.chain_id),
             "%lu", (unsigned long)tx.chain_id);
    wei_to_bnb_text(fee_wei, s_tx_context.fee, sizeof(s_tx_context.fee));
    wei_to_bnb_text(total_wei, s_tx_context.total, sizeof(s_tx_context.total));
    s_tx_context.signed_status = false;
    s_tx_context.ready = true;
    return true;
}

bool tx_context_get(tx_context_t *out)
{
    if (out == NULL || !s_tx_context.ready) {
        return false;
    }

    *out = s_tx_context;
    return true;
}

bool tx_context_set_nonce(uint32_t nonce)
{
    if (!s_tx_context.ready || !tx_set_nonce(&s_tx_context.current_tx, nonce)) {
        return false;
    }

    snprintf(s_tx_context.nonce, sizeof(s_tx_context.nonce),
             "%lu", (unsigned long)s_tx_context.current_tx.nonce);
    secure_memzero(s_tx_context.signed_tx_hex,
                   sizeof(s_tx_context.signed_tx_hex));
    s_tx_context.signed_status = false;
    return true;
}

bool tx_context_sign_current(void)
{
    char wallet_address[43];
    char recovered_address[43];

    if (!s_tx_context.ready) {
        return false;
    }

    secure_memzero(wallet_address, sizeof(wallet_address));
    secure_memzero(recovered_address, sizeof(recovered_address));
    secure_memzero(s_tx_context.signed_tx_hex,
                   sizeof(s_tx_context.signed_tx_hex));

    if (account_manager_get_active() != ACCOUNT_BNB) {
        s_tx_context.signed_status = false;
        return false;
    }

    if (!wallet_address_get_eth(wallet_address) ||
        !signer_verify_matches_address(wallet_address)) {
        secure_memzero(wallet_address, sizeof(wallet_address));
        s_tx_context.signed_status = false;
        return false;
    }

    if (!tx_build_signed(&s_tx_context.current_tx,
                         s_tx_context.signed_tx_hex,
                         sizeof(s_tx_context.signed_tx_hex))) {
        secure_memzero(wallet_address, sizeof(wallet_address));
        s_tx_context.signed_status = false;
        return false;
    }

    if (!tx_recover_sender_from_signed_hex(s_tx_context.signed_tx_hex,
                                           recovered_address) ||
        !address_equal_lowercase(wallet_address, recovered_address)) {
#ifdef DEBUG_TX_VERIFY
        ESP_LOGE(TAG, "[TX_DEBUG] signing status: FAIL");
        ESP_LOGE(TAG, "[TX_DEBUG] dashboard address: %s", wallet_address);
        ESP_LOGE(TAG, "[TX_DEBUG] recovered sender: %s", recovered_address);
#endif
        secure_memzero(wallet_address, sizeof(wallet_address));
        secure_memzero(recovered_address, sizeof(recovered_address));
        secure_memzero(s_tx_context.signed_tx_hex,
                       sizeof(s_tx_context.signed_tx_hex));
        s_tx_context.signed_status = false;
        return false;
    }

#ifdef DEBUG_TX_VERIFY
    ESP_LOGI(TAG, "[TX_DEBUG] dashboard address: %s", wallet_address);
    ESP_LOGI(TAG, "[TX_DEBUG] recovered sender: %s", recovered_address);
    ESP_LOGI(TAG, "[TX_DEBUG] signing status: PASS");
#endif
    secure_memzero(wallet_address, sizeof(wallet_address));
    secure_memzero(recovered_address, sizeof(recovered_address));
    s_tx_context.signed_status = true;
    return true;
}
