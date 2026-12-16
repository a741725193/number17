use core::sync::atomic::{AtomicBool, AtomicU8};

use embassy_sync::channel::Channel;
use rmk::RawMutex;

pub const SLEEP_STEPS: [u8; 9] = [1, 2, 3, 4, 5, 6, 7, 8, 9];
pub const OLED_STEPS: [u8; 10] = [1, 10, 20, 30, 40, 50, 60, 70, 80, 90];
pub const DEFAULT_SLEEP_HOURS: u8 = 1;
pub const DEFAULT_OLED_MINUTES: u8 = 10;
pub const MIN_DEBOUNCE_MS: u8 = 2;
pub const MAX_DEBOUNCE_MS: u8 = 15;
pub const DEFAULT_DEBOUNCE_MS: u8 = 8;

pub static LAYER: AtomicU8 = AtomicU8::new(0);
/// 0..=100 when known, 255 when unavailable.
pub static BATTERY: AtomicU8 = AtomicU8::new(255);
pub static NUM_LOCK: AtomicBool = AtomicBool::new(false);
pub static SLEEP_HOURS: AtomicU8 = AtomicU8::new(DEFAULT_SLEEP_HOURS);
pub static OLED_MINUTES: AtomicU8 = AtomicU8::new(DEFAULT_OLED_MINUTES);
pub static DEBOUNCE_MS: AtomicU8 = AtomicU8::new(DEFAULT_DEBOUNCE_MS);

#[derive(Clone, Copy)]
pub enum UiEvent {
    Activity,
    Redraw,
    FocusSleep,
    FocusOled,
    FocusDebounce,
}

pub static UI_EVENTS: Channel<RawMutex, UiEvent, 16> = Channel::new();

pub fn next_sleep_hours(current: u8) -> u8 {
    let idx = SLEEP_STEPS.iter().position(|&v| v == current).unwrap_or(0);
    SLEEP_STEPS[(idx + 1) % SLEEP_STEPS.len()]
}

pub fn next_oled_minutes(current: u8) -> u8 {
    let idx = OLED_STEPS.iter().position(|&v| v == current).unwrap_or(0);
    OLED_STEPS[(idx + 1) % OLED_STEPS.len()]
}

pub fn valid_sleep_hours(value: u8) -> bool {
    (1..=9).contains(&value)
}

pub fn valid_oled_minutes(value: u8) -> bool {
    OLED_STEPS.contains(&value)
}

pub fn next_debounce_ms(current: u8) -> u8 {
    if (MIN_DEBOUNCE_MS..=MAX_DEBOUNCE_MS).contains(&current) {
        if current >= MAX_DEBOUNCE_MS {
            MIN_DEBOUNCE_MS
        } else {
            current + 1
        }
    } else {
        MIN_DEBOUNCE_MS
    }
}

pub fn valid_debounce_ms(value: u8) -> bool {
    (MIN_DEBOUNCE_MS..=MAX_DEBOUNCE_MS).contains(&value)
}
