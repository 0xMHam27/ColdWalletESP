/*
 * receive_screen.h — Receive Screen (Phase 3.1E)
 */
#pragma once

#include <stdbool.h>

#include "lvgl.h"

void receive_screen_create(void);
void receive_screen_refresh_address(void);
bool receive_screen_get_copy_buffer(char address[43]);
