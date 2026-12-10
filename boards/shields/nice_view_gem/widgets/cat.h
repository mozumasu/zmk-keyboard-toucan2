#pragma once

#include <lvgl.h>
#include "util.h"

struct cat_status_state {
    bool pressed;
};

void draw_cat_status(lv_obj_t *canvas, const struct status_state *state);
