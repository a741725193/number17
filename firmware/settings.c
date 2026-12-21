#define DT_DRV_COMPAT number17_cycle

#include <zephyr/kernel.h>
#include <zephyr/settings/settings.h>
#include <drivers/behavior.h>
#include <zmk/activity.h>
#include <zmk/behavior.h>
#include <zmk/debounce.h>
#include "preferences.h"

static atomic_t debounce_ms = ATOMIC_INIT(8);

uint8_t number17_debounce_ms(void) {
    return atomic_get(&debounce_ms);
}

/* The only ZMK debouncer on this board is the GPIO matrix. Keep ZMK's
 * integrator and scan timing. Substitute both thresholds for each sample. */
void __real_zmk_debounce_update(struct zmk_debounce_state *, bool, int,
                                const struct zmk_debounce_config *);

void __wrap_zmk_debounce_update(struct zmk_debounce_state *state, bool active, int elapsed_ms,
                                const struct zmk_debounce_config *defaults) {
    const uint8_t ms = number17_debounce_ms();
    const struct zmk_debounce_config config = {
        .debounce_press_ms = ms,
        .debounce_release_ms = ms,
    };
    __real_zmk_debounce_update(state, active, elapsed_ms, &config);
}

static int load_debounce(const char *name, size_t len, settings_read_cb read_cb, void *arg) {
    if (strcmp(name, "debounce") != 0) {
        return -ENOENT;
    }
    uint8_t value;
    if (len == sizeof(value) && read_cb(arg, &value, sizeof(value)) == sizeof(value) &&
        value >= 1 && value <= 25) {
        atomic_set(&debounce_ms, value);
    }
    return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(number17, "number17", NULL, load_debounce, NULL, NULL);

static void save_debounce(struct k_work *work) {
    uint8_t value = number17_debounce_ms();
    settings_save_one("number17/debounce", &value, sizeof(value));
}

static K_WORK_DELAYABLE_DEFINE(save_work, save_debounce);

static int press(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    enum preference pref = *(const enum preference *)dev->config;
    switch (pref) {
    case PREF_DEBOUNCE:
        atomic_set(&debounce_ms, next_debounce(number17_debounce_ms()));
        k_work_reschedule(&save_work, K_MSEC(CONFIG_ZMK_SETTINGS_SAVE_DEBOUNCE));
        break;
    case PREF_SLEEP:
        zmk_activity_set_sleep_ms(next_sleep(zmk_activity_get_sleep_ms()));
        break;
    case PREF_OLED:
        zmk_activity_set_idle_ms(next_oled(zmk_activity_get_idle_ms()));
        break;
    }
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
