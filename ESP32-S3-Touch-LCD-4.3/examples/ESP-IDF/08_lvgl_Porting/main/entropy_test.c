#include "entropy_test.h"

#include "esp_log.h"
#include "esp_random.h"

#include <stdlib.h>

static const char *TAG = "entropy_test";

static entropy_test_result_t s_result = {
    .ran = false,
    .pass = false,
    .sample_bytes = ENTROPY_TEST_SAMPLE_BYTES,
    .total_bits = ENTROPY_TEST_SAMPLE_BYTES * 8U,
    .ones = 0,
    .zeros = 0,
    .bias_percent = 0.0f,
};

static uint8_t popcount8(uint8_t value)
{
    uint8_t count = 0;

    while (value != 0) {
        count += (uint8_t)(value & 1U);
        value >>= 1;
    }

    return count;
}

void entropy_test_run_once(void)
{
    uint8_t samples[ENTROPY_TEST_SAMPLE_BYTES];
    uint32_t ones = 0;

    if (s_result.ran) {
        return;
    }

    esp_fill_random(samples, sizeof(samples));

    for (size_t i = 0; i < sizeof(samples); i++) {
        ones += popcount8(samples[i]);
    }

    s_result.ones = ones;
    s_result.zeros = s_result.total_bits - ones;
    s_result.bias_percent =
        ((float)abs((int)s_result.ones - (int)s_result.zeros) * 100.0f) /
        (float)s_result.total_bits;
    s_result.pass = (s_result.bias_percent < 5.0f);
    s_result.ran = true;

    ESP_LOGI(TAG, "ENTROPY_SELF_TEST: %s", s_result.pass ? "PASS" : "FAIL");
    ESP_LOGI(TAG, "samples=%u bytes ones=%lu zeros=%lu bias=%.2f%%",
             (unsigned)s_result.sample_bytes,
             (unsigned long)s_result.ones,
             (unsigned long)s_result.zeros,
             (double)s_result.bias_percent);
}

const entropy_test_result_t *entropy_test_get_result(void)
{
    return &s_result;
}
