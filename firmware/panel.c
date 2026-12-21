/* SSD1306 128x32 in the board's portrait orientation. The frame doubles as
 * four independent I2C packets, each below the nRF52832 EasyDMA limit. */
#include <zephyr/kernel.h>
#include <zephyr/bluetooth/conn.h>
#include "number17_radio.h"
#include "number17_battery.h"
#include "link.h"
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/sys/printk.h>
#include <zmk/activity.h>
#include <zmk/battery.h>
#include <zmk/ble.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/hid_indicators_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/hid_indicators.h>
#include <zmk/keymap.h>
#include <zmk/studio/core.h>
#include <zmk/workqueue.h>
#include "preferences.h"

static const struct device *const bus = DEVICE_DT_GET(DT_NODELABEL(i2c0));
static const struct device *const port = DEVICE_DT_GET(DT_NODELABEL(gpio0));
static uint8_t address;
static uint8_t frame[4][129];
static atomic_t focus = ATOMIC_INIT(-1);
static atomic_t ready;
static atomic_t studio_stage;

void number17_studio_stage(enum number17_stage stage) {
    if (stage == STUDIO_CONFIRMED && atomic_get(&studio_stage) != STUDIO_REQUEST) {
        return; /* A lock-state indication alone does not prove a round trip. */
    }
    if (atomic_set(&studio_stage, stage) != stage) {
        number17_redraw();
    }
}

/* Same 5x7 glyphs as src/oled_ui.rs. */
static const uint8_t font[][7] = {
    ['.' - '%'] = {0, 0, 0, 0, 0, 0x06, 0x06},
    ['R' - '%'] = {0x1e, 0x11, 0x11, 0x1e, 0x14, 0x12, 0x11},
    ['U' - '%'] = {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e},
    ['B' - '%'] = {0x1e, 0x11, 0x11, 0x1e, 0x11, 0x11, 0x1e},
    ['T' - '%'] = {0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04},
    ['L' - '%'] = {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1f},
    ['S' - '%'] = {0x0f, 0x10, 0x10, 0x0e, 0x01, 0x01, 0x1e},
    ['E' - '%'] = {0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x1f},
    ['P' - '%'] = {0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0x10},
    ['O' - '%'] = {0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e},
    ['D' - '%'] = {0x1e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1e},
    ['H' - '%'] = {0x11, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11},
    ['N' - '%'] = {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11},
    ['C' - '%'] = {0x0e, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0e},
    ['K' - '%'] = {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11},
    ['A' - '%'] = {0x0e, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11},
    ['V' - '%'] = {0x11, 0x11, 0x11, 0x11, 0x11, 0x0a, 0x04},
    ['F' - '%'] = {0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x10},
    ['h' - '%'] = {0x10, 0x10, 0x1e, 0x11, 0x11, 0x11, 0x11},
    ['m' - '%'] = {0x00, 0x00, 0x1a, 0x15, 0x15, 0x15, 0x15},
    ['s' - '%'] = {0x00, 0x00, 0x0f, 0x10, 0x0e, 0x01, 0x1e},
    ['-' - '%'] = {0x00, 0x00, 0x00, 0x1f, 0x00, 0x00, 0x00},
    ['0' - '%'] = {0x0e, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0e},
    ['1' - '%'] = {0x04, 0x0c, 0x04, 0x04, 0x04, 0x04, 0x0e},
    ['2' - '%'] = {0x0e, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1f},
    ['3' - '%'] = {0x1e, 0x01, 0x01, 0x0e, 0x01, 0x01, 0x1e},
    ['4' - '%'] = {0x02, 0x06, 0x0a, 0x12, 0x1f, 0x02, 0x02},
    ['5' - '%'] = {0x1f, 0x10, 0x1e, 0x01, 0x01, 0x11, 0x0e},
    ['6' - '%'] = {0x06, 0x08, 0x10, 0x1e, 0x11, 0x11, 0x0e},
    ['7' - '%'] = {0x1f, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
    ['8' - '%'] = {0x0e, 0x11, 0x11, 0x0e, 0x11, 0x11, 0x0e},
    ['9' - '%'] = {0x0e, 0x11, 0x11, 0x0f, 0x01, 0x02, 0x0c},
    ['%' - '%'] = {0x19, 0x1a, 0x04, 0x04, 0x08, 0x0b, 0x13},
    ['Y' - '%'] = {0x11, 0x11, 0x0a, 0x04, 0x04, 0x04, 0x04},
};

static void pixel(int x, int y) {
    frame[x / 8][y + 1] ^= BIT(x % 8);
}

static void rect(int x, int y, int width, int height) {
    for (int i = x; i < x + width; i++) {
        for (int j = y; j < y + height; j++) {
            pixel(i, j);
        }
    }
}

static void text(int x, int y, const char *s) {
    for (; *s && x <= 27; s++, x += 6) {
        if (*s < '%' || *s > 's') {
            continue;
        }
        const uint8_t *glyph = font[*s - '%'];
        for (int row = 0; row < 7; row++) {
            for (int col = 0; col < 5; col++) {
                if (glyph[row] & BIT(4 - col)) {
                    pixel(x + col, y + row);
                }
            }
        }
    }
}

static void line(int y, const char *s, bool invert) {
    if (invert) {
        rect(0, y - 1, 32, 9);
    }
    text((33 - 6 * (int)MIN(strlen(s), 5)) / 2, y, s);
}

/* Read negotiated values only when rendering the Fn layer. */
static bool draw_link(void) {
    struct bt_conn *conn = zmk_ble_active_profile_conn();
    if (!conn) {
        return false;
    }
    struct bt_conn_info info;
    int rc = bt_conn_get_info(conn, &info);
    bt_conn_unref(conn);
    if (rc || info.state != BT_CONN_STATE_CONNECTED) {
        return false;
    }
    char buf[16];
    unsigned us = (unsigned)info.le.interval * 1250U;
    if (us % 1000 == 0) {
        snprintk(buf, sizeof(buf), "%u", us / 1000);
    } else {
        snprintk(buf, sizeof(buf), "%u.%02u", us / 1000, (us % 1000) / 10);
    }
    line(26, buf, false);
    snprintk(buf, sizeof(buf), "P%u", (unsigned)info.le.latency);
    line(40, buf, false);
    return true;
}

static void draw(void) {
    char buf[12];
    int selected = atomic_get(&focus);
    bool unlocked = zmk_studio_core_get_lock_state() == ZMK_STUDIO_CORE_LOCK_STATE_UNLOCKED;
    memset(frame, 0, sizeof(frame));
    const char *status = zmk_ble_active_profile_is_connected() ? "CONN" :
                         (number17_adv_paused() ? "OFF" : "ADV");
    static const char *const stages[] = {"DYA", "SUB", "RPC", "OK", "ERR"};
    unsigned layer = zmk_keymap_highest_layer_active();
    if (layer == 1 && !unlocked && zmk_ble_active_profile_is_connected()) {
        int rc = number17_link_result();
        snprintk(buf, sizeof(buf), rc < 0 ? "E%d" : "S%d", rc < 0 ? -rc : rc);
        status = buf;
    }
    line(2, unlocked ? stages[atomic_get(&studio_stage)] : status, false);
    for (int i = 0; i < 3; i++) {
        int x = i * 11;
        if (i == zmk_ble_active_profile_index()) {
            rect(x, 10, 10, 10);
        }
        text(x + 2, 12, (char[]){'0' + i, 0});
        if (!zmk_ble_profile_is_open(i)) {
            rect(x + 1, 21, 8, 1);
        }
    }
    if (layer != 1 || !draw_link()) {
        snprintk(buf, sizeof(buf), "L%u", layer);
        line(26, buf, false);
        snprintk(buf, sizeof(buf), "%u%%", (unsigned)zmk_battery_state_of_charge());
        line(40, buf, false);
    }
    rect(7, 35, 17, 1);
    rect(7, 49, 17, 1);
    line(54, "SLEEP", false);
    snprintk(buf, sizeof(buf), "%uh", zmk_activity_get_sleep_ms() / HOUR_MS);
    line(63, buf, selected == PREF_SLEEP);
    line(74, "OLED", false);
    snprintk(buf, sizeof(buf), "%um", zmk_activity_get_idle_ms() / MINUTE_MS);
    line(83, buf, selected == PREF_OLED);
    line(94, "DEB", false);
    snprintk(buf, sizeof(buf), "%ums", (unsigned)number17_debounce_ms());
    line(103, buf, selected == PREF_DEBOUNCE);
    rect(1, 114, 30, 1);
    if (layer == 1) {
        unsigned mv = number17_battery_mv();
        if (mv) {
            unsigned cv = (mv + 5) / 10;
            snprintk(buf, sizeof(buf), "%u.%02uV", cv / 100, cv % 100);
            line(117, buf, false);
        } else {
            line(117, "-.--V", false);
        }
    } else {
        line(117, "NLOCK", zmk_hid_indicators_get_current_profile() & BIT(0));
    }
    rect(1, 126, 30, 1);
}

static int send(uint8_t *data, size_t len) {
    return i2c_write(bus, data, len, address);
}

/* EasyDMA needs writable RAM, including for command bytes. */
static void power(bool on) {
    uint8_t cmd[] = {0, on ? 0xaf : 0xae};
    send(cmd, sizeof(cmd));
}

static void refresh(struct k_work *work) {
    if (zmk_activity_get_state() != ZMK_ACTIVITY_ACTIVE) {
        power(false);
        return;
    }
    draw();
    uint8_t window[] = {0, 0x21, 0, 127, 0x22, 0, 3};
    if (send(window, sizeof(window))) {
        return;
    }
    for (int page = 0; page < 4; page++) {
        frame[page][0] = 0x40;
        if (send(frame[page], sizeof(frame[page]))) {
            return;
        }
    }
    power(true);
}

static K_WORK_DELAYABLE_DEFINE(redraw, refresh);

void number17_redraw(void) {
    if (atomic_get(&ready)) {
        k_work_reschedule_for_queue(zmk_workqueue_lowprio_work_q(), &redraw, K_MSEC(12));
    }
}

static void clear_focus(struct k_work *work) {
    atomic_set(&focus, -1);
    number17_redraw();
}
static K_WORK_DELAYABLE_DEFINE(unhighlight, clear_focus);

void number17_highlight(enum preference pref) {
    atomic_set(&focus, pref);
    k_work_reschedule(&unhighlight, K_MSEC(1500));
    number17_redraw();
}

static int panel_event(const zmk_event_t *eh) {
    const struct zmk_activity_state_changed *ev = as_zmk_activity_state_changed(eh);
    if (as_zmk_studio_core_lock_state_changed(eh) &&
        zmk_studio_core_get_lock_state() == ZMK_STUDIO_CORE_LOCK_STATE_LOCKED) {
        atomic_set(&studio_stage, STUDIO_WAITING);
    }
    if (ev && ev->state == ZMK_ACTIVITY_SLEEP) {
        /* System OFF resets on wake. Cut the shared OLED/RGB rail first. */
        gpio_pin_set(port, 10, 1);
    } else {
        number17_redraw();
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(number17_panel, panel_event);
ZMK_SUBSCRIPTION(number17_panel, zmk_activity_state_changed);
ZMK_SUBSCRIPTION(number17_panel, zmk_battery_state_changed);
ZMK_SUBSCRIPTION(number17_panel, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(number17_panel, zmk_hid_indicators_changed);
ZMK_SUBSCRIPTION(number17_panel, zmk_layer_state_changed);
ZMK_SUBSCRIPTION(number17_panel, zmk_studio_core_lock_state_changed);

static void start_panel(struct k_work *work) {
    if (!device_is_ready(bus)) {
        return;
    }
    uint8_t init[] = {0, 0xae, 0xd5, 0x80, 0xa8, 31, 0xd3, 0, 0x40, 0x8d, 0x14,
                      0x20, 0, 0xa1, 0xc0, 0xda, 2, 0x81, 0x8f, 0xd9, 0xf1, 0xdb,
                      0x40, 0xa4, 0xa6, 0x2e};
    for (address = 0x3c; address <= 0x3d; address++) {
        if (send(init, sizeof(init)) == 0) {
            atomic_set(&ready, 1);
            number17_redraw();
            return;
        }
    }
}
static K_WORK_DELAYABLE_DEFINE(startup, start_panel);

static void blink(struct k_work *work) {
    static int count;
    gpio_pin_set(port, 23, !(count & 1));
    if (++count < 20) {
        k_work_reschedule(k_work_delayable_from_work(work), K_MSEC(250));
    }
}
static K_WORK_DELAYABLE_DEFINE(boot_led, blink);

static int panel_init(void) {
    if (!device_is_ready(port)) {
        return -ENODEV;
    }
    gpio_pin_configure(port, 10, GPIO_OUTPUT_LOW);
    gpio_pin_configure(port, 26, GPIO_OUTPUT_LOW);
    gpio_pin_configure(port, 23, GPIO_OUTPUT_LOW);
    gpio_pin_configure(port, 24, GPIO_OUTPUT_LOW);
    k_work_schedule(&boot_led, K_NO_WAIT);
    k_work_schedule_for_queue(zmk_workqueue_lowprio_work_q(), &startup, K_MSEC(300));
    return 0;
}

SYS_INIT(panel_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
