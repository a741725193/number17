/* Test the patched module's startup listener with simulated persisted IDs. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define COUNT 6
#define ZMK_RUNTIME_TAPDANCE_SUBSYSTEM_ID 0
#define ZMK_RUNTIME_TAPDANCE_NEXT_ID_KEY 1
#define ZMK_CUSTOM_SETTING_VALUE_TYPE_INT32 2
#define ZMK_CUSTOM_SETTING_WRITE_MODE_PERSIST 3
#define ZMK_EV_EVENT_BUBBLE 0
#define ARG_UNUSED(x) (void)(x)
#define LOG_ERR(...) assert(0)
typedef int zmk_event_t;
struct zmk_custom_setting_value { int type; int32_t int32_value; };
static struct { struct { int in_use; uint32_t setting; } slots[COUNT]; } runtime_tapdances;
static int32_t next_id;
static int writes;
static int id_from_entry(const uint32_t *entry, uint32_t *out) {
    *out = *entry;
    return 0;
}
static int zmk_custom_setting_read_by_key(int subsystem, int key, struct zmk_custom_setting_value *v) {
    *v = (struct zmk_custom_setting_value){ZMK_CUSTOM_SETTING_VALUE_TYPE_INT32, next_id};
    return 0;
}
static int zmk_custom_setting_write_by_key(int subsystem, int key,
                                          struct zmk_custom_setting_value *v, int mode) {
    assert(mode == ZMK_CUSTOM_SETTING_WRITE_MODE_PERSIST);
    next_id = v->int32_value;
    writes++;
    return 0;
}
#include "tapdance_ids.inc"
int main(void) {
    refresh_next_id(NULL);
    assert(!writes && next_id == 0);
    runtime_tapdances.slots[2].setting = 203; /* deleted */
    runtime_tapdances.slots[5].in_use = 1;
    runtime_tapdances.slots[5].setting = 11;
    runtime_tapdances.slots[0].in_use = 1;
    runtime_tapdances.slots[0].setting = 4;
    next_id = 2;
    refresh_next_id(NULL);
    assert(writes == 1 && next_id == 12);
    refresh_next_id(NULL);
    assert(writes == 1 && next_id == 12);
    next_id = 55;
    refresh_next_id(NULL);
    assert(writes == 1 && next_id == 55);
    puts("Tap Dance: empty, sparse, stale, current and advanced IDs passed");
}
