/**
 * @file nav.cpp
 * Navigation Stack implementation for ColdWalletESP
 */

#include "nav.h"

/* Navigation stack */
static struct {
    lv_obj_t* screens[NAV_MAX_DEPTH];
    int top;
    bool initialized;
} nav_state;

/* Convert our transition enum to LVGL animation type */
static lv_screen_load_anim_t to_lv_anim(nav_transition_t trans)
{
    switch (trans) {
        case NAV_TRANS_SLIDE_LEFT:  return LV_SCR_LOAD_ANIM_MOVE_LEFT;
        case NAV_TRANS_SLIDE_RIGHT: return LV_SCR_LOAD_ANIM_MOVE_RIGHT;
        case NAV_TRANS_FADE:        return LV_SCR_LOAD_ANIM_FADE_IN;
        case NAV_TRANS_NONE:
        default:                    return LV_SCR_LOAD_ANIM_NONE;
    }
}

void nav_init(void)
{
    nav_state.top = -1;
    nav_state.initialized = true;
}

void nav_push(lv_obj_t* screen, nav_transition_t trans)
{
    if (!nav_state.initialized) return;
    if (screen == nullptr) return;

    if (nav_state.top < NAV_MAX_DEPTH - 1) {
        /* Store current screen before pushing */
        nav_state.top++;
        nav_state.screens[nav_state.top] = screen;

        /* Load new screen with animation */
        lv_screen_load_anim(screen, to_lv_anim(trans), 300, 0, false);
    }
}

bool nav_pop(nav_transition_t trans)
{
    if (!nav_state.initialized) return false;
    if (nav_state.top <= 0) return false; /* At root, can't pop */

    /* Remove current screen from stack */
    lv_obj_t* old_screen = nav_state.screens[nav_state.top];
    nav_state.top--;

    /* Get previous screen */
    lv_obj_t* prev_screen = nav_state.screens[nav_state.top];

    /* Load previous screen with back animation */
    lv_screen_load_anim(prev_screen, to_lv_anim(trans), 300, 0, false);

    /* Delete old screen after transition */
    lv_obj_delete_delayed(old_screen, 350);

    return true;
}

void nav_reset(lv_obj_t* screen, nav_transition_t trans)
{
    if (!nav_state.initialized) return;
    if (screen == nullptr) return;

    /* Delete all screens except the new one */
    for (int i = 0; i <= nav_state.top; i++) {
        if (nav_state.screens[i] != screen) {
            lv_obj_delete_delayed(nav_state.screens[i], 350);
        }
    }

    /* Reset stack */
    nav_state.top = 0;
    nav_state.screens[0] = screen;

    /* Load new root screen */
    lv_screen_load_anim(screen, to_lv_anim(trans), 200, 0, false);
}

lv_obj_t* nav_current(void)
{
    if (!nav_state.initialized || nav_state.top < 0) {
        return lv_screen_active();
    }
    return nav_state.screens[nav_state.top];
}

int nav_depth(void)
{
    return nav_state.top + 1;
}
