#pragma once

#include "lvgl/lvgl.h"

extern bool wallet_locked;

void auto_lock_init(void);
void auto_lock_note_activity(void);
void auto_lock_task(void);
bool auto_lock_is_locked(void);
void auto_lock_restore_previous_screen(void);
