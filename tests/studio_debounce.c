/* Exercise the firmware listener, migration and Fn timer using a simulated
 * DYA registry. No radio or hardware is needed for these event sequences. */
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "preferences.h"

#define DEFAULT_DEBOUNCE_MS 4
#define ZMK_CUSTOM_SETTING_WRITE_MODE_PERSIST 1
#define ZMK_CUSTOM_SETTING_WRITE_MODE_MEMORY 0
#define ZMK_EV_EVENT_BUBBLE 0
#define SETTINGS_STATIC_HANDLER_DEFINE(...)
#define K_WORK_DELAYABLE_DEFINE(...)
#define ZMK_LISTENER(...)
#define ZMK_SUBSCRIPTION(...)
#define CONFIG_ZMK_SETTINGS_SAVE_DEBOUNCE 1000
#define K_MSEC(x) (x)
#define k_work_reschedule(work, delay) assert((delay) == 1000)
#define ZMK_BEHAVIOR_OPAQUE 0
#define ATOMIC_INIT(x) (x)
typedef int atomic_t;
static int atomic_get(int *p) { return *p; }
static int atomic_set(int *p, int v) { int old = *p; *p = v; return old; }
struct zmk_custom_setting { int id; };
static const struct zmk_custom_setting number17_debounce_setting = {1}, other = {2};
struct zmk_custom_setting_changed { const struct zmk_custom_setting *setting; };
typedef struct zmk_custom_setting_changed zmk_event_t;
typedef int (*settings_read_cb)(void *, void *, size_t);
struct k_work;
static int memory = DEFAULT_DEBOUNCE_MS, flash = DEFAULT_DEBOUNCE_MS;
static bool migrated;
static int on_debounce_change(const zmk_event_t *e);
static bool as_zmk_custom_settings_initialized(const zmk_event_t *e) { return !e; }
static const zmk_event_t *as_zmk_custom_setting_changed(const zmk_event_t *e) { return e; }
static bool zmk_custom_setting_matches_default(const struct zmk_custom_setting *s) {
    return memory == DEFAULT_DEBOUNCE_MS;
}
static int zmk_custom_setting_get_int32(const struct zmk_custom_setting *s, int32_t *out) {
    *out = memory;
    return 0;
}
static int zmk_custom_setting_set_int32(const struct zmk_custom_setting *s, int32_t v, int mode) {
    if (v < 1 || v > 25) return -EINVAL;
    memory = v;
    if (mode) flash = v;
    return on_debounce_change(&(zmk_event_t){s});
}
static int zmk_custom_setting_save(const struct zmk_custom_setting *s) {
    flash = memory;
    return on_debounce_change(&(zmk_event_t){s});
}
static void settings_delete(const char *key) {
    assert(strcmp(key, "number17/debounce") == 0 && flash == 3);
    migrated = true;
}
static int read_old(void *arg, void *out, size_t n) { memcpy(out, arg, n); return n; }
static const enum preference key = PREF_DEBOUNCE;
struct device { const enum preference *config; };
static const struct device dev = {&key};
struct zmk_behavior_binding { const char *behavior_dev; };
struct zmk_behavior_binding_event { int unused; };
static const struct device *zmk_behavior_get_binding(const char *name) { return &dev; }
void number17_redraw(void) {}
void number17_highlight(enum preference pref) { assert(pref == PREF_DEBOUNCE); }
#define zmk_activity_set_sleep_ms(...) assert(0)
#define zmk_activity_set_idle_ms(...) assert(0)
#include "debounce_handler.inc"

static void fn6(void) {
    struct zmk_behavior_binding binding = {0};
    press(&binding, (struct zmk_behavior_binding_event){0});
}
int main(void) {
    const struct zmk_custom_setting *s = &number17_debounce_setting;
    on_debounce_change(NULL);
    assert(number17_debounce_ms() == 4);
    uint8_t old = 3;
    load_debounce("debounce", 1, read_old, &old);
    on_debounce_change(NULL);
    assert(migrated && number17_debounce_ms() == 3);
    fn6();
    assert(memory == 4 && flash == 3 && number17_debounce_ms() == 4);
    on_debounce_change(&(zmk_event_t){&other});
    save_debounce(NULL);
    assert(flash == 4);
    fn6();
    zmk_custom_setting_set_int32(s, 12, 0);
    save_debounce(NULL);
    assert(flash == 4 && number17_debounce_ms() == 12);
    zmk_custom_setting_set_int32(s, flash, 0); /* discard */
    assert(number17_debounce_ms() == 4);
    zmk_custom_setting_set_int32(s, 25, 1);
    assert(flash == 25 && number17_debounce_ms() == 25);
    fn6();
    save_debounce(NULL);
    assert(flash == 1 && number17_debounce_ms() == 1);
    puts("DYA debounce: migration, Fn, timer, edit, discard, save and wrap passed");
}
