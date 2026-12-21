/* Negotiate on the active, paired BLE link. Never retain a connection
 * pointer across the delay or apply a previous profile's retry to a new one. */
#include <zephyr/kernel.h>
#include <zephyr/bluetooth/conn.h>
#include <zmk/ble.h>
#include <zmk/events/ble_active_profile_changed.h>
#include "link.h"
#include "number17_radio.h"
#include "preferences.h"

static atomic_t generation;
static atomic_t result;
static unsigned step;
static bool studio, initial;

int number17_link_result(void) {
    return atomic_get(&result);
}

static void negotiate(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(link_work, negotiate);

static void negotiate(struct k_work *work) {
    const atomic_val_t token = atomic_get(&generation);
    struct bt_conn *conn = zmk_ble_active_profile_conn();
    if (!conn) {
        return;
    }
    struct bt_conn_info info;
    if (bt_conn_get_info(conn, &info) || info.state != BT_CONN_STATE_CONNECTED ||
        info.role != BT_CONN_ROLE_PERIPHERAL || token != atomic_get(&generation)) {
        bt_conn_unref(conn);
        return;
    }

    const uint16_t target = studio ? CONFIG_ZMK_STUDIO_TRANSPORT_BLE_PREF_LATENCY
                                   : CONFIG_BT_PERIPHERAL_PREF_LATENCY;
    const struct number17_request request =
        number17_next_request(step, info.le.interval, info.le.latency, target, initial);
    if (!request.interval) {
        bt_conn_unref(conn);
        number17_redraw();
        return;
    }

    const struct bt_le_conn_param params = {
        .interval_min = request.interval,
        .interval_max = request.interval,
        .latency = request.latency,
        .timeout = CONFIG_BT_PERIPHERAL_PREF_TIMEOUT,
    };
    int rc = bt_conn_le_param_update(conn, &params);
    bt_conn_unref(conn);
    if (token != atomic_get(&generation)) {
        return;
    }

    /* A zero return only means the stack accepted the request locally. */
    step++;
    atomic_set(&result, rc < 0 ? rc : (int)step);
    number17_redraw();
    if (step < NUMBER17_LINK_ATTEMPTS) {
        k_work_reschedule(&link_work, K_SECONDS(5));
    }
}

/* Both the activity tick and profile restart run on the system workqueue.
 * Reset the retry budget only when the profile or live session changes. */
static void begin_requests(bool editing, bool new_profile) {
    studio = editing;
    initial = new_profile && !editing;
    k_work_cancel_delayable(&link_work);
    step = 0;
    atomic_set(&result, 0);
    if (zmk_ble_active_profile_is_connected()) {
        k_work_reschedule(&link_work, initial ? K_MSEC(5100) : K_NO_WAIT);
    }
    number17_redraw();
}

void number17_link_set_studio(bool editing) {
    if (studio != editing) {
        begin_requests(editing, false);
    }
}

static void restart(struct k_work *work) {
    begin_requests(number17_studio_connected(), true);
}
static K_WORK_DEFINE(restart_work, restart);

static int profile_event(const zmk_event_t *eh) {
    atomic_inc(&generation);
    k_work_submit(&restart_work);
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(number17_link, profile_event);
ZMK_SUBSCRIPTION(number17_link, zmk_ble_active_profile_changed);

static void updated(struct bt_conn *conn, uint16_t interval, uint16_t latency, uint16_t timeout) {
    /* A request from the previous mode may complete after a mode change.
     * Recheck without postponing a pending retry or resetting its budget. */
    k_work_schedule(&link_work, K_SECONDS(5));
    number17_redraw();
}
BT_CONN_CB_DEFINE(number17_link_events) = {
    .le_param_updated = updated,
};
