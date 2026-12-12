#include <zephyr/kernel.h>

#include "cat.h"

/*
 * A round seal that lives where the WPM chart used to be.
 * It rolls forward, face first, while keys are pressed: each key press turns it an eighth of a turn,
 * so that partway through the turn its face is on the ground.
 * It turns around at either edge, sits upright when typing stops,
 * and closes its eye when the keyboard is idle. It jumps when two keys are pressed together or a combo fires.
 * The blue body is drawn with sparse dots and the cream belly is left blank.
 * Every picture sits in a 39x39 box, touching its bottom edge, so that the rolling frames share one ground line.
 * The pictures are drawn as text in assets/seal/ and turned into seal_images.h by scripts/seal_images.py.
 */
#include "seal_images.h"

#define CAT_LEFT 12
#define CAT_Y 71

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
    if (state->cat_jump != 0) {
        img = right ? cat_roll_r[0] : cat_roll_l[0];
    } else switch (state->cat_mode) {
    case CAT_WALK:
        img = right ? cat_roll_r[state->cat_frame % CAT_ROLL_FRAMES]
                    : cat_roll_l[state->cat_frame % CAT_ROLL_FRAMES];
        break;
    case CAT_SLEEP:
        img = right ? &cat_sleep_r : &cat_sleep_l;
        break;
    default:
        img = right ? cat_roll_r[0] : cat_roll_l[0];
        break;
    }

    lv_draw_img_dsc_t img_dsc;
    lv_draw_img_dsc_init(&img_dsc);
    lv_canvas_draw_img(canvas, CAT_LEFT + state->cat_x, CAT_Y - cat_jump_height[state->cat_jump], img,
                       &img_dsc);
}
