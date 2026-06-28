/**
 * @file pin_layout.h
 * PIN Screen Layout Constants — SHARED between Simulator and Hardware
 *
 * These values are LOCKED from hardware validation (Phase 2.1L/2.1M).
 * DO NOT MODIFY without re-validating on ESP32-S3 Waveshare 4.3" board.
 *
 * Last updated: Phase 2.1M
 */

#ifndef PIN_LAYOUT_H
#define PIN_LAYOUT_H

/* ---- Logo (pre-sized PNG) ---- */
#define PIN_LOGO_W          22
#define PIN_LOGO_H          35

/* ---- Ring ---- */
#define PIN_RING_SIZE       64

/* ---- PIN Dots ---- */
#define PIN_DOT_DIA         14
#define PIN_DOT_GAP         16

/* ---- Keypad (visual size) ---- */
#define PIN_BTN_W           82
#define PIN_BTN_H           52

/* ---- Keypad (touch hitbox) ---- */
#define PIN_BTN_EXT_CLICK   4       /* extends each side by 4px = 90×60 */

/* ---- Keypad spacing ---- */
#define PIN_KEYPAD_ROW_GAP  9
#define PIN_KEYPAD_COL_GAP  16

/* ---- Flex spacing (uniform gap between root children) ---- */
#define PIN_FLEX_ROW_GAP    12

/* ---- Root Y offset from screen center ---- */
#define PIN_ROOT_Y_OFFSET   0       /* centered */

/* ---- Footer opacity (~70%) ---- */
#define PIN_FOOTER_OPA      178

/* ---- Battery position ---- */
#define PIN_BATTERY_RIGHT   -20     /* from right edge */
#define PIN_BATTERY_TOP     16      /* from top edge */

#endif /* PIN_LAYOUT_H */
