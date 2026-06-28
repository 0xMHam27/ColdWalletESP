/**
 * @file comp_progress_bar.h
 * Progress Bar Component — Horizontal bar with percentage label
 *
 * Visual: 640px wide, 12px tall, Bitcoin Orange fill, dark gray background
 * Percentage text right-aligned to the bar
 */

#ifndef COMP_PROGRESS_BAR_H
#define COMP_PROGRESS_BAR_H

#include "lvgl/lvgl.h"

#define COMP_PROGRESS_BAR_WIDTH   640
#define COMP_PROGRESS_BAR_HEIGHT  12

/**
 * Progress bar context
 */
typedef struct {
    lv_obj_t* container;
    lv_obj_t* bar;
    lv_obj_t* label;      /* Percentage text */
} comp_progress_bar_t;

/**
 * Create progress bar component
 * @param parent  Parent object
 * @return Progress bar context
 */
comp_progress_bar_t comp_progress_bar_create(lv_obj_t* parent);

/**
 * Set progress value
 * @param pbar    Progress bar context
 * @param value   0-100 progress value
 * @param anim    LV_ANIM_ON or LV_ANIM_OFF
 */
void comp_progress_bar_set_value(comp_progress_bar_t* pbar, int32_t value, lv_anim_enable_t anim);

/**
 * Show or hide the percentage label
 * @param pbar    Progress bar context
 * @param visible true to show, false to hide
 */
void comp_progress_bar_set_label_visible(comp_progress_bar_t* pbar, bool visible);

#endif /* COMP_PROGRESS_BAR_H */
