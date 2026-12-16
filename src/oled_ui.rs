//! OLED status screen renderer for the 32x128 logical canvas
//! (SSD1306 128x32 with Rotate270).

use display_interface_i2c::I2CInterface;
use embassy_nrf::twim::Twim;
use embedded_graphics::pixelcolor::BinaryColor;
use embedded_graphics::prelude::*;
use embedded_graphics::primitives::Rectangle;
use ssd1306::mode::BufferedGraphicsModeAsync;
use ssd1306::size::DisplaySize128x32;
use ssd1306::Ssd1306Async;

pub type OledDisplay = Ssd1306Async<
    I2CInterface<Twim<'static>>,
    DisplaySize128x32,
    BufferedGraphicsModeAsync<DisplaySize128x32>,
>;

const ON: BinaryColor = BinaryColor::On;
const OFF: BinaryColor = BinaryColor::Off;

pub const FOCUS_NONE: u8 = 0;
pub const FOCUS_SLEEP: u8 = 1;
pub const FOCUS_OLED: u8 = 2;
pub const FOCUS_DEBOUNCE: u8 = 3;

#[derive(Clone, Copy, PartialEq, Eq)]
pub struct UiSnapshot {
    pub layer: u8,
    pub battery: Option<u8>,
    pub active_profile: u8,
    /// 0 = OFF / inactive, 1 = ADV / advertising, 2 = CONN / connected.
    pub ble_state: u8,
    /// Bit N set = BLE profile N has a bond.
    pub bonded_mask: u8,
    pub num_lock: bool,
    pub sleep_hours: u8,
    pub oled_minutes: u8,
    pub debounce_ms: u8,
    /// 0 = none, 1 = sleep value highlighted, 2 = OLED value highlighted, 3 = debounce value highlighted.
    pub focus: u8,
}

/// 5x7 bitmap font, 5 bits per row with the leftmost pixel in bit 4.
fn glyph(ch: u8) -> [u8; 7] {
    match ch {
        b'B' => [0x1e, 0x11, 0x11, 0x1e, 0x11, 0x11, 0x1e],
        b'T' => [0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04],
        b'L' => [0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1f],
        b'S' => [0x0f, 0x10, 0x10, 0x0e, 0x01, 0x01, 0x1e],
        b'E' => [0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x1f],
        b'P' => [0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0x10],
        b'O' => [0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e],
        b'D' => [0x1e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1e],
        b'H' => [0x11, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11],
        b'N' => [0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11],
        b'C' => [0x0e, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0e],
        b'K' => [0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11],
        b'A' => [0x0e, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11],
        b'V' => [0x11, 0x11, 0x11, 0x11, 0x11, 0x0a, 0x04],
        b'F' => [0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x10],
        b'h' => [0x10, 0x10, 0x1e, 0x11, 0x11, 0x11, 0x11],
        b'm' => [0x00, 0x00, 0x1a, 0x15, 0x15, 0x15, 0x15],
        b's' => [0x00, 0x00, 0x0f, 0x10, 0x0e, 0x01, 0x1e],
        b'-' => [0x00, 0x00, 0x00, 0x1f, 0x00, 0x00, 0x00],
        b'0' => [0x0e, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0e],
        b'1' => [0x04, 0x0c, 0x04, 0x04, 0x04, 0x04, 0x0e],
        b'2' => [0x0e, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1f],
        b'3' => [0x1e, 0x01, 0x01, 0x0e, 0x01, 0x01, 0x1e],
        b'4' => [0x02, 0x06, 0x0a, 0x12, 0x1f, 0x02, 0x02],
        b'5' => [0x1f, 0x10, 0x1e, 0x01, 0x01, 0x11, 0x0e],
        b'6' => [0x06, 0x08, 0x10, 0x1e, 0x11, 0x11, 0x0e],
        b'7' => [0x1f, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08],
        b'8' => [0x0e, 0x11, 0x11, 0x0e, 0x11, 0x11, 0x0e],
        b'9' => [0x0e, 0x11, 0x11, 0x0f, 0x01, 0x02, 0x0c],
        b'%' => [0x19, 0x1a, 0x04, 0x04, 0x08, 0x0b, 0x13],
        _ => [0x00; 7],
    }
}

fn text_width(len: usize) -> i32 {
    len as i32 * 6 - 1
}

fn fill_rect<D: DrawTarget<Color = BinaryColor>>(display: &mut D, x: i32, y: i32, w: u32, h: u32, color: BinaryColor) {
    let _ = display.fill_solid(&Rectangle::new(Point::new(x, y), Size::new(w, h)), color);
}

fn hline<D: DrawTarget<Color = BinaryColor>>(display: &mut D, x0: i32, x1: i32, y: i32, color: BinaryColor) {
    if x1 >= x0 {
        fill_rect(display, x0, y, (x1 - x0 + 1) as u32, 1, color);
    }
}

fn draw_text<D: DrawTarget<Color = BinaryColor>>(display: &mut D, text: &[u8], x: i32, y: i32, color: BinaryColor) {
    for (i, &ch) in text.iter().enumerate() {
        let rows = glyph(ch);
        let gx = x + i as i32 * 6;
        for (r, row) in rows.iter().enumerate() {
            for c in 0..5u8 {
                if (*row >> (4 - c)) & 1 != 0 {
                    fill_rect(display, gx + c as i32, y + r as i32, 1, 1, color);
                }
            }
        }
    }
}

fn draw_text_centered<D: DrawTarget<Color = BinaryColor>>(
    display: &mut D,
    text: &[u8],
    y: i32,
    color: BinaryColor,
) {
    let x = (32 - text_width(text.len())) / 2;
    draw_text(display, text, x, y, color);
}

fn draw_value_centered<D: DrawTarget<Color = BinaryColor>>(
    display: &mut D,
    text: &[u8],
    y: i32,
    focused: bool,
) {
    if focused {
        let w = text_width(text.len());
        let x = (32 - w) / 2;
        fill_rect(display, x - 2, y - 1, (w + 4) as u32, 9, ON);
        draw_text(display, text, x, y, OFF);
    } else {
        draw_text_centered(display, text, y, ON);
    }
}

fn format_battery(level: Option<u8>, out: &mut [u8; 4]) -> usize {
    match level {
        Some(v) => {
            let v = v.min(100);
            if v >= 100 {
                out[0] = b'1';
                out[1] = b'0';
                out[2] = b'0';
                out[3] = b'%';
                4
            } else if v >= 10 {
                out[0] = b'0' + v / 10;
                out[1] = b'0' + v % 10;
                out[2] = b'%';
                3
            } else {
                out[0] = b'0' + v;
                out[1] = b'%';
                2
            }
        }
        None => {
            out[0] = b'-';
            out[1] = b'-';
            out[2] = b'%';
            3
        }
    }
}

fn format_debounce(ms: u8, out: &mut [u8; 4]) -> usize {
    let v = ms.min(99);
    if v >= 10 {
        out[0] = b'0' + v / 10;
        out[1] = b'0' + v % 10;
        out[2] = b'm';
        out[3] = b's';
        4
    } else {
        out[0] = b'0' + v;
        out[1] = b'm';
        out[2] = b's';
        3
    }
}

pub fn render<D: DrawTarget<Color = BinaryColor>>(display: &mut D, state: &UiSnapshot) {
    fill_rect(display, 0, 0, 32, 128, OFF);

    // Top block: connection status and channels 0,1,2 (no BT title).
    // 7 modules with 4 px gaps: top block y=2..21, layer 26..35,
    // battery 40..49, SLEEP 54..69, OLED 74..89, DEB 94..109, NLOCK 114..126.
    let conn: &[u8] = match state.ble_state {
        2 => b"CONN",
        1 => b"ADV",
        _ => b"OFF",
    };
    draw_text_centered(display, conn, 2, ON);

    for i in 0..3u8 {
        let x = i as i32 * 11;
        let y = 10;
        let active = i == state.active_profile;
        if active {
            fill_rect(display, x, y, 10, 10, ON);
        }
        let digit = [b'0' + i];
        draw_text(display, &digit, x + 2, y + 2, if active { OFF } else { ON });
        if (state.bonded_mask >> i) & 1 != 0 {
            hline(display, x + 1, x + 8, y + 11, ON);
        }
    }

    // Layer with 17 px underline.
    let layer_text = [b'L', b'0' + state.layer.min(9)];
    draw_text_centered(display, &layer_text, 26, ON);
    hline(display, 7, 23, 35, ON);

    // Battery with same-width underline.
    let mut battery_text = [b' '; 4];
    let battery_len = format_battery(state.battery, &mut battery_text);
    draw_text_centered(display, &battery_text[..battery_len], 40, ON);
    hline(display, 7, 23, 49, ON);

    // SLEEP_TIME value.
    draw_text_centered(display, b"SLEEP", 54, ON);
    let sleep_value = [b'0' + state.sleep_hours, b'h'];
    draw_value_centered(display, &sleep_value, 63, state.focus == FOCUS_SLEEP);

    // OLED_TIME value.
    draw_text_centered(display, b"OLED", 74, ON);
    let mut oled_value = [0u8; 3];
    let oled_len = if state.oled_minutes >= 10 {
        oled_value[0] = b'0' + state.oled_minutes / 10;
        oled_value[1] = b'0' + state.oled_minutes % 10;
        oled_value[2] = b'm';
        3
    } else {
        oled_value[0] = b'0' + state.oled_minutes;
        oled_value[1] = b'm';
        2
    };
    draw_value_centered(display, &oled_value[..oled_len], 83, state.focus == FOCUS_OLED);

    // DEBOUNCE_TIME value with ms unit.
    draw_text_centered(display, b"DEB", 94, ON);
    let mut debounce_value = [b' '; 4];
    let debounce_len = format_debounce(state.debounce_ms, &mut debounce_value);
    draw_value_centered(display, &debounce_value[..debounce_len], 103, state.focus == FOCUS_DEBOUNCE);

    // NLOCK framed by a line above and below.
    hline(display, 1, 30, 114, ON);
    if state.num_lock {
        fill_rect(display, 0, 116, 32, 9, ON);
    }
    draw_text_centered(display, b"NLOCK", 117, if state.num_lock { OFF } else { ON });
    hline(display, 1, 30, 126, ON);
}
