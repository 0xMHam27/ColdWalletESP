#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool entropy_generate(uint8_t *buf, size_t len);
