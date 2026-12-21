#pragma once

#include <stdbool.h>
#include <stdint.h>

#define NUMBER17_LINK_ATTEMPTS 3

struct number17_request {
    uint16_t interval;
    uint16_t latency;
};

/* Interval units are 1.25 ms. Use RMK's intermediate step only at initial
 * connection. A Studio session transition always goes straight to 7.5 ms. */
static inline struct number17_request number17_next_request(unsigned step, uint16_t interval,
                                                            uint16_t latency, uint16_t target,
                                                            bool initial) {
    if (step >= NUMBER17_LINK_ATTEMPTS || (interval == 6 && latency == target)) {
        return (struct number17_request){0};
    }
    if (initial && step == 0 && interval >= 12) {
        return (struct number17_request){12, 30};
    }
    return (struct number17_request){6, target};
}

int number17_link_result(void);
