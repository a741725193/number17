#pragma once

#include <stdint.h>

/* Interval in 1.25 ms units. Follow RMK's two requests, then give a slow
 * central one more chance. Never move a link away from 7.5 ms. */
struct number17_request {
    uint16_t interval;
    uint16_t latency;
};

static inline struct number17_request number17_next_request(unsigned step, uint16_t current) {
    if (current <= 6 || step >= 3) {
        return (struct number17_request){0};
    }
    if (step == 0 && current >= 12) {
        return (struct number17_request){12, 30};
    }
    return (struct number17_request){6, 60};
}

int number17_link_result(void);
