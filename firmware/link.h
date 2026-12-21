#pragma once

#include <stdbool.h>
#include <stdint.h>

#define NUMBER17_LINK_ATTEMPTS 3

/* Zephyr interval units are 1.25 ms: 6, 9, 12 = 7.5, 11.25, 15 ms. */
static inline bool number17_known_interval(uint16_t interval) {
    return interval == 6 || interval == 9 || interval == 12;
}

struct number17_plan {
    uint16_t last;
    uint8_t preferred;
    uint8_t attempts;
    bool keep_interval;
};

/* The caller supplies the current controller readback, never an assumed
 * result from the previous request. Zero means no more updates. */
static inline uint16_t number17_next_request(const struct number17_plan *plan, uint16_t current,
                                            uint16_t latency, uint16_t target) {
    if (plan->attempts >= NUMBER17_LINK_ATTEMPTS || current < 6) {
        return 0;
    }
    uint16_t next = current;
    if (!plan->keep_interval) {
        if (!plan->attempts) {
            next = plan->preferred ? plan->preferred : 6;
        } else if (current > plan->last && plan->last < 12) {
            next = plan->last < 9 ? 9 : 12;
        } else if (current > 12) {
            return 0; /* Host rejected even the compatibility interval. */
        }
    }
    /* Never slow down a better link, including non-standard host choices. */
    if (next >= current) {
        return latency == target ? 0 : current;
    }
    return next;
}

int number17_link_result(void);
