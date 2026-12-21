#pragma once

#include <stdbool.h>
#include <stdint.h>

#define NUMBER17_FULL_MV 4180
#define NUMBER17_EXIT_FULL_MV 4160
#define NUMBER17_EMPTY_MV 3200

struct number17_gauge {
    uint16_t previous;
    uint16_t latest;
    bool full;
};

/* Estimate for this board's single-cell battery. Interpolate between
 * unevenly spaced knots. Reserve both endpoints for explicit thresholds. */
static inline uint8_t number17_battery_percent(uint16_t mv) {
    static const struct {
        uint16_t mv;
        uint8_t percent;
    } curve[] = {
        {NUMBER17_EMPTY_MV, 0}, {3300, 1}, {3400, 2}, {3450, 3}, {3500, 4},
        {3550, 6}, {3600, 10}, {3650, 16}, {3700, 25}, {3750, 38},
        {3800, 50}, {3850, 60}, {3900, 68}, {3950, 75}, {4000, 81},
        {4050, 87}, {4100, 92}, {4160, 98}, {NUMBER17_FULL_MV, 100},
    };
    if (mv <= NUMBER17_EMPTY_MV) {
        return 0;
    }
    if (mv >= NUMBER17_FULL_MV) {
        return 100;
    }
    for (unsigned i = 1; i < sizeof(curve) / sizeof(curve[0]); i++) {
        if (mv <= curve[i].mv) {
            unsigned span = curve[i].mv - curve[i - 1].mv;
            unsigned rise = curve[i].percent - curve[i - 1].percent;
            unsigned offset = mv - curve[i - 1].mv;
            unsigned pct = curve[i - 1].percent + (offset * rise + span / 2) / span;
            return pct < 1 ? 1 : (pct > 99 ? 99 : pct);
        }
    }
    return 99;
}

/* Duplicate the first reading until three valid samples are available.
 * After a long idle period, discard stale readings but keep full hysteresis. */
static inline uint8_t number17_battery_sample(struct number17_gauge *g, uint16_t mv, bool restart) {
    uint16_t filtered = mv;
    if (!g->latest || restart) {
        g->previous = mv;
    } else {
        uint16_t a = g->previous, b = g->latest;
        uint16_t low = a < b ? a : b;
        uint16_t high = a > b ? a : b;
        filtered = mv < low ? low : (mv > high ? high : mv);
        g->previous = b;
    }
    g->latest = mv;
    if (filtered >= NUMBER17_FULL_MV) {
        g->full = true;
    } else if (filtered < NUMBER17_EXIT_FULL_MV) {
        g->full = false;
    }
    return g->full ? 100 : number17_battery_percent(filtered);
}

uint16_t number17_battery_mv(void);
