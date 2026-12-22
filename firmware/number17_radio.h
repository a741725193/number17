#pragma once

#include <stdbool.h>
#include <stdint.h>

enum number17_stage {
    STUDIO_WAITING, STUDIO_SUBSCRIBED, STUDIO_REQUEST, STUDIO_CONFIRMED, STUDIO_ADV_ERROR,
    STUDIO_RX_ERROR, STUDIO_FULL_ERROR, STUDIO_TX_ERROR, STUDIO_ACK_ERROR,
};
void number17_studio_stage(enum number17_stage stage);
void number17_browser_closed(void);
void number17_adv_started(void);
bool number17_adv_paused(void);
bool number17_studio_connected(void);
void number17_link_set_studio(bool editing);

/* A GATT indication carries a one-byte opcode and a two-byte handle.
 * Keep the original transport's 27-byte RAM buffer limit. */
static inline uint16_t number17_payload_size(uint16_t mtu) {
    if (mtu <= 23) {
        return 20;
    }
    return mtu < 30 ? mtu - 3 : 27;
}
