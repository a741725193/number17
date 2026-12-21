/* Compare the firmware page renderer to the original full-frame pixel layout. */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include "preferences.h"
#define BIT(n) (1U << (n))
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#include "panel.inc"

static uint8_t reference[4][128];

static void check(void) {
    for (int page = 0; page < 4; page++) {
        draw_page(page);
        assert(packet[0] == 0x40);
        assert(memcmp(packet + 1, reference[page], 128) == 0);
    }
}
int main(void) {
    strcpy(view.status, "CONN");
    strcpy(view.layer, "L0");
    strcpy(view.battery, "100%");
    strcpy(view.sleep, "1h");
    strcpy(view.idle, "10m");
    strcpy(view.debounce, "8ms");
    strcpy(view.footer, "NLOCK");
    for (unsigned i = 0; i < 192; i++) {
        view.selected = (int)(i % 4) - 1;
        view.profile = (i / 4) % 3;
        view.paired = (i / 12) % 8;
        view.numlock = (i / 96) != 0;
        reference_draw();
        check();
    }
    strcpy(view.layer, "7.50");
    strcpy(view.battery, "P60");
    strcpy(view.footer, "4.18V");
    strcpy(view.status, "RPC");
    view.numlock = false;
    reference_draw();
    check();
    puts("OLED: 193 page sets match full frames");
}
