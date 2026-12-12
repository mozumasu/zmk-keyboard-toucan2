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
#define CAT_X_MAX (120 - CAT_W)

/* The cat stops walking when no key is pressed for this long. */
#define CAT_STOP_MS 700

/*
 * Two keys pressed within CAT_CHORD_MS of each other, or a combo, make the cat jump.
 * cat_jump counts the jump frames (0: on the ground), one every CAT_JUMP_FRAME_MS.
 */
#define CAT_CHORD_MS 40
#define CAT_JUMP_FRAME_MS 40
#define CAT_JUMP_FRAMES 8

struct cat_status_state {
    bool pressed;
    bool chord;
};

void cat_step(struct status_state *state);
void cat_jump_step(struct status_state *state);
void draw_cat_status(lv_obj_t *canvas, const struct status_state *state);
