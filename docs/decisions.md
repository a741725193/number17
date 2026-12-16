# numpad17 — decisions and notes

## Confirmed

- Keyboard/product name: `numpad17`; repository: `number17` (public under `a741725193`).
- MCU: nRF52832, 512 KB flash / 64 KB RAM; DCDC enabled; 32 MHz + 32.768 kHz external crystals.
- Firmware output files: `numpad17.hex` / `numpad17.bin` (CI builds only the main `number17` binary).
- Matrix: 5 rows × 4 columns, COL2ROW; default 8 ms debounce, runtime-adjustable 1–25 ms via `DEBOUNCE_TIME` (`user!(8)`), persisted in flash.
- `0` switch at `(4,1)` (2U cap spans `(4,0)`–`(4,1)`); `+` at `(1,3)` (2U tall); `Enter` at `(3,3)` (2U tall); EC11 push electrically `(2,3)`, drawn right of `-`.
- Power switch on the side: slide down = ON, up = OFF.
- 6 layers: L0 base numpad, L1 function layer (`MO(1)` at `(0,0)`), L2–L5 reserved.
- L0: base numpad keys; `0` is `Kp0`; EC11 rotation = `AudioVolUp` clockwise / `AudioVolDown` counter-clockwise; EC11 push = `AudioMute`.
- L1:
  - `(0,1)` `/` above 8 = `MediaPrevTrack`; `(0,2)` `*` above 9 = `MediaNextTrack`; `(0,3)` `-` = `MediaPlayPause`; EC11 push = `AudioMute`
  - `(1,0)` 7 = `NumLock`; `(1,1)` 8 = `Tab`; `(1,2)` 9 = `Delete`; `(1,3)` `+` = `Backspace`
  - `(2,0)` 4 = `Calculator`; `(2,1)` 5 = `MyComputer`; `(2,2)` 6 = `DEBOUNCE_TIME` (`user!(8)`); EC11 push = `AudioMute`
  - `(3,0)` 1 = `BT0` (`user!(0)`); `(3,1)` 2 = `BT1` (`user!(1)`); `(3,2)` 3 = `BT2` (`user!(2)`); `(3,3)` Enter = `BT_CLEAR` (`user!(5)`)
  - `(4,1)` 0 = `OLED_TIME` (`user!(7)`); `(4,2)` `.` = `SLEEP_TIME` (`user!(6)`)
- Vial custom keycodes (indices 0–8): `BT0`, `BT1`, `BT2`, `BT_NEXT`, `BT_PREV`, `BT_CLEAR`, `SLEEP_TIME`, `OLED_TIME`, `DEBOUNCE_TIME`.
- Timeouts:
  - `OLED_TIME`: 1 / 10 / 20 / 30 / 40 / 50 / 60 / 70 / 80 / 90 minutes, default 10 min; persist in flash.
  - `SLEEP_TIME`: 1–9 hours, default 1 h; persist in flash.
  - `DEBOUNCE_TIME`: 1–25 ms, default 8 ms, +1 ms per press cycling; takes effect immediately and persists in flash.
  - BLE advertising timeout: 10 minutes (600 s), then sleep.
  - Soft sleep (Plan A): OLED off + RMK sleep state; no System OFF; first key wakes and is sent normally.
- OLED: 0.91" 128×32 SSD1306, I2C, no reset pin, Rotate270 (32×128 vertical canvas).
- OLED status page layout (updated):
  - top block starts with `CONN`/`ADV`/`OFF` at y=2 (no `BT` title), channels `0 1 2` at y=10 with bond underlines at y=21
  - active channel inverted; bonded/paired channel has a short underline
  - layer `L0`–`L5` at y=26 with 17 px underline at y=35; battery `xx%`/`--%` at y=40 with underline at y=49
  - `SLEEP` at y=54 with value at y=63; `OLED` at y=74 with value at y=83; `DEB` at y=94 with debounce value at y=103 in ms (e.g. `1ms`, `8ms`, `25ms`)
  - changing a setting shows an inverted box for 1.5 s (sleep/OLED/debounce)
  - `NLOCK` stays at bottom y=114–126 framed by lines; inverted when host NumLock is on
  - 7 modules separated by 4 px gaps, top margin 2 px, bottom margin 1 px; no Caps Lock/WPM/modifier/RSSI display
- EC11 direction: swapped pin order `pin_a=P0.09`, `pin_b=P0.11`, custom `DetentPhase` emits one event per detent with 20 ms guard + 5 ms debounce.
- RGB abandoned; PMOS gate `P0.10` kept low (ON) because the OLED shares the PMOS-controlled rail; RGB data `P0.26` low.
- LED1 blinks 2 Hz for 5 s at boot (then off); LED2 kept off.
- Battery: 4.2 V Li-ion, 806 K / 2 M divider on `P0.02`, RMK `BatteryProcessor` (2000/2806).
- Storage: `0x70000` start, 15 sectors (60 KB) for RMK/Vial + user settings; sector `0x7F000` reserved. User settings are stored inside RMK storage as `UserSettings { sleep_hours, oled_minutes }`.
- RMK patches live in `third_party/rmk/` (RMK 0.9.0):
  - advertising timeout 600 s
  - runtime-adjustable sleep timeout (`set_sleep_timeout_seconds`)
  - per-profile bond mask (`bonded_profiles_mask`)
  - `UserSettings` read/write storage messages
  - macro data staged outside `FlashOperationMessage` to reduce RAM/future size
  - serial/morse/fork capacity settings kept in `keyboard.toml`
- RAM tuning (to fix CPU LOCKUP / stack overflow at startup):
  - trouble-host default packet pool: 8 packets (was 32)
  - RMK unused `ssd1306`/`display` feature disabled
  - `macro_space_size = 256` (512 caused stack overflow), `morse_max_num = 16`, `fork_max_num = 4`
  - available stack ~25,488 bytes (old working build 22,064 bytes)
  - `FlashOperationMessage` no longer embeds the 256/512-byte macro array
- Vial web: <https://vial.rocks/>; desktop Vial releases: <https://github.com/vial-kb/vial-gui/releases>.
- Manuals: Chinese `docs/manual.md` / `docs/manual.html` / `docs/manual_keymap.svg` (firmware & flashing section removed); English `docs/manual_en.md` / `docs/manual_en.html` / `docs/manual_keymap_en.svg` (includes GitHub URL and firmware/flashing section). Local Word `.doc` / `.docx` versions are generated in `Downloads\numpad17_manual\`.

## Notes / possible future work

- RGB hardware remains unpopulated; if reused later, keep the OLED rail powered and drive WS2812 via DMA only.
- Macro space is currently 256 bytes; longer macros would require further RMK RAM optimizations.
- Vial remaps/settings may be reset by some firmware updates (RMK build-hash behavior).
