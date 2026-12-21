#include <zephyr/kernel.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/sensor_event.h>
#include <zmk/keymap.h>
#include <zmk/sensors.h>
#include <zmk/studio/core.h>
#include "studio_hold.h"

/* Keep the runtime encoder reply arrays in scripts/build_studio.py in bounds. */
BUILD_ASSERT(ZMK_KEYMAP_SENSORS_LEN == 1 && ZMK_KEYMAP_LAYERS_LEN == 4);

/* Observe the native Fn binding without delaying layer activation or releases.
 * Physical matrix events and the timer run on the system workqueue. */
static struct number17_hold hold;

static void unlock_after_hold(struct k_work *work) {
    if (number17_hold_ready(&hold, zmk_keymap_layer_active(1))) {
        zmk_studio_core_unlock();
    }
}
static K_WORK_DELAYABLE_DEFINE(unlock_timer, unlock_after_hold);

static int observe_input(const zmk_event_t *eh) {
    bool armed = hold.armed;
    const struct zmk_position_state_changed *key = as_zmk_position_state_changed(eh);
    if (key && key->source == ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL) {
        number17_hold_key(&hold, key->position, key->state);
    } else if (as_zmk_sensor_event(eh)) {
        hold.armed = false;
    }
    if (!armed && hold.armed) {
        k_work_reschedule(&unlock_timer, K_MSEC(FN_HOLD_MS));
    } else if (armed && !hold.armed) {
        k_work_cancel_delayable(&unlock_timer);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(number17_fn_hold, observe_input);
ZMK_SUBSCRIPTION(number17_fn_hold, zmk_position_state_changed);
ZMK_SUBSCRIPTION(number17_fn_hold, zmk_sensor_event);
