#ifndef __PBKDF2_H__
#define __PBKDF2_H__

#include <stddef.h>
#include <stdint.h>

void pbkdf2_hmac_sha512(const uint8_t *pass, size_t pass_len,
                        const uint8_t *salt, size_t salt_len,
                        uint32_t iterations,
                        uint8_t *key, size_t key_len);

#endif
