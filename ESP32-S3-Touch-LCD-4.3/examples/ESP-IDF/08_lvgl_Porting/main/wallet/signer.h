#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool tx_hash_keccak(const uint8_t *unsigned_tx, size_t unsigned_tx_len, uint8_t hash[32]);
bool signer_keccak_self_test(void);
bool tx_sign(const uint8_t hash[32], uint8_t r[32], uint8_t s[32], uint8_t *v);
bool signer_set_account_private_key(const uint8_t private_key[32]);
bool signer_get_account_eth_address(char address[43]);
bool signer_verify_matches_address(const char *expected_address);
bool signer_recover_eth_address(const uint8_t hash[32],
                                const uint8_t r[32],
                                const uint8_t s[32],
                                uint8_t v,
                                char address[43]);
void signer_clear_account_private_key(void);
void signer_session_wipe_private_key(void);
