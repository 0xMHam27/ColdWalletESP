#include "wallet_state.h"

static wallet_state_t s_wallet_state = WALLET_STATE_EMPTY;

wallet_state_t wallet_state_get(void)
{
    return s_wallet_state;
}

void wallet_state_set(wallet_state_t state)
{
    s_wallet_state = state;
}

