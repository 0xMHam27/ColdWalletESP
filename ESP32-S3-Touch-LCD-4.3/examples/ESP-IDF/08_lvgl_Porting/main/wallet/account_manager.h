#pragma once

#include <stdbool.h>

typedef enum
{
    ACCOUNT_BNB = 0,
    ACCOUNT_BTC = 1,
} account_type_t;

typedef struct
{
    account_type_t active;
    char bnb_address[43];
    char btc_address[90];
} account_state_t;

bool account_manager_load(void);
bool account_manager_save(void);

account_type_t account_manager_get_active(void);
void account_manager_set_active(account_type_t type);

const char *account_manager_get_address(void);
const char *account_manager_get_network_name(void);
