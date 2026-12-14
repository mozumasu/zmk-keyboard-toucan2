#pragma once

#include <lvgl.h>
#include "util.h"

/* What the cat is doing. CAT_SIT (standing still) is 0 so that a zeroed state starts there. */
#define CAT_SIT 0
#define CAT_WALK 1
#define CAT_SLEEP 2
/* The seal chews while a finger moves on the trackpad. */
#define CAT_EAT 3

/* Which way the cat faces. CAT_DIR_RIGHT is 0 so that a zeroed state starts facing right. */
#define CAT_DIR_RIGHT 0
#define CAT_DIR_LEFT 1

/* The cat walks CAT_STEP_PX per key press and turns around at either edge of a CAT_X_SPAN wide track. */
#define CAT_STEP_PX 3
#define CAT_X_SPAN 120

/* The cat stops walking when no key is pressed for this long. */
#define CAT_STOP_MS 700

/*
 * Two keys pressed within CAT_CHORD_MS of each other, or a combo, make the cat jump.
 * cat_jump counts the jump frames (0: on the ground), one every CAT_JUMP_FRAME_MS.
 */
#define CAT_CHORD_MS 40
#define CAT_JUMP_FRAME_MS 40
#define CAT_JUMP_FRAMES 8

/*
 * The seal eats a treat for every SEAL_TREAT_MOVE trackpad counts the finger moves (X and Y added up)
 * and digests one every SEAL_DIGEST_MS. Every SEAL_LEVEL_TREATS treats make it one level fatter:
 * fat1/ from SEAL_LEVEL_TREATS treats, fat2/ from twice as many, and so on up to the fattest pictures.
 * It eats at most SEAL_LEVEL_TREATS treats more than the fattest level needs.
 */
#define SEAL_TREAT_MOVE 1500
#define SEAL_DIGEST_MS 30000
#define SEAL_LEVEL_TREATS 20

/*
 * While a finger moves on the trackpad, the seal chews: it switches between its sitting picture and
 * the one with the mouth closed every SEAL_CHEW_FRAME_MS, until the finger has not moved for SEAL_CHEW_MS.
 */
#define SEAL_CHEW_FRAME_MS 250
#define SEAL_CHEW_MS 500

struct cat_status_state {
    bool pressed;
    bool chord;
};

void cat_step(struct status_state *state);
void cat_jump_step(struct status_state *state);
void draw_cat_status(lv_obj_t *canvas, const struct status_state *state);

#if !IS_ENABLED(CONFIG_TOUCAN_MASCOT_CAT)
/* Gives the seal treats (0 to only digest) at uptime now_ms, and returns its fatness level. */
uint8_t seal_eat(uint32_t treats, int64_t now_ms);
/* Shows the seal at the given fatness level. Returns false if it was already at that level. */
bool seal_set_level(struct status_state *state, uint8_t level);
#endif
