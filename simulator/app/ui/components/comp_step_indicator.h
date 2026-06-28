/**
 * @file comp_step_indicator.h
 * Step Indicator Component — 5 dots showing boot progress
 *
 * Visual: 5 small dots, active = Bitcoin Orange, inactive = Gray
 */

#ifndef COMP_STEP_INDICATOR_H
#define COMP_STEP_INDICATOR_H

#include "lvgl/lvgl.h"

#define COMP_STEP_DOT_COUNT   5
#define COMP_STEP_DOT_SIZE    10
#define COMP_STEP_DOT_GAP     22

/**
 * Step indicator context
 */
typedef struct {
    lv_obj_t* container;
    lv_obj_t* dots[COMP_STEP_DOT_COUNT];
    int current_step;  /* 0-based, -1 = hidden */
} comp_step_indicator_t;

/**
 * Create step indicator component
 * @param parent  Parent object
 * @return Step indicator context
 */
comp_step_indicator_t comp_step_indicator_create(lv_obj_t* parent);

/**
 * Set current active step
 * @param indicator  Step indicator context
 * @param step       Active step (0-4), -1 to hide all
 */
void comp_step_indicator_set_step(comp_step_indicator_t* indicator, int step);

#endif /* COMP_STEP_INDICATOR_H */
