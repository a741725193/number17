/* Let ZMK own both the controller and its advertising state. The small
 * ble.c patch only changes the desired state while the timer is expired. */
#include <zephyr/kernel.h>
#include <zmk/ble.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/sensor_event.h>
#include "preferences.h"

int update_advertising(void); /* provided by the pinned DYA ZMK ble.c */
static atomic_t paused;

bool number17_adv_paused(void) {
    return atomic_get(&paused) != 0;
}

static void expire(struct k_work *work) {
    if (!zmk_ble_active_profile_is_connected()) {
        atomic_set(&paused, 1);
        if (update_advertising() < 0) {
            atomic_clear(&paused);
        }
        number17_redraw();
    }
}
static K_WORK_DELAYABLE_DEFINE(timeout, expire);

static void resume_adv(struct k_work *work) {
    update_advertising();
    number17_redraw();
}
static K_WORK_DEFINE(resume_work, resume_adv);

static int activity(const zmk_event_t *eh) {
    /* Both disconnects and profile changes emit ble_active_profile_changed.
     * Keep normal typing cheap and avoid calling Bluetooth from input callbacks. */
    k_work_reschedule(&timeout, K_MINUTES(10));
    if (atomic_cas(&paused, 1, 0)) {
        k_work_submit(&resume_work);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(number17_adv, activity);
ZMK_SUBSCRIPTION(number17_adv, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(number17_adv, zmk_position_state_changed);
ZMK_SUBSCRIPTION(number17_adv, zmk_sensor_event);

static int start_timeout(void) {
    k_work_reschedule(&timeout, K_MINUTES(10));
    return 0;
}

SYS_INIT(start_timeout, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
