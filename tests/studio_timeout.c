/* Exercise the patched ZMK activity handler with simulated time and a
 * 10-minute lock timeout. No key events occur after opening the editor. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "studio_hold.h"

#define CONFIG_ZMK_SLEEP 1
#define IS_ENABLED(x) (x)
#define LOG_ERR(...) assert(0) /* The simulated suspend path must not fail. */
enum { ZMK_ACTIVITY_ACTIVE, ZMK_ACTIVITY_IDLE, ZMK_ACTIVITY_SLEEP };
struct k_work;
static uint32_t now, activity_last_uptime, lock_deadline;
static bool powered_off, subscribed;
static int request_link = -1, state;
static struct { uint32_t idle_ms, sleep_ms; } activity_settings = {60000, 3600000};

static uint32_t k_uptime_get(void) { return now; }
static bool is_usb_power_present(void) { return false; }
static int zmk_pm_suspend_devices(void) { return 0; }
static void zmk_pm_resume_devices(void) {}
static void sys_poweroff(void) { powered_off = true; }
static void set_state(int s) { state = s; }
static bool number17_studio_connected(void) {
    return number17_session_live(request_link, 0, subscribed);
}
static bool studio_mode;
static unsigned switches;
static void number17_link_set_studio(bool editing) {
    if (studio_mode != editing) {
        studio_mode = editing;
        switches++;
    }
}
static void zmk_studio_core_reschedule_lock_timeout(void) {
    lock_deadline = now + 600000;
}

#include "activity_handler.inc"

int main(void) {
    zmk_studio_core_reschedule_lock_timeout();
    subscribed = true;
    for (now = 1000; now <= 600000; now += 1000) {
        activity_work_handler(NULL);
    }
    assert(lock_deadline == 600000); /* a cached subscription alone */
    assert(!studio_mode && switches == 0);
    request_link = 0;
    activity_last_uptime = now;
    zmk_studio_core_reschedule_lock_timeout();
    for (int i = 0; i < 36000; i++) {
        now += 1000;
        assert(now < lock_deadline);
        activity_work_handler(NULL);
        assert(!powered_off && studio_mode && switches == 1);
    }
    assert(state == ZMK_ACTIVITY_IDLE); /* OLED may turn off */
    subscribed = false;
    activity_last_uptime = now; /* simulate typing at disconnect */
    uint32_t end = now + 600000;
    for (; now < end; now += 1000) {
        activity_work_handler(NULL);
    }
    assert(lock_deadline == end);
    assert(!studio_mode && switches == 2);
    now = activity_last_uptime + activity_settings.sleep_ms + 1000;
    activity_work_handler(NULL);
    assert(powered_off);
    puts("Studio: 10 hours idle connected, OLED idle, unlock expiry and sleep after unsubscribe passed");
}
