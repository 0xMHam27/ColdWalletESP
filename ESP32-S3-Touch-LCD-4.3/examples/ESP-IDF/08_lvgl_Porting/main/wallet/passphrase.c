#include "passphrase.h"

#include <stdio.h>
#include <string.h>

#include "security_utils.h"

static bool s_passphrase_enabled = false;
static char s_passphrase[WALLET_PASSPHRASE_MAX_LEN + 1];

bool wallet_passphrase_is_enabled(void)
{
    return s_passphrase_enabled;
}

bool wallet_passphrase_set(const char *passphrase)
{
    if (passphrase == NULL) {
        return false;
    }

    secure_memzero(s_passphrase, sizeof(s_passphrase));
    snprintf(s_passphrase, sizeof(s_passphrase), "%s", passphrase);
    s_passphrase_enabled = true;
    return true;
}

void wallet_passphrase_disable(void)
{
    secure_memzero(s_passphrase, sizeof(s_passphrase));
    s_passphrase_enabled = false;
}

void wallet_passphrase_session_wipe(void)
{
    memset(s_passphrase, 0, sizeof(s_passphrase));
    s_passphrase_enabled = false;
}

size_t wallet_passphrase_copy(char *buffer, size_t buffer_len)
{
    size_t len;

    if (buffer == NULL || buffer_len == 0) {
        return 0;
    }

    buffer[0] = '\0';
    if (!s_passphrase_enabled) {
        return 0;
    }

    snprintf(buffer, buffer_len, "%s", s_passphrase);
    len = strnlen(buffer, buffer_len);
    if (len >= buffer_len) {
        buffer[buffer_len - 1] = '\0';
        len = buffer_len - 1;
    }

    return len;
}
