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
 * Moving a finger on the trackpad feeds the seal treats. The more treats it holds, the bigger the pictures it is drawn
 * with (assets/seal/fat1/, fat2/, ...), and they stay on the same ground line. It slowly digests them again.
 * Its weight is worked out only when something already wakes the display (a treat, a key press, an activity change),
 * so no timer runs for it. While the finger moves, the sitting seal chews, opening and closing its mouth.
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

/* The highest cat_x at which the character still fits on its track. */
static uint8_t cat_x_max(const struct status_state *state) {
#if IS_ENABLED(CONFIG_TOUCAN_MASCOT_CAT)
    return CAT_X_SPAN - CAT_W;
#else
    return CAT_X_SPAN - seal_levels[state->seal_level].w;
#endif
}

void cat_step(struct status_state *state) {
    uint8_t x_max = cat_x_max(state);
    state->cat_mode = CAT_WALK;
    state->cat_frame++;
    if (state->cat_dir == CAT_DIR_RIGHT) {
        if (state->cat_x + CAT_STEP_PX >= x_max) {
            state->cat_x = x_max;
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
    const lv_img_dsc_t *img;
#if IS_ENABLED(CONFIG_TOUCAN_MASCOT_CAT)
    bool right = state->cat_dir == CAT_DIR_RIGHT;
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
    int y = CAT_Y;
    int lift = cat_jump_height[state->cat_jump];
#else
    const struct seal_pictures *pics = &seal_levels[state->seal_level];
    uint8_t dir = state->cat_dir;
    if (state->cat_jump != 0) {
        img = pics->sit[dir];
    } else switch (state->cat_mode) {
    case CAT_WALK:
        img = pics->roll[dir][state->cat_frame % CAT_ROLL_FRAMES];
        break;
    case CAT_SLEEP:
        img = pics->sleep[dir];
        break;
    case CAT_EAT:
        img = state->seal_chew % 2 ? pics->eat[dir] : pics->sit[dir];
        break;
    default:
        img = pics->sit[dir];
        break;
    }
    // A bigger seal grows upwards from the same ground line, and may cover the battery arcs
    int y = CAT_Y + CAT_H - pics->h;
    int lift = cat_jump_height[state->cat_jump];
#endif

    lv_draw_img_dsc_t img_dsc;
    lv_draw_img_dsc_init(&img_dsc);
    lv_canvas_draw_img(canvas, CAT_LEFT + state->cat_x, y - lift, img, &img_dsc);
}

#if !IS_ENABLED(CONFIG_TOUCAN_MASCOT_CAT)
static uint16_t seal_treats;
static int64_t seal_digested_ms;

uint8_t seal_eat(uint32_t treats, int64_t now_ms) {
    // Digest before eating, so that the time spent with nothing to digest does not count
    int64_t digested = (now_ms - seal_digested_ms) / SEAL_DIGEST_MS;
    if (digested >= seal_treats) {
        seal_treats = 0;
        seal_digested_ms = now_ms;
    } else {
        seal_treats -= digested;
        seal_digested_ms += digested * SEAL_DIGEST_MS;
    }
    seal_treats = MIN(seal_treats + treats, SEAL_LEVEL_TREATS * SEAL_LEVELS);
    return MIN(seal_treats / SEAL_LEVEL_TREATS, SEAL_LEVELS - 1);
}

bool seal_set_level(struct status_state *state, uint8_t level) {
    if (state->seal_level == level) {
        return false;
    }
    state->seal_level = level;
    state->cat_x = MIN(state->cat_x, cat_x_max(state));
    return true;
}
#endif
