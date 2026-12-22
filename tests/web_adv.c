#include <assert.h>
#include "number17_radio.h"

struct k_work { int unused; };
typedef int atomic_t;
#define atomic_clear(p) (*(p) = 0)
#define atomic_inc(p) ((*(p))++)
#define K_WORK_DELAYABLE_DEFINE(name, cb) int name
#define K_MSEC(ms) (ms)
#define k_work_reschedule(w, ms) (*(w) = (ms))
#define k_work_cancel_delayable(w) (*(w) = 0)
#define ZMK_ADV_CONN 1
#define CHECKED_ADV_STOP() do { err = 0; advertising_status = err; stops++; } while (0)
static bool directed_advertising_enabled, live, fail;
static int advertising_status, starts, stops, errors;
bool number17_studio_connected(void) { return live; }
void number17_studio_stage(enum number17_stage stage) {
    assert(stage == STUDIO_ADV_ERROR);
    errors++;
}
static int update_advertising(void) {
    if (directed_advertising_enabled) {
        starts++;
        if (fail) { return -1; }
        advertising_status = ZMK_ADV_CONN;
    }
    return 0;
}

#include "web_adv.inc"

static void tick(void) {
    assert(web_work);
    web_work = 0;
    web_refresh(0);
}

int main(void) {
    assert(zmk_ble_set_directed_advertising(true) == 0);
    number17_browser_closed();
    assert(web_work == 250);
    tick();
    assert(starts == 2 && stops == 1);
    live = true;
    number17_browser_closed();
    tick();
    assert(starts == 2);
    zmk_ble_set_directed_advertising(true);
    assert(starts == 3 && stops == 2);
    live = false;
    fail = true;
    number17_browser_closed();
    tick();
    for (int i = 0; i < 3; i++) {
        assert(web_work == 500);
        tick();
    }
    assert(!web_work && errors == 4);
    number17_browser_closed();
    tick();
    fail = false;
    tick();
    assert(!web_work && advertising_status == ZMK_ADV_CONN);
    number17_browser_closed();
    zmk_ble_set_directed_advertising(false);
    assert(!web_work && !advertising_status);
    number17_browser_closed();
    tick();
    assert(!advertising_status && !web_work && starts == 9);
}
