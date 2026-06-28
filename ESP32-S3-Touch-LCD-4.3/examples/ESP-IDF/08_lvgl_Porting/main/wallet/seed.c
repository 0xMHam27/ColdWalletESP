#include "seed.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "pbkdf2.h"
#include "passphrase.h"
#include "security_utils.h"

#define BIP39_WORD_COUNT_12 12
#define BIP39_WORD_SLOT_LEN 16
#define BIP39_SEED_LEN 64
#define BIP39_PBKDF2_ROUNDS 2048

static bool mnemonic_to_sentence(const char mnemonic[12][16],
                                 char *sentence,
                                 size_t sentence_len)
{
    size_t offset = 0;

    if (mnemonic == NULL || sentence == NULL || sentence_len == 0) {
        return false;
    }

    sentence[0] = '\0';

    for (size_t i = 0; i < BIP39_WORD_COUNT_12; i++) {
        size_t word_len = strnlen(mnemonic[i], BIP39_WORD_SLOT_LEN);

        if (word_len == 0 || word_len >= BIP39_WORD_SLOT_LEN) {
            secure_memzero(sentence, sentence_len);
            return false;
        }

        if (i > 0) {
            if (offset + 1 >= sentence_len) {
                secure_memzero(sentence, sentence_len);
                return false;
            }
            sentence[offset++] = ' ';
        }

        if (offset + word_len >= sentence_len) {
            secure_memzero(sentence, sentence_len);
            return false;
        }

        memcpy(&sentence[offset], mnemonic[i], word_len);
        offset += word_len;
        sentence[offset] = '\0';
    }

    return true;
}

bool wallet_generate_seed(const char mnemonic[12][16], uint8_t seed[64])
{
    static const char salt_prefix[] = "mnemonic";
    char sentence[(BIP39_WORD_COUNT_12 * (BIP39_WORD_SLOT_LEN - 1)) +
                  (BIP39_WORD_COUNT_12 - 1) + 1];
    char passphrase[WALLET_PASSPHRASE_MAX_LEN + 1];
    char salt[sizeof(salt_prefix) + WALLET_PASSPHRASE_MAX_LEN];
    size_t passphrase_len;
    size_t salt_len;

    if (mnemonic == NULL || seed == NULL) {
        return false;
    }

    secure_memzero(seed, BIP39_SEED_LEN);
    secure_memzero(passphrase, sizeof(passphrase));
    secure_memzero(salt, sizeof(salt));

    if (!mnemonic_to_sentence(mnemonic, sentence, sizeof(sentence))) {
        return false;
    }

    memcpy(salt, salt_prefix, sizeof(salt_prefix) - 1);
    salt_len = sizeof(salt_prefix) - 1;
    passphrase_len = wallet_passphrase_copy(passphrase, sizeof(passphrase));
    if (passphrase_len > 0) {
        memcpy(&salt[salt_len], passphrase, passphrase_len);
        salt_len += passphrase_len;
    }

    pbkdf2_hmac_sha512((const uint8_t *)sentence, strlen(sentence),
                       (const uint8_t *)salt, salt_len,
                       BIP39_PBKDF2_ROUNDS,
                       seed, BIP39_SEED_LEN);

    secure_memzero(sentence, sizeof(sentence));
    secure_memzero(passphrase, sizeof(passphrase));
    secure_memzero(salt, sizeof(salt));

    return true;
}
