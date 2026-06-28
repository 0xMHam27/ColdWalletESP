#pragma once

#include <stdbool.h>

bool seed_store_encrypted_mnemonic(const char mnemonic[12][16]);
bool seed_load_encrypted_mnemonic(void);
bool seed_load_encrypted_mnemonic_words(char mnemonic[12][16]);
bool seed_erase_encrypted_mnemonic(void);
