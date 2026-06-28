/**
 * @file nav.h
 * Screen Navigation Stack for ColdWalletESP
 *
 * Manual screen stack with push/pop transitions.
 * Maximum stack depth: 8 screens.
 */

#ifndef NAV_H
#define NAV_H

#include "lvgl/lvgl.h"

#define NAV_MAX_DEPTH 8

/**
 * Navigation transition types
 */
typedef enum {
    NAV_TRANS_NONE,          /* Instant switch */
    NAV_TRANS_SLIDE_LEFT,    /* Forward navigation */
    NAV_TRANS_SLIDE_RIGHT,   /* Back navigation */
    NAV_TRANS_FADE,          /* Reset / root navigation */
} nav_transition_t;

/**
 * Initialize the navigation stack
 */
void nav_init(void);

/**
 * Push a new screen onto the stack
 * @param screen  New screen to display
 * @param trans   Transition type
 */
void nav_push(lv_obj_t* screen, nav_transition_t trans);

/**
 * Pop the current screen and return to previous
 * @param trans   Transition type
 * @return true if popped, false if at root
 */
bool nav_pop(nav_transition_t trans);

/**
 * Reset the stack to a single screen
 * @param screen  New root screen
 * @param trans   Transition type
 */
void nav_reset(lv_obj_t* screen, nav_transition_t trans);

/**
 * Get the current active screen
 * @return Pointer to active screen
 */
lv_obj_t* nav_current(void);

/**
 * Get current stack depth
 * @return Number of screens in stack
 */
int nav_depth(void);

#endif /* NAV_H */
