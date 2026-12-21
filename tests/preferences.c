#include <assert.h>
#include <stdio.h>
#include <zmk/debounce.h>
#include "preferences.h"
#include "number17_radio.h"
#include "link.h"
#include "studio_hold.h"

static uint8_t threshold;
uint8_t number17_debounce_ms(void) { return threshold; }

static void check_transition(struct zmk_debounce_state *state, bool pressed) {
    const struct zmk_debounce_config defaults = {8, 8};
    /* The first sample starts the interval. A stable new level must persist
     * for exactly threshold more 1 ms scans. */
    for (int i = 0; i < threshold; i++) {
        zmk_debounce_update(state, pressed, 1, &defaults);
        assert(!state->changed && state->pressed != pressed);
    }
    zmk_debounce_update(state, pressed, 1, &defaults);
    assert(state->changed && state->pressed == pressed);
}

static void test_studio(void) {
    struct number17_hold h = {0};
    assert(FN_HOLD_MS == 3000);
    number17_hold_key(&h, 0, true);
    assert(h.armed && number17_hold_ready(&h, true));
    assert(!number17_hold_ready(&h, true));  /* one unlock per hold */
    number17_hold_key(&h, 0, false);
    number17_hold_key(&h, 0, true);
    number17_hold_key(&h, 0, false);
    assert(!number17_hold_ready(&h, true));  /* short tap */
    number17_hold_key(&h, 0, true);
    assert(!number17_hold_ready(&h, false)); /* remapped top-left */
    number17_hold_key(&h, 0, false);
    for (unsigned i = 1; i < 18; i++) {
        number17_hold_key(&h, 0, true);
        number17_hold_key(&h, i, true);
        number17_hold_key(&h, i, false);
        assert(!number17_hold_ready(&h, true));
        number17_hold_key(&h, 0, false);
        number17_hold_key(&h, i, true);
        number17_hold_key(&h, 0, true);
        number17_hold_key(&h, i, false);
        assert(!number17_hold_ready(&h, true));
        number17_hold_key(&h, 0, false);
    }
    assert(!number17_session_live(-1, 0, true)); /* restored CCC only */
    assert(!number17_session_live(0, 1, true));  /* other host */
    assert(!number17_session_live(0, 0, false)); /* editor closed */
    assert(number17_session_live(0, 0, true));
    puts("Studio Fn hold, chord cancellation and subscription checks passed");
}

int main(void) {
    test_studio();
    struct number17_request first = number17_next_request(0, 12, 0, 60, true);
    assert(first.interval == 12 && first.latency == 30);
    for (unsigned n = 1; n <= 2; ++n) {
        struct number17_request fast = number17_next_request(n, 12, 30, 60, true);
        assert(fast.interval == 6 && fast.latency == 60);
    }
    assert(number17_next_request(0, 9, 0, 60, true).interval == 6);
    for (unsigned n = 0; n < 4; ++n) {
        assert(!number17_next_request(n, 6, 60, 60, true).interval);
        assert(!number17_next_request(n, 6, 0, 0, false).interval);
    }
    assert(number17_next_request(0, 6, 0, 60, true).latency == 60);
    assert(number17_next_request(0, 12, 30, 0, false).interval == 6);
    for (int target = 0; target <= 60; target += 60) {
        for (unsigned n = 0; n < 3; ++n) {
            struct number17_request req = number17_next_request(n, 6, 60 - target, target, false);
            assert(req.interval == 6 && req.latency == target);
        }
        assert(!number17_next_request(3, 6, 60 - target, target, false).interval);
        assert(!number17_next_request(3, 12, 30, target, true).interval);
    }
    puts("BLE stages, P60/P0 changes at 7.5 ms and bounded retry passed");
    for (int mtu = 23; mtu <= 517; mtu++) {
        int payload = number17_payload_size(mtu);
        assert(payload == (mtu < 30 ? mtu - 3 : 27));
        assert(payload + 3 <= mtu);
    }
    puts("GATT indication sizes passed for ATT MTUs 23 through 517");
    struct zmk_debounce_state state = {0};
    threshold = 1;
    for (int ms = 1; ms <= 25; ms++) {
        assert(threshold == ms);
        check_transition(&state, true);
        check_transition(&state, false);
        threshold = next_debounce(threshold);
    }
    assert(threshold == 1);
    uint32_t sleep = HOUR_MS;
    for (int hour = 1; hour <= 9; hour++) {
        assert(sleep == hour * HOUR_MS);
        sleep = next_sleep(sleep);
    }
    assert(sleep == HOUR_MS);
    uint32_t oled = MINUTE_MS;
    for (int step = 0; step < 10; step++) {
        assert(oled == (step == 0 ? 1 : step * 10) * MINUTE_MS);
        oled = next_oled(oled);
    }
    assert(oled == MINUTE_MS);
    puts("Passed all 25 press/release thresholds, 9 sleep and 10 screen settings");
}
