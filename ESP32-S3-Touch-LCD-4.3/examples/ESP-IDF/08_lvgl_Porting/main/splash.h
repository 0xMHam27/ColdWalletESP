/*
 * splash.h — Splash screen for ColdWalletESP (LVGL v8)
 */

#pragma once

#include "lvgl.h"

/**
 * Create and show the splash screen.
 * Call this after lvgl_port_init() and before releasing the LVGL mutex.
 */
void splash_create(void);
