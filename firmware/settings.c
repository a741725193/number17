#define DT_DRV_COMPAT number17_cycle

#include <zephyr/kernel.h>
#include <zephyr/settings/settings.h>
#include <drivers/behavior.h>
#include <zmk/activity.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <cormoran/zmk/custom_settings.h>
#include "preferences.h"

#define DEFAULT_DEBOUNCE_MS DT_PROP(DT_NODELABEL(kscan0), debounce_press_ms)
BUILD_ASSERT(DEFAULT_DEBOUNCE_MS == DT_PROP(DT_NODELABEL(kscan0), debounce_release_ms));
/* Register under the Settings RPC identifier already listed by DYA Studio.
 * The scan loop reads a single atomic byte and never calls the registry. */
ZMK_CUSTOM_SETTING_DEFINE_WITH_CONSTRAINTS(
    number17_debounce_setting, "zmk__settings", "debounce_ms",
    ZMK_CUSTOM_SETTING_VALUE_TYPE_INT32, ZMK_CUSTOM_SETTING_VALUE_INT32(DEFAULT_DEBOUNCE_MS),
    ZMK_CUSTOM_SETTING_CONFIDENTIALITY_RPC_PUBLIC, ZMK_CUSTOM_SETTING_PERMISSION_SECURE,
    ZMK_CUSTOM_SETTING_PERMISSION_SECURE, ZMK_CUSTOM_SETTING_RANGE_INT32(1, 25));

static atomic_t debounce_ms = ATOMIC_INIT(DEFAULT_DEBOUNCE_MS);
static atomic_t pending_fn_value;
static uint8_t legacy_ms;

uint8_t number17_debounce_ms(void) {
    return atomic_get(&debounce_ms);
}

static int load_debounce(const char *name, size_t len, settings_read_cb read_cb, void *arg) {
    if (strcmp(name, "debounce") != 0) {
        return -ENOENT;
    }
    uint8_t value;
    if (len == sizeof(value) && read_cb(arg, &value, sizeof(value)) == sizeof(value) &&
        value >= 1 && value <= 25) {
        legacy_ms = value;
    }
    return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(number17, "number17", NULL, load_debounce, NULL, NULL);

static void save_debounce(struct k_work *work) {
    /* Only the physical shortcut auto-saves. A later Studio edit, discard
     * or reset must not be committed by a pending Fn timer. */
    int32_t current;
    int pending = atomic_set(&pending_fn_value, 0);
    if (pending && !zmk_custom_setting_get_int32(&number17_debounce_setting, &current) &&
        current == pending) {
        zmk_custom_setting_save(&number17_debounce_setting);
    }
}

static K_WORK_DELAYABLE_DEFINE(save_work, save_debounce);

static int on_debounce_change(const zmk_event_t *eh) {
    const struct zmk_custom_setting *setting = &number17_debounce_setting;
    const struct zmk_custom_setting_changed *ev = as_zmk_custom_setting_changed(eh);
    if (as_zmk_custom_settings_initialized(eh)) {
        /* Zephyr has loaded both namespaces by the time the commit event runs.
         * Only retire the old record after preserving the effective value. */
        if (legacy_ms && (!zmk_custom_setting_matches_default(setting) ||
            !zmk_custom_setting_set_int32(setting, legacy_ms, ZMK_CUSTOM_SETTING_WRITE_MODE_PERSIST))) {
            settings_delete("number17/debounce");
        }
    } else if (!ev || ev->setting != setting) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    atomic_set(&pending_fn_value, 0);
    int32_t value;
    if (!zmk_custom_setting_get_int32(setting, &value) && value >= 1 && value <= 25) {
        atomic_set(&debounce_ms, value);
        number17_redraw();
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(number17_debounce_events, on_debounce_change);
ZMK_SUBSCRIPTION(number17_debounce_events, zmk_custom_settings_initialized);
ZMK_SUBSCRIPTION(number17_debounce_events, zmk_custom_setting_changed);

static int press(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    enum preference pref = *(const enum preference *)dev->config;
    switch (pref) {
    case PREF_DEBOUNCE: {
        uint8_t next = next_debounce(number17_debounce_ms());
        if (!zmk_custom_setting_set_int32(&number17_debounce_setting, next,
                                          ZMK_CUSTOM_SETTING_WRITE_MODE_MEMORY)) {
            atomic_set(&pending_fn_value, next);
            k_work_reschedule(&save_work, K_MSEC(CONFIG_ZMK_SETTINGS_SAVE_DEBOUNCE));
        }
        break;
    }
    case PREF_SLEEP:
        zmk_activity_set_sleep_ms(next_sleep(zmk_activity_get_sleep_ms()));
        break;
    case PREF_OLED:
        zmk_activity_set_idle_ms(next_oled(zmk_activity_get_idle_ms()));
        break;
    }
    number17_highlight(pref);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int release(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api api = {
    .binding_pressed = press,
    .binding_released = release,
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
};

#define CYCLE_INSTANCE(n)                                                                         \
    static const enum preference pref_##n = DT_INST_ENUM_IDX(n, setting);                         \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, &pref_##n, POST_KERNEL,                           \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &api);

DT_INST_FOREACH_STATUS_OKAY(CYCLE_INSTANCE)
