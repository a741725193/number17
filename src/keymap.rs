use rmk::types::action::{EncoderAction, KeyAction};
use rmk::{a, encoder, k, layer, mo, user};

pub(crate) const COL: usize = 4;
pub(crate) const ROW: usize = 5;
pub(crate) const NUM_LAYER: usize = 6;
pub(crate) const NUM_ENCODER: usize = 1;

#[rustfmt::skip]
pub const fn get_default_keymap() -> [[[KeyAction; COL]; ROW]; NUM_LAYER] {
    [
        // Layer 0: base numpad
        layer!([
            [mo!(1),           k!(KpSlash),    k!(KpAsterisk), k!(KpMinus)],
            [k!(Kp7),          k!(Kp8),        k!(Kp9),        k!(KpPlus)],
            [k!(Kp4),          k!(Kp5),        k!(Kp6),        k!(AudioMute)],
            [k!(Kp1),          k!(Kp2),        k!(Kp3),        k!(KpEnter)],
            [a!(No),           k!(Kp0),        k!(KpDot),      a!(No)]
        ]),
        // Layer 1: function layer
        layer!([
            [a!(Transparent), k!(MediaPrevTrack), k!(MediaNextTrack), k!(MediaPlayPause)],
            [k!(NumLock),     k!(Tab),            k!(Delete),          k!(Backspace)],
            [k!(Calculator),  k!(MyComputer),     k!(AudioMute),       k!(AudioMute)],
            [user!(0),        user!(1),           user!(2),            user!(5)],
            [a!(Transparent), user!(7),           user!(6),            a!(Transparent)]
        ]),
        // Layer 2: reserved
        layer!([
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)]
        ]),
        // Layer 3: reserved
        layer!([
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)]
        ]),
        // Layer 4: reserved
        layer!([
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)]
        ]),
        // Layer 5: reserved
        layer!([
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)],
            [a!(Transparent), a!(Transparent), a!(Transparent), a!(Transparent)]
        ]),
    ]
}

#[cfg(not(feature = "ec11_debug"))]
pub const fn get_default_encoder_map() -> [[EncoderAction; NUM_ENCODER]; NUM_LAYER] {
    [
        [encoder!(k!(AudioVolUp), k!(AudioVolDown))],
        [encoder!(k!(AudioVolUp), k!(AudioVolDown))],
        [encoder!(k!(AudioVolUp), k!(AudioVolDown))],
        [encoder!(k!(AudioVolUp), k!(AudioVolDown))],
        [encoder!(k!(AudioVolUp), k!(AudioVolDown))],
        [encoder!(k!(AudioVolUp), k!(AudioVolDown))],
    ]
}

// Debug build: send normal keycodes so the user can verify encoder events in
// any text editor, independent of BLE consumer/volume handling.
#[cfg(feature = "ec11_debug")]
pub const fn get_default_encoder_map() -> [[EncoderAction; NUM_ENCODER]; NUM_LAYER] {
    [
        [encoder!(k!(Kc1), k!(Kc2))],
        [encoder!(k!(Kc1), k!(Kc2))],
        [encoder!(k!(Kc1), k!(Kc2))],
        [encoder!(k!(Kc1), k!(Kc2))],
        [encoder!(k!(Kc1), k!(Kc2))],
        [encoder!(k!(Kc1), k!(Kc2))],
    ]
}
