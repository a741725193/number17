#pragma once

#include <stdbool.h>
#include <stdint.h>

#define FN_HOLD_MS 3000
#define FN_POSITION 0

struct number17_hold {
    uint32_t down;
    bool armed;
};

/* A chord cancels the gesture until Fn is released and pressed again. */
static inline void number17_hold_key(struct number17_hold *hold, uint32_t position, bool pressed) {
    if (position >= 18) {
        return;
    }
    uint32_t bit = 1U << position;
    if (pressed) {
        if (!(hold->down & bit)) {
            hold->armed = position == FN_POSITION && hold->down == 0;
            hold->down |= bit;
        }
    } else {
        hold->down &= ~bit;
        if (position == FN_POSITION) {
            hold->armed = false;
        }
    }
}

static inline bool number17_hold_ready(struct number17_hold *hold, bool fn_layer_active) {
    bool unlock = hold->armed && hold->down == (1U << FN_POSITION) && fn_layer_active;
    hold->armed = false;
    return unlock;
}

/* A bonded host may restore the CCC descriptor even if no editor is open.
 * Require a Studio request on the same link as the current subscription. */
static inline bool number17_session_live(int request_link, int active_link, bool subscribed) {
    return request_link >= 0 && request_link == active_link && subscribed;
}
