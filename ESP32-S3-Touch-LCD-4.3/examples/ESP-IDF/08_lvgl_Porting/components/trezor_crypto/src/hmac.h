#ifndef __HMAC_H__
#define __HMAC_H__

#include <stddef.h>
#include <stdint.h>

void hmac_sha512(const uint8_t *key, size_t key_len,
                 const uint8_t *msg, size_t msg_len,
                 uint8_t hmac[64]);

#endif
