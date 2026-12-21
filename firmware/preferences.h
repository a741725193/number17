#pragma once

#include <stdint.h>
#include <stdbool.h>

enum preference { PREF_DEBOUNCE, PREF_SLEEP, PREF_OLED };
#define MINUTE_MS 60000U
#define HOUR_MS (60U * MINUTE_MS)

static inline uint8_t next_debounce(uint8_t ms) {
    return ms >= 1 && ms < 25 ? ms + 1 : 1;
}

static inline uint32_t next_sleep(uint32_t ms) {
    uint32_t hours = ms / HOUR_MS;
    return (hours >= 1 && hours < 9 ? hours + 1 : 1) * HOUR_MS;
}

static inline uint32_t next_oled(uint32_t ms) {
    uint32_t minutes = ms / MINUTE_MS;
    return (minutes >= 90 ? 1 : (minutes / 10 + 1) * 10) * MINUTE_MS;
}

uint8_t number17_debounce_ms(void);
void number17_highlight(enum preference pref);
void number17_redraw(void);
bool number17_adv_paused(void);
