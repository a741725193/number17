/* Run the real settings callbacks against three simulated bonded hosts. */
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "link.h"

#define ZMK_BLE_PROFILE_COUNT 3
#define BUILD_ASSERT(x) _Static_assert(x, #x)
#define SETTINGS_STATIC_HANDLER_DEFINE(...)
typedef struct { uint8_t type, addr[6]; } bt_addr_le_t;
typedef int (*settings_read_cb)(void *, void *, size_t);
static bt_addr_le_t devices[3] = {{1,{1}}, {1,{2}}, {0,{3}}};
static const bt_addr_le_t *zmk_ble_profile_address(int i) { return &devices[i]; }
static int bt_addr_le_cmp(const bt_addr_le_t *a, const bt_addr_le_t *b) {
    return memcmp(a, b, sizeof(*a));
}
static int saves, deletes;
static uint8_t flash[3][8];
static int settings_save_one(const char *key, const void *data, size_t len) {
    assert(len == 8);
    memcpy(flash[key[8]-'0'], data, len);
    saves++;
    return 0;
}
static int settings_delete(const char *key) {
    memset(flash[key[8]-'0'], 0, 8);
    deletes++;
    return 0;
}
static int read_saved(void *ctx, void *out, size_t len) {
    memcpy(out, ctx, len);
    return len;
}
#include "memory.inc"
int main(void) {
    for (int i = 0; i < 3; i++) {
        remember(i, &devices[i], 6 + i * 3);
        remember(i, &devices[i], 6 + i * 3);
    }
    assert(saves == 3);
    memset(history, 0, sizeof(history));
    for (int i = 0; i < 3; i++) {
        char key[] = {'0' + i, 0};
        assert(load_history(key, 8, read_saved, flash[i]) == 0);
        assert(history[i].interval == 6 + i * 3);
        assert(!bt_addr_le_cmp(&history[i].peer, &devices[i]));
    }
    devices[1].addr[0] = 8;
    forget_changed_peers();
    assert(deletes == 1 && !history[1].interval);
    assert(history[0].interval == 6 && history[2].interval == 12);
    remember(1, &devices[1], 24);
    assert(saves == 3);
    remember(1, &devices[1], 6);
    assert(saves == 4);
    memset(&devices[1], 0, sizeof(devices[1]));
    forget_changed_peers();
    assert(deletes == 2 && !history[1].interval);
    assert(load_history("3", 8, read_saved, flash[0]) == -ENOENT);
    puts("BLE memory: three peers, reboot, unchanged values, replacement and unpair passed");
}
