#pragma once

#include <stdbool.h>

extern bool wallet_locked;

typedef enum {
    AUTO_LOCK_TIMEOUT_NEVER = 0,
    AUTO_LOCK_TIMEOUT_30_SECONDS,
    AUTO_LOCK_TIMEOUT_1_MINUTE,
    AUTO_LOCK_TIMEOUT_5_MINUTES
} auto_lock_timeout_t;

void auto_lock_init(void);
void auto_lock_note_activity(void);
void auto_lock_task(void);
bool auto_lock_is_locked(void);
void auto_lock_restore_previous_screen(void);
void auto_lock_request_lock(void);
void auto_lock_cycle_timeout(void);
auto_lock_timeout_t auto_lock_get_timeout(void);
const char *auto_lock_get_timeout_label(void);
const char *auto_lock_get_status_symbol(void);
