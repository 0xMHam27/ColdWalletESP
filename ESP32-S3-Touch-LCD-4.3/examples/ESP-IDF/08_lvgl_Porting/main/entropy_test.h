#ifndef ENTROPY_TEST_H
#define ENTROPY_TEST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ENTROPY_TEST_SAMPLE_BYTES 1024U

typedef struct {
    bool ran;
    bool pass;
    size_t sample_bytes;
    uint32_t total_bits;
    uint32_t ones;
    uint32_t zeros;
    float bias_percent;
} entropy_test_result_t;

void entropy_test_run_once(void);
const entropy_test_result_t *entropy_test_get_result(void);

#endif /* ENTROPY_TEST_H */
