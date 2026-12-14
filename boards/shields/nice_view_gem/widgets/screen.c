#include <stdlib.h>

#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/input/input.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/events/wpm_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/battery.h>
#include <zmk/ble.h>
#include <zmk/display.h>
#include <zmk/display/widgets/battery_status.h>
#include <zmk/endpoints.h>
#include <zmk/keymap.h>
#include <zmk/usb.h>
#include <zmk/split/central.h>

#if defined(CONFIG_TOUCAN_STATUS_SCREEN) && CONFIG_TOUCAN_STATUS_SCREEN == 2
#include "battery_arc.h"
#include "battery_arc_peripheral.h"
#include "profile_arc.h"
#include "output_arc.h"
#include "cat.h"
#else
#include "battery.h"
#include "battery_peripheral.h"
#include "profile.h"
#include "output.h"
#endif

#if defined(CONFIG_TOUCAN_STATUS_SCREEN) && CONFIG_TOUCAN_STATUS_SCREEN == 1
#include "layer_logo.h"
#elif defined(CONFIG_TOUCAN_STATUS_SCREEN) && CONFIG_TOUCAN_STATUS_SCREEN == 2
#include "layer_arc.h"
#else
#include "layer.h"
#endif

#include "screen.h"
#include "sleep.h"

struct connection_status_state {
    bool connected;
};

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

/**
 * Draw buffers
 **/

static void draw_top(lv_obj_t *widget, lv_color_t cbuf[], const struct status_state *state) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 0);
    fill_background(canvas);

    if (is_sleep_screen_active()) {
        draw_sleep_screen(canvas);
        return;
    }

    // Draw widgets
    draw_output_status(canvas, state);
    #if defined(CONFIG_TOUCAN_STATUS_SCREEN) && CONFIG_TOUCAN_STATUS_SCREEN == 2
    draw_cat_status(canvas, state);
    #endif
    draw_layer_status(canvas, state);
    draw_profile_status(canvas, state);
    draw_battery_status(canvas, state);
    draw_battery_peripheral_status(canvas, state);
}

/**
 * Battery status
 **/
// L
static void set_battery_status(struct zmk_widget_screen *widget,
                               struct battery_status_state state) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    widget->state.charging = state.usb_present;
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */
    widget->state.battery = state.level;

    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void battery_status_update_cb(struct battery_status_state state) {
    struct zmk_widget_screen *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_battery_status(widget, state); }
}

static struct battery_status_state battery_status_get_state(const zmk_event_t *eh) {
    const struct zmk_battery_state_changed *ev = as_zmk_battery_state_changed(eh);

    return (struct battery_status_state){
        .level = (ev != NULL) ? ev->state_of_charge : zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .usb_present = zmk_usb_is_powered(),
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_battery_status, struct battery_status_state,
                            battery_status_update_cb, battery_status_get_state);

ZMK_SUBSCRIPTION(widget_battery_status, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_usb_conn_state_changed);
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */

// R
static void set_battery_peripheral_status(struct zmk_widget_screen *widget,
                               struct battery_peripheral_status_state state) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    widget->state.charging_p = state.usb_present;
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */

    uint8_t level;
    zmk_split_central_get_peripheral_battery_level(0, &level);

    widget->state.battery_p = level;
    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void battery_peripheral_status_update_cb(struct battery_peripheral_status_state state) {
    struct zmk_widget_screen *widget;

    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_battery_peripheral_status(widget, state); }
}

static struct battery_peripheral_status_state battery_peripheral_status_get_state(const zmk_event_t *eh) {
    const struct zmk_peripheral_battery_state_changed *ev = as_zmk_peripheral_battery_state_changed(eh);


    return (struct battery_peripheral_status_state){
        .level = ev->state_of_charge,
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .usb_present = zmk_usb_is_powered(),
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_battery_peripheral_status, struct battery_peripheral_status_state,
                            battery_peripheral_status_update_cb, battery_peripheral_status_get_state);

ZMK_SUBSCRIPTION(widget_battery_peripheral_status, zmk_peripheral_battery_state_changed);

/**
 * Layer status
 **/

static void set_layer_status(struct zmk_widget_screen *widget, struct layer_status_state state) {
    widget->state.layer_index = zmk_keymap_highest_layer_active();
    draw_top(widget->obj, widget->cbuf3, &widget->state);
}

static void layer_status_update_cb(struct layer_status_state state) {
    struct zmk_widget_screen *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_layer_status(widget, state); }
}

static struct layer_status_state layer_status_get_state(const zmk_event_t *eh) {
    uint8_t index = zmk_keymap_highest_layer_active();
    return (struct layer_status_state) {
        .index = index
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_layer_status, struct layer_status_state, layer_status_update_cb,
                            layer_status_get_state)

ZMK_SUBSCRIPTION(widget_layer_status, zmk_layer_state_changed);

/**
 * Output status
 **/

static void set_output_status(struct zmk_widget_screen *widget,
                              const struct output_status_state *state) {
    widget->state.selected_endpoint = state->selected_endpoint;
    widget->state.active_profile_index = state->active_profile_index;
    widget->state.active_profile_connected = state->active_profile_connected;
    widget->state.active_profile_bonded = state->active_profile_bonded;

    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void output_status_update_cb(struct output_status_state state) {
    struct zmk_widget_screen *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_output_status(widget, &state); }
}

static struct output_status_state output_status_get_state(const zmk_event_t *_eh) {
    return (struct output_status_state){
        .selected_endpoint = zmk_endpoints_selected(),
        .active_profile_index = zmk_ble_active_profile_index(),
        .active_profile_connected = zmk_ble_active_profile_is_connected(),
        .active_profile_bonded = !zmk_ble_active_profile_is_open(),
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_output_status, struct output_status_state,
                            output_status_update_cb, output_status_get_state)
ZMK_SUBSCRIPTION(widget_output_status, zmk_endpoint_changed);

#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_output_status, zmk_usb_conn_state_changed);
#endif
#if defined(CONFIG_ZMK_BLE)
ZMK_SUBSCRIPTION(widget_output_status, zmk_ble_active_profile_changed);
#endif

#if defined(CONFIG_TOUCAN_STATUS_SCREEN) && CONFIG_TOUCAN_STATUS_SCREEN == 2
/*
 * The seal's treats. The trackpad's movement reaches this half through trackpad_split, before the input
 * listener scales it, so the treats follow how far the finger moves whatever layer is active.
 */
#if !IS_ENABLED(CONFIG_TOUCAN_MASCOT_CAT)
// Digests what the seal has eaten up to now, gives it treats, and redraws it if its size changed
static void seal_feed_all(uint32_t treats) {
    uint8_t level = seal_eat(treats, k_uptime_get());
    struct zmk_widget_screen *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        if (seal_set_level(&widget->state, level)) {
            draw_top(widget->obj, widget->cbuf, &widget->state);
        }
    }
}
#else
static void seal_feed_all(uint32_t treats) {}
#endif

#if !IS_ENABLED(CONFIG_TOUCAN_MASCOT_CAT) && IS_ENABLED(CONFIG_ZMK_INPUT_SPLIT) &&                   \
    DT_NODE_HAS_STATUS(DT_NODELABEL(trackpad_split), okay)
// Trackpad counts moved and not yet turned into treats
static atomic_t seal_moved;

static void seal_treat_work_cb(struct k_work *work) {
    atomic_val_t treats = atomic_get(&seal_moved) / SEAL_TREAT_MOVE;
    atomic_sub(&seal_moved, treats * SEAL_TREAT_MOVE);
    seal_feed_all(treats);
}
static K_WORK_DEFINE(seal_treat_work, seal_treat_work_cb);

// Uptime in ms (k_uptime_get_32) when the finger last moved on the trackpad
static atomic_t seal_moved_ms;

// Makes the sitting seal chew while the finger moves, and sit still again once it stops.
// A rolling or sleeping seal is left as it is. The work runs again only while the finger moves.
static void seal_chew_work_cb(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(seal_chew_work, seal_chew_work_cb);

static void seal_chew_work_cb(struct k_work *work) {
    bool chewing = k_uptime_get_32() - (uint32_t)atomic_get(&seal_moved_ms) < SEAL_CHEW_MS;
    struct zmk_widget_screen *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        struct status_state *state = &widget->state;
        if (chewing && (state->cat_mode == CAT_SIT || state->cat_mode == CAT_EAT)) {
            state->cat_mode = CAT_EAT;
            state->seal_chew++;
            draw_top(widget->obj, widget->cbuf, state);
        } else if (!chewing && state->cat_mode == CAT_EAT) {
            state->cat_mode = CAT_SIT;
            draw_top(widget->obj, widget->cbuf, state);
        }
    }
    if (chewing) {
        k_work_reschedule_for_queue(zmk_display_work_q(), &seal_chew_work,
                                    K_MSEC(SEAL_CHEW_FRAME_MS));
    }
}

// Runs on the input thread for every trackpad event, so it only adds up the movement
static void seal_trackpad_cb(struct input_event *evt) {
    if (evt->type != INPUT_EV_REL || (evt->code != INPUT_REL_X && evt->code != INPUT_REL_Y)) {
        return;
    }
    atomic_set(&seal_moved_ms, k_uptime_get_32());
    // Does nothing while the next chewing frame is already scheduled
    k_work_schedule_for_queue(zmk_display_work_q(), &seal_chew_work, K_NO_WAIT);
    atomic_val_t moved = abs(evt->value);
    if (atomic_add(&seal_moved, moved) + moved >= SEAL_TREAT_MOVE) {
        k_work_submit_to_queue(zmk_display_work_q(), &seal_treat_work);
    }
}
INPUT_CALLBACK_DEFINE(DEVICE_DT_GET(DT_NODELABEL(trackpad_split)), seal_trackpad_cb);
#endif

/**
 * Cat mode changes that do not come from a key press. They run on the display work queue.
 **/

static void set_cat_mode_all(uint8_t from, uint8_t to) {
    struct zmk_widget_screen *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        if (widget->state.cat_mode == from) {
            widget->state.cat_mode = to;
            draw_top(widget->obj, widget->cbuf, &widget->state);
        }
    }
}

// No key for CAT_STOP_MS: the walking cat sits down
static void cat_stop_work_cb(struct k_work *work) { set_cat_mode_all(CAT_WALK, CAT_SIT); }
static K_WORK_DELAYABLE_DEFINE(cat_stop_work, cat_stop_work_cb);

// The keyboard went idle (CONFIG_ZMK_IDLE_TIMEOUT): the sitting cat falls asleep
static void cat_sleep_work_cb(struct k_work *work) {
    seal_feed_all(0);
    set_cat_mode_all(CAT_SIT, CAT_SLEEP);
}
static K_WORK_DEFINE(cat_sleep_work, cat_sleep_work_cb);

// Active again without a key press (e.g. the trackpad): the cat wakes up and sits
static void cat_wake_work_cb(struct k_work *work) {
    seal_feed_all(0);
    set_cat_mode_all(CAT_SLEEP, CAT_SIT);
}
static K_WORK_DEFINE(cat_wake_work, cat_wake_work_cb);

// Moves the jumping cat to the next frame until it lands
static void cat_jump_work_cb(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(cat_jump_work, cat_jump_work_cb);

static void cat_jump_work_cb(struct k_work *work) {
    struct zmk_widget_screen *widget;
    bool jumping = false;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        cat_jump_step(&widget->state);
        jumping |= widget->state.cat_jump != 0;
        draw_top(widget->obj, widget->cbuf, &widget->state);
    }
    if (jumping) {
        k_work_reschedule_for_queue(zmk_display_work_q(), &cat_jump_work,
                                    K_MSEC(CAT_JUMP_FRAME_MS));
    }
}

static bool cat_is_jumping(void) {
    struct zmk_widget_screen *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        if (widget->state.cat_jump != 0) {
            return true;
        }
    }
    return false;
}
#endif

/**
 * Activity state handling for sleep screen
 **/

static void force_redraw_all_widgets(void) {
    struct zmk_widget_screen *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        draw_top(widget->obj, widget->cbuf, &widget->state);
    }
}

static int display_activity_event_handler(const zmk_event_t *eh) {
    struct zmk_activity_state_changed *ev = as_zmk_activity_state_changed(eh);
    if (ev == NULL) {
        return -ENOTSUP;
    }

    switch (ev->state) {
    case ZMK_ACTIVITY_ACTIVE:
        set_sleep_screen_active(false);
#if defined(CONFIG_TOUCAN_STATUS_SCREEN) && CONFIG_TOUCAN_STATUS_SCREEN == 2
        k_work_submit_to_queue(zmk_display_work_q(), &cat_wake_work);
#endif
        // No need to force a redraw, it will happen automatically if really coming back from sleep (ACTIVE also comes after IDLE)
        //force_redraw_all_widgets();
        break;
    case ZMK_ACTIVITY_SLEEP:
        set_sleep_screen_active(true);
        force_redraw_all_widgets();
        // Force LVGL to process pending updates and flush to display hardware
        // before the CPU enters deep sleep
        lv_task_handler();
        lv_refr_now(NULL);
        break;
    case ZMK_ACTIVITY_IDLE:
#if defined(CONFIG_TOUCAN_STATUS_SCREEN) && CONFIG_TOUCAN_STATUS_SCREEN == 2
        k_work_submit_to_queue(zmk_display_work_q(), &cat_sleep_work);
#endif
        break;
    default:
        break;
    }
    return 0;
}

ZMK_LISTENER(nice_view_gem_display, display_activity_event_handler);
ZMK_SUBSCRIPTION(nice_view_gem_display, zmk_activity_state_changed);

#if defined(CONFIG_TOUCAN_STATUS_SCREEN) && CONFIG_TOUCAN_STATUS_SCREEN == 2
/**
 * Cat: walks while keys are pressed (on either half)
 */
static void set_cat_status(struct zmk_widget_screen *widget, struct cat_status_state state) {
    if (!state.pressed) {
        return;
    }
    cat_step(&widget->state);
    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void cat_status_update_cb(struct cat_status_state state) {
    if (state.pressed) {
        seal_feed_all(0);
    }
    struct zmk_widget_screen *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
        set_cat_status(widget, state);
    }
    if (state.pressed) {
        k_work_reschedule_for_queue(zmk_display_work_q(), &cat_stop_work, K_MSEC(CAT_STOP_MS));
    }
    if (state.chord && !cat_is_jumping()) {
        k_work_reschedule_for_queue(zmk_display_work_q(), &cat_jump_work, K_NO_WAIT);
    }
}

// ZMK's combo.c sets this when a combo fires. A combo swallows its key presses, so the cat
// never sees them as position events; a key code that comes with a new combo time is a combo.
extern int64_t last_combo_timestamp;

// Runs in the event's context, so the held keys are tracked here and not on the display queue
static struct cat_status_state cat_status_get_state(const zmk_event_t *eh) {
    static uint64_t held;
    static int64_t last_press;
    static int64_t seen_combo = INT32_MIN;
    struct cat_status_state state = {.pressed = false, .chord = false};

    const struct zmk_keycode_state_changed *kc = as_zmk_keycode_state_changed(eh);
    if (kc != NULL) {
        if (kc->state && last_combo_timestamp != seen_combo) {
            seen_combo = last_combo_timestamp;
            state.pressed = true;
            state.chord = true;
        }
        return state;
    }

    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(eh);
    if (ev == NULL || ev->position >= 64) {
        return state;
    }
    uint64_t bit = BIT64(ev->position);
    if (!ev->state) {
        held &= ~bit;
        return state;
    }
    // A chord: another key is still held, and it went down just before this one
    state.pressed = true;
    state.chord = (held & ~bit) != 0 && ev->timestamp - last_press <= CAT_CHORD_MS;
    held |= bit;
    last_press = ev->timestamp;
    return state;
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_cat_status, struct cat_status_state,
                            cat_status_update_cb, cat_status_get_state);
ZMK_SUBSCRIPTION(widget_cat_status, zmk_position_state_changed);
ZMK_SUBSCRIPTION(widget_cat_status, zmk_keycode_state_changed);
#endif

/**
 * Initialization
 **/

int zmk_widget_screen_init(struct zmk_widget_screen *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_set_size(widget->obj, SCREEN_WIDTH, SCREEN_HEIGHT);

    lv_obj_t *top = lv_canvas_create(widget->obj);
    lv_obj_align(top, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_canvas_set_buffer(top, widget->cbuf, SCREEN_WIDTH, SCREEN_HEIGHT, LV_IMG_CF_TRUE_COLOR);

    sys_slist_append(&widgets, &widget->node);
    widget_battery_status_init();
    widget_battery_peripheral_status_init();
    widget_layer_status_init();
    widget_output_status_init();

    #if defined(CONFIG_TOUCAN_STATUS_SCREEN) && CONFIG_TOUCAN_STATUS_SCREEN == 2
    widget_cat_status_init();
    #endif

    return 0;
}

lv_obj_t *zmk_widget_screen_obj(struct zmk_widget_screen *widget) { return widget->obj; }

