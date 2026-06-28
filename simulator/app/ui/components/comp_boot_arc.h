/**
 * @file comp_boot_arc.h
 * Boot Arc Component — Circular progress arc with Bitcoin logo
 *
 * Visual: Orange arc ring with Bitcoin "₿" symbol centered inside.
 * Used during splash/boot sequence.
 */

#ifndef COMP_BOOT_ARC_H
#define COMP_BOOT_ARC_H

#include "lvgl/lvgl.h"

#define COMP_BOOT_ARC_SIZE 200  /* Diameter in pixels */

/**
 * Boot arc context (holds widget references)
 */
typedef struct {
    lv_obj_t* container;   /* Outer container */
    lv_obj_t* arc;         /* LVGL arc widget */
    lv_obj_t* logo;        /* Bitcoin logo label */
} comp_boot_arc_t;

/**
 * Create boot arc component
 * @param parent  Parent object
 * @return Boot arc context
 */
comp_boot_arc_t comp_boot_arc_create(lv_obj_t* parent);

/**
 * Set arc progress value
 * @param arc     Boot arc context
 * @param value   0-100 progress value
 * @param anim    LV_ANIM_ON or LV_ANIM_OFF
 */
void comp_boot_arc_set_value(comp_boot_arc_t* arc, int32_t value, lv_anim_enable_t anim);

#endif /* COMP_BOOT_ARC_H */
