#include "security_utils.h"

#include <stdint.h>

void secure_memzero(void *ptr, size_t len)
{
    volatile uint8_t *p = (volatile uint8_t *)ptr;

    if (ptr == NULL || len == 0) {
        return;
    }

    while (len-- > 0) {
        *p++ = 0;
    }
}
