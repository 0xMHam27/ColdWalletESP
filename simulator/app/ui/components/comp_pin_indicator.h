/**
 * @file comp_pin_indicator.h
 * PIN Indicator Component — 6 circles showing PIN entry progress
 *
 * Neutral gray state only (no filled/error states in Phase 2.1).
 * Fixed coordinates, no flex layout.
 *
 * Dimensions (Phase 2.1B):
 *   Dot diameter: 12px
 *   Edge gap:     18px
 *   Stride:       30px (center-to-center)
 *   Total width:  174px (6×12 + 5×18)
 */

#ifndef COMP_PIN_INDICATOR_H
#define COMP_PIN_INDICATOR_H

#include "lvgl/lvgl.h"

#define PIN_INDICATOR_COUNT     6
#define PIN_INDICATOR_DOT_DIA   12
#define PIN_INDICATOR_DOT_GAP   18
#define PIN_INDICATOR_DOT_STRIDE (PIN_INDICATOR_DOT_DIA + PIN_INDICATOR_DOT_GAP)

typedef struct {
    lv_obj_t* container;
    lv_obj_t* dots[PIN_INDICATOR_COUNT];
} comp_pin_indicator_t;

comp_pin_indicator_t comp_pin_indicator_create(lv_obj_t* parent);
void comp_pin_indicator_set_filled(comp_pin_indicator_t* ctx, int filled);

#endif /* COMP_PIN_INDICATOR_H */
