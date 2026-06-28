#pragma once

#include <stdbool.h>

typedef struct {
    char mnemonic[12][16];
    bool mnemonic_confirmed;
    bool restore_mode;
} onboarding_ctx_t;

extern onboarding_ctx_t g_onboarding;

void onboarding_context_reset(void);
