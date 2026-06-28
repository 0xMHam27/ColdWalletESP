#pragma once

#include <stdbool.h>
#include <stdint.h>

bool wallet_generate_seed(const char mnemonic[12][16], uint8_t seed[64]);
