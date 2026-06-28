#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "transaction.h"

bool rlp_encode_transaction(const tx_t *tx, uint8_t *out, size_t *out_len);
