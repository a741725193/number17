#include <assert.h>
#include <stdio.h>
#include "number17_battery.h"

static void check_curve(void) {
    const uint16_t mv[] = {3000, 3200, 3300, 3400, 3450, 3500, 3550, 3600, 3650, 3700,
                           3750, 3775, 3800, 3850, 3900, 3950, 4000, 4050, 4100, 4160,
                           4170, 4179, 4180, 4200};
    const uint8_t expected[] = {0, 0, 1, 2, 3, 4, 6, 10, 16, 25, 38, 44, 50, 60, 68,
                                75, 81, 87, 92, 98, 99, 99, 100, 100};
    assert(sizeof(mv) / sizeof(mv[0]) == sizeof(expected));
    for (unsigned i = 0; i < sizeof(expected); i++) {
        assert(number17_battery_percent(mv[i]) == expected[i]);
    }
    unsigned previous = 0;
    for (unsigned v = 0; v <= 5100; v++) {
        unsigned p = number17_battery_percent(v);
        assert(p >= previous && p <= previous + 1 && p <= 100);
        assert((p == 0) == (v <= 3200));
        assert((p == 100) == (v >= 4180));
        previous = p;
    }
}

int main(void) {
    check_curve();
    struct number17_gauge g = {0};
    assert(number17_battery_sample(&g, 3800, false) == 50);
    assert(number17_battery_sample(&g, 4200, false) == 50);
    assert(number17_battery_sample(&g, 3800, false) == 50);
    assert(number17_battery_sample(&g, 3700, false) == 50);
    assert(number17_battery_sample(&g, 3750, false) == 38);
    assert(number17_battery_sample(&g, 4180, false) == 38);
    assert(number17_battery_sample(&g, 4180, false) == 100);
    const uint16_t usb[] = {4190, 4200, 4180, 4179, 4160, 4160, 4100, 4160, 4160};
    for (unsigned i = 0; i < sizeof(usb) / sizeof(usb[0]); i++) {
        assert(number17_battery_sample(&g, usb[i], false) == 100);
        assert(g.latest == usb[i]);
    }
    assert(number17_battery_sample(&g, 4159, false) == 100);
    assert(number17_battery_sample(&g, 4159, false) == 98);
    assert(number17_battery_sample(&g, 4179, false) == 98);
    assert(number17_battery_sample(&g, 4179, false) == 99);
    assert(number17_battery_sample(&g, 4180, false) == 99);
    assert(number17_battery_sample(&g, 4180, false) == 100);
    assert(number17_battery_sample(&g, 4160, true) == 100);
    assert(number17_battery_sample(&g, 3600, true) == 10);
    assert(number17_battery_sample(&g, 3200, false) == 10);
    assert(number17_battery_sample(&g, 3200, false) == 0);
    puts("Battery: curve, 1 mV sweep, median, USB fluctuations, hysteresis and wake passed");
}
