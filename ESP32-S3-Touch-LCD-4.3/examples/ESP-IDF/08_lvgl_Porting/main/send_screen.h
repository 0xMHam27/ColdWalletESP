/*
 * send_screen.h — Send Screen (Phase 3.1D-A)
 */
#pragma once

#include "lvgl.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool has_selected_contact;
    char selected_contact_name[32];
    char recipient_address[43];
    char amount[17];
} send_review_data_t;

void send_screen_create(void);
void send_screen_select_contact(uint8_t idx);
void send_screen_get_review_data(send_review_data_t *out);
