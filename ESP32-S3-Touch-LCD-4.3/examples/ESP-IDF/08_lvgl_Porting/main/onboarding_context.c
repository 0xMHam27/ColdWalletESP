#include "onboarding_context.h"
#include "wallet/security_utils.h"

onboarding_ctx_t g_onboarding;

void onboarding_context_reset(void)
{
    secure_memzero(&g_onboarding, sizeof(g_onboarding));
}
