use embassy_time::Instant;
use rmk::input_device::rotary_encoder::{Direction, Phase};

/// Detent-based decoder for a 30-detent / 15-pulse EC11.
///
/// The encoder rests with both contacts released (RMK state 0, both high) or
/// both pressed (state 3, both low), alternating on each detent. The stock
/// `ResolutionPhase` LUT treats the direct 0 <-> 3 transition as "no pulse",
/// and `DefaultPhase` emits on every intermediate edge (and bounce), which
/// makes one detent look like several volume steps.
///
/// This phase accumulates travel and emits exactly one event when the
/// encoder reaches the opposite rest state, with a short guard time to
/// suppress contact bounce.
pub struct DetentPhase {
    rest_state: u8,
    travel: i8,
    last_event: Option<Instant>,
}

impl DetentPhase {
    pub const fn new() -> Self {
        Self {
            rest_state: 0,
            travel: 0,
            last_event: None,
        }
    }
}

impl Phase for DetentPhase {
    fn direction(&mut self, s: u8) -> Direction {
        let prev = s & 0b11;
        // RMK packs the new state as: bit0 = A low, bit1 = B low.
        let new = (s >> 2) & 0b11;

        let delta: i8 = match (prev, new) {
            (0, 1) => 1,
            (0, 2) => -1,
            (0, 3) => -2,
            (1, 0) => -1,
            (1, 3) => 1,
            (2, 0) => 1,
            (2, 3) => -1,
            (3, 0) => 2,
            (3, 1) => -1,
            (3, 2) => 1,
            _ => 0,
        };

        if delta == 0 {
            return Direction::None;
        }

        self.travel = self.travel.saturating_add(delta);

        if new == 0 || new == 3 {
            let changed = new != self.rest_state;
            let enough_travel = self.travel.abs() >= 2;
            let dir = if self.travel < 0 {
                Direction::Clockwise
            } else {
                Direction::CounterClockwise
            };

            self.rest_state = new;
            self.travel = 0;

            if changed && enough_travel {
                let now = Instant::now();
                let allowed = match self.last_event {
                    Some(t) => now.duration_since(t).as_millis() >= 20,
                    None => true,
                };
                if allowed {
                    self.last_event = Some(now);
                    return dir;
                }
            }
        }

        Direction::None
    }
}
