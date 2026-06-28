#include "entropy.h"

#include "esp_random.h"

bool entropy_generate(uint8_t *buf, size_t len)
{
    if (buf == NULL || len == 0) {
        return false;
    }

    esp_fill_random(buf, len);
    return true;
}
