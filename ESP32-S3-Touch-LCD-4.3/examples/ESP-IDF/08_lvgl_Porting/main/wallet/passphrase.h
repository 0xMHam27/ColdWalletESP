#pragma once

#include <stdbool.h>
#include <stddef.h>

#define WALLET_PASSPHRASE_MAX_LEN 64

bool wallet_passphrase_is_enabled(void);
bool wallet_passphrase_set(const char *passphrase);
void wallet_passphrase_disable(void);
void wallet_passphrase_session_wipe(void);
size_t wallet_passphrase_copy(char *buffer, size_t buffer_len);
