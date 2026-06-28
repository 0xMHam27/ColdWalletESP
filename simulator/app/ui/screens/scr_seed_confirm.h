#pragma once

#include "lvgl/lvgl.h"

lv_obj_t* scr_seed_confirm_create(void);
bool scr_seed_confirm_is_confirmed(void);
void scr_seed_confirm_start_confirmation(void);
