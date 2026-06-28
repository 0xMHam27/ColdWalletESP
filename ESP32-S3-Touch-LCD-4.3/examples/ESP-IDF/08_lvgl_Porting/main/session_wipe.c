#include "session_wipe.h"

#include <string.h>

#include "onboarding_context.h"
#include "wallet/passphrase.h"
#include "wallet/signer.h"
#include "wallet/tx_context.h"

static session_wipe_mode_t s_wipe_mode = SESSION_WIPE_MINIMAL;

void session_wipe_sensitive_data(void)
{
    tx_context_session_wipe();

    if (s_wipe_mode == SESSION_WIPE_RELAXED ||
        s_wipe_mode == SESSION_WIPE_AGGRESSIVE) {
        wallet_passphrase_session_wipe();
        signer_session_wipe_private_key();
    }

    if (s_wipe_mode == SESSION_WIPE_AGGRESSIVE) {
        memset(&g_onboarding, 0, sizeof(g_onboarding));
    }
}

void session_wipe_set_mode(session_wipe_mode_t mode)
{
    if (mode < SESSION_WIPE_MINIMAL || mode > SESSION_WIPE_AGGRESSIVE) {
        return;
    }

    s_wipe_mode = mode;
}

void session_wipe_cycle_mode(void)
{
    if (s_wipe_mode == SESSION_WIPE_AGGRESSIVE) {
        s_wipe_mode = SESSION_WIPE_MINIMAL;
    } else {
        s_wipe_mode = (session_wipe_mode_t)(s_wipe_mode + 1);
    }
}

session_wipe_mode_t session_wipe_get_mode(void)
{
    return s_wipe_mode;
}

const char *session_wipe_get_mode_label(void)
{
    switch (s_wipe_mode) {
        case SESSION_WIPE_RELAXED:
            return "Relaxed";
        case SESSION_WIPE_AGGRESSIVE:
            return "Aggressive";
        case SESSION_WIPE_MINIMAL:
        default:
            return "Minimal";
    }
}
