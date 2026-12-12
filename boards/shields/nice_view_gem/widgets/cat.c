#include <zephyr/kernel.h>

#include "cat.h"

/*
 * A character that lives where the WPM chart used to be: a round seal, or a cat with CONFIG_TOUCAN_MASCOT_CAT.
 * It moves while keys are pressed, turns around at either edge, stops when typing stops,
 * and sleeps when the keyboard is idle. It jumps when two keys are pressed together or a combo fires.
 *
 * The seal curls up into a ball and rolls forward, face first: each key press shows the next frame.
 * It sits upright when typing stops and closes its eye when idle. Only the outlines are drawn.
 * Every seal picture sits in a 39x39 box, touching its bottom edge, so that the rolling frames share one ground line.
 * The seal pictures are drawn as text in assets/seal/ and turned into seal_images.h by scripts/seal_images.py.
 *
 * The cat walks with two alternating frames, stands still when typing stops and lies down to sleep.
 */
#if IS_ENABLED(CONFIG_TOUCAN_MASCOT_CAT)
#include "cat_images.h"
#define CAT_Y 76
#else
#include "seal_images.h"
#define CAT_Y 71
#endif

#define CAT_LEFT 12

void cat_step(struct status_state *state) {
    state->cat_mode = CAT_WALK;
    state->cat_frame++;
    if (state->cat_dir == CAT_DIR_RIGHT) {
        if (state->cat_x + CAT_STEP_PX >= CAT_X_MAX) {
            state->cat_x = CAT_X_MAX;
            state->cat_dir = CAT_DIR_LEFT;
        } else {
            state->cat_x += CAT_STEP_PX;
        }
    } else {
        if (state->cat_x <= CAT_STEP_PX) {
            state->cat_x = 0;
            state->cat_dir = CAT_DIR_RIGHT;
        } else {
            state->cat_x -= CAT_STEP_PX;
        }
    }
}

/* How high the cat is in each jump frame, in pixels. The battery arcs end above CAT_Y - 12. */
static const uint8_t cat_jump_height[CAT_JUMP_FRAMES] = {0, 5, 9, 11, 12, 11, 9, 5};

void cat_jump_step(struct status_state *state) {
    state->cat_jump = (state->cat_jump + 1) % CAT_JUMP_FRAMES;
}

void draw_cat_status(lv_obj_t *canvas, const struct status_state *state) {
    bool right = state->cat_dir == CAT_DIR_RIGHT;
    const lv_img_dsc_t *img;
#if IS_ENABLED(CONFIG_TOUCAN_MASCOT_CAT)
    if (state->cat_jump != 0) {
        img = right ? &cat_walk0_r : &cat_walk0_l;
    } else switch (state->cat_mode) {
    case CAT_WALK:
        if (state->cat_frame % 2 == 0) {
            img = right ? &cat_walk0_r : &cat_walk0_l;
        } else {
            img = right ? &cat_walk1_r : &cat_walk1_l;
        }
        break;
    case CAT_SLEEP:
        img = right ? &cat_sleep_r : &cat_sleep_l;
        break;
    default:
        img = right ? &cat_stand_r : &cat_stand_l;
        break;
    }
#else
    if (state->cat_jump != 0) {
        img = right ? &cat_sit_r : &cat_sit_l;
    } else switch (state->cat_mode) {
    case CAT_WALK:
        img = right ? cat_roll_r[state->cat_frame % CAT_ROLL_FRAMES]
                    : cat_roll_l[state->cat_frame % CAT_ROLL_FRAMES];
        break;
    case CAT_SLEEP:
        img = right ? &cat_sleep_r : &cat_sleep_l;
        break;
    default:
        img = right ? &cat_sit_r : &cat_sit_l;
        break;
    }
#endif

    lv_draw_img_dsc_t img_dsc;
    lv_draw_img_dsc_init(&img_dsc);
    lv_canvas_draw_img(canvas, CAT_LEFT + state->cat_x, CAT_Y - cat_jump_height[state->cat_jump], img,
                       &img_dsc);
}
