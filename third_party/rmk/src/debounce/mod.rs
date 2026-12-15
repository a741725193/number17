use core::sync::atomic::{AtomicU16, Ordering};

use crate::matrix::KeyState;

pub mod default_debouncer;
pub mod fast_debouncer;

/// Runtime-adjustable matrix debounce threshold in milliseconds (number17 patch).
static DEBOUNCE_THRESHOLD_MS: AtomicU16 = AtomicU16::new(crate::DEBOUNCE_THRESHOLD as u16);

/// Set the matrix debounce threshold at runtime (clamped to a safe 1..=100 ms range).
pub fn set_debounce_threshold_ms(ms: u16) {
    DEBOUNCE_THRESHOLD_MS.store(ms.clamp(1, 100), Ordering::Relaxed);
}

/// Get the current matrix debounce threshold in milliseconds.
pub fn debounce_threshold_ms() -> u16 {
    DEBOUNCE_THRESHOLD_MS.load(Ordering::Relaxed)
}

pub trait DebouncerTrait<const ROW: usize, const COL: usize> {
    fn detect_change_with_debounce(
        &mut self,
        row_idx: usize,
        col_idx: usize,
        key_active: bool,     // Hardware key active signal
        key_state: &KeyState, // Current key state
    ) -> DebounceState;
}

/// Debounce state
pub enum DebounceState {
    Debounced,
    InProgress,
    Ignored,
}
