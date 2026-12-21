#include <zephyr/kernel.h>
#include "number17_battery.h"
#include "preferences.h"

static atomic_t latest_mv;

uint16_t number17_battery_mv(void) {
    return atomic_get(&latest_mv);
}

/* The pinned ZMK voltage divider calls this once after each successful
 * oversampled ADC read. Keep its divider scaling and both consumers (the
 * ZMK battery event and BLE BAS) on the same estimate. */
uint8_t __wrap_mv_to_pct_linear_interpolation(int16_t mv, int16_t *thresholds, size_t count) {
    static struct number17_gauge gauge;
    static int64_t last_sample;
    static uint8_t percent;
    if (mv <= 0) {
        return percent;
    }
    int64_t now = k_uptime_get();
    bool restart = now - last_sample > 2LL * CONFIG_ZMK_BATTERY_REPORT_INTERVAL * 1000;
    last_sample = now;
    percent = number17_battery_sample(&gauge, mv, restart);
    if (atomic_set(&latest_mv, mv) != mv) {
        /* Fn also shows voltage changes that leave the percentage unchanged. */
        number17_redraw();
    }
    return percent;
}
