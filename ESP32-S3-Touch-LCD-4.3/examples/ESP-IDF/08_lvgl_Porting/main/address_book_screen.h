#pragma once

#include "lvgl.h"

typedef enum {
    ADDRESS_BOOK_MODE_MANAGE,
    ADDRESS_BOOK_MODE_PICKER,
} address_book_mode_t;

address_book_mode_t address_book_screen_current_mode(void);
void address_book_screen_create(address_book_mode_t mode);
