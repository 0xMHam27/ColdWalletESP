#pragma once

typedef enum {
    SESSION_WIPE_MINIMAL = 0,
    SESSION_WIPE_RELAXED,
    SESSION_WIPE_AGGRESSIVE
} session_wipe_mode_t;

void session_wipe_sensitive_data(void);
void session_wipe_set_mode(session_wipe_mode_t mode);
void session_wipe_cycle_mode(void);
session_wipe_mode_t session_wipe_get_mode(void);
const char *session_wipe_get_mode_label(void);
