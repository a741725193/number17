/* Negotiate on the active, paired BLE link. Never retain a connection
 * pointer across the delay or apply a previous profile's retry to a new one. */
#include <zephyr/kernel.h>
#include <zephyr/settings/settings.h>
#include <zephyr/bluetooth/conn.h>
#include <zmk/ble.h>
#include <zmk/events/ble_active_profile_changed.h>
#include "link.h"
#include "number17_radio.h"
#include "preferences.h"

static atomic_t generation;
static atomic_t result;
static struct number17_plan plan;
static bool studio;

/* Each settings key belongs to one profile and one bonded identity.
 * P15 is global, so only store the successful normal-mode interval. */
struct link_memory {
    bt_addr_le_t peer;
    uint8_t interval;
};
static struct link_memory history[ZMK_BLE_PROFILE_COUNT];
BUILD_ASSERT(ZMK_BLE_PROFILE_COUNT == 3);
static const char *const keys[] = {"n17link/0", "n17link/1", "n17link/2"};

static int load_history(const char *name, size_t len, settings_read_cb read_cb, void *arg) {
    if (!name || name[0] < '0' || name[0] > '2' || name[1]) {
        return -ENOENT;
    }
    struct link_memory item;
    if (len == sizeof(item) && read_cb(arg, &item, len) == sizeof(item) &&
        number17_known_interval(item.interval)) {
        history[name[0] - '0'] = item;
    }
    return 0;
}
SETTINGS_STATIC_HANDLER_DEFINE(number17_link_memory, "n17link", NULL, load_history, NULL, NULL);

static void forget_changed_peers(void) {
    for (int i = 0; i < ZMK_BLE_PROFILE_COUNT; i++) {
        if (history[i].interval && bt_addr_le_cmp(&history[i].peer, zmk_ble_profile_address(i))) {
            history[i].interval = 0;
            settings_delete(keys[i]);
        }
    }
}

static void remember(int index, const bt_addr_le_t *peer, uint16_t interval) {
    if (!number17_known_interval(interval) ||
        (history[index].interval == interval && !bt_addr_le_cmp(&history[index].peer, peer))) {
        return;
    }
    struct link_memory item = {.peer = *peer, .interval = interval};
    if (!settings_save_one(keys[index], &item, sizeof(item))) {
        history[index] = item;
    }
}

int number17_link_result(void) {
    return atomic_get(&result);
}

static void negotiate(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(link_work, negotiate);

static void negotiate(struct k_work *work) {
    const atomic_val_t token = atomic_get(&generation);
    int index = zmk_ble_active_profile_index();
    if (index < 0 || index >= ZMK_BLE_PROFILE_COUNT || zmk_ble_profile_is_open(index)) {
        return;
    }
    struct bt_conn *conn = zmk_ble_active_profile_conn();
    if (!conn) {
        return;
    }
    struct bt_conn_info info;
    if (bt_conn_get_info(conn, &info) || info.state != BT_CONN_STATE_CONNECTED ||
        info.role != BT_CONN_ROLE_PERIPHERAL || !info.le.dst ||
        bt_addr_le_cmp(info.le.dst, zmk_ble_profile_address(index)) ||
        token != atomic_get(&generation)) {
        bt_conn_unref(conn);
        return;
    }

    const uint16_t target = studio ? CONFIG_ZMK_STUDIO_TRANSPORT_BLE_PREF_LATENCY
                                   : CONFIG_BT_PERIPHERAL_PREF_LATENCY;
    if (!plan.attempts && !bt_addr_le_cmp(info.le.dst, &history[index].peer)) {
        plan.preferred = history[index].interval;
    }
    uint16_t request = number17_next_request(&plan, info.le.interval, info.le.latency, target);
    /* Keep the 6 s supervision timeout valid even on a slow host-selected link. */
    if (!request || request * (target + 1U) >= CONFIG_BT_PERIPHERAL_PREF_TIMEOUT * 4U) {
        bt_addr_le_t peer = *info.le.dst;
        uint16_t interval = info.le.interval;
        bt_conn_unref(conn);
        if (!plan.keep_interval && info.le.latency == target && token == atomic_get(&generation)) {
            remember(index, &peer, interval);
        }
        number17_redraw();
        return;
    }

    const struct bt_le_conn_param params = {
        .interval_min = request,
        .interval_max = request,
        .latency = target,
        .timeout = CONFIG_BT_PERIPHERAL_PREF_TIMEOUT,
    };
    int rc = bt_conn_le_param_update(conn, &params);
    bt_conn_unref(conn);
    if (token != atomic_get(&generation)) {
        return;
    }

    /* A zero return only means the stack accepted the request locally. */
    plan.last = request;
    plan.attempts++;
    atomic_set(&result, rc < 0 ? rc : (int)plan.attempts);
    number17_redraw();
    /* Also check the final response before deciding whether to persist it. */
    k_work_reschedule(&link_work, K_SECONDS(5));
}

/* Both the activity tick and profile restart run on the system workqueue.
 * Reset the retry budget only when the profile or live session changes. */
static void begin_requests(bool editing, bool new_profile) {
    studio = editing;
    plan = (struct number17_plan){.keep_interval = !new_profile || editing};
    k_work_cancel_delayable(&link_work);
    atomic_set(&result, 0);
    if (zmk_ble_active_profile_is_connected()) {
        k_work_reschedule(&link_work, new_profile ? K_MSEC(5100) : K_NO_WAIT);
    }
    number17_redraw();
}

void number17_link_set_studio(bool editing) {
    if (studio != editing) {
        begin_requests(editing, false);
    }
}

static void restart(struct k_work *work) {
    forget_changed_peers();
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
