#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "transaction.h"

bool tx_build_signed(const tx_t *tx, char *signed_hex, size_t max_len);
bool tx_recover_sender_from_signed_hex(const char *signed_hex, char address[43]);
