/**
 * @file scr_splash.h
 * Splash / Boot Screen for ColdWalletESP
 *
 * Displays boot sequence with animated progress.
 * After completion, navigates to Onboarding.
 */

#ifndef SCR_SPLASH_H
#define SCR_SPLASH_H

#include "lvgl/lvgl.h"

/**
 * Create and return the splash screen
 /** Callback type for when splash boot sequence completes */
 typedef void (*scr_splash_complete_cb_t)(void* user_data);

 /**
  * Create the splash screen
  * @return Screen object
  */
 lv_obj_t* scr_splash_create(void);

 /**
  * Set callback to invoke when boot sequence completes
  * @param cb        Callback function
  * @param user_data User data passed to callback
  */
 void scr_splash_set_on_complete(scr_splash_complete_cb_t cb, void* user_data);

 #endif /* SCR_SPLASH_H */
