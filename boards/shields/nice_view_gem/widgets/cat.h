#pragma once

#include <lvgl.h>
#include "util.h"

/* What the cat is doing. CAT_SIT (standing still) is 0 so that a zeroed state starts there. */
#define CAT_SIT 0
#define CAT_WALK 1
#define CAT_SLEEP 2

/* Which way the cat faces. CAT_DIR_RIGHT is 0 so that a zeroed state starts facing right. */
#define CAT_DIR_RIGHT 0
#define CAT_DIR_LEFT 1

/* The cat walks CAT_STEP_PX per key press and turns around at either edge. */
#define CAT_STEP_PX 3
#define CAT_X_MAX (120 - 44)

/* The cat stops walking when no key is pressed for this long. */
#define CAT_STOP_MS 700

struct cat_status_state {
    bool pressed;
};

void cat_step(struct status_state *state);
void draw_cat_status(lv_obj_t *canvas, const struct status_state *state);
