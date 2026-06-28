#include "bip39.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "entropy.h"
#include "security_utils.h"

const char *mnemonic_from_data(const uint8_t *data, int len);
void mnemonic_clear(void);

bool mnemonic_generate_12(char words[12][16])
{
    uint8_t entropy[16];

    if (words == NULL) {
        return false;
    }

    memset(words, 0, sizeof(char[12][16]));

    if (!entropy_generate(entropy, sizeof(entropy))) {
        secure_memzero(entropy, sizeof(entropy));
        return false;
    }

    const char *mnemonic = mnemonic_from_data(entropy, sizeof(entropy));
    secure_memzero(entropy, sizeof(entropy));

    if (mnemonic == NULL) {
        return false;
    }

    for (size_t word_index = 0; word_index < 12; word_index++) {
        size_t char_index = 0;

        while (*mnemonic != '\0' && *mnemonic != ' ') {
            if (char_index >= 15) {
                mnemonic_clear();
                secure_memzero(words, sizeof(char[12][16]));
                return false;
            }

            words[word_index][char_index++] = *mnemonic++;
        }

        words[word_index][char_index] = '\0';

        if (word_index < 11) {
            if (*mnemonic != ' ') {
                mnemonic_clear();
                secure_memzero(words, sizeof(char[12][16]));
                return false;
            }
            mnemonic++;
        }
    }

    if (*mnemonic != '\0') {
        mnemonic_clear();
        secure_memzero(words, sizeof(char[12][16]));
        return false;
    }

    mnemonic_clear();
    return true;
}
