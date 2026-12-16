# numpad17

RMK firmware and hardware notes for **numpad17** (repository `number17`), a 17-key BLE numpad with an EC11 rotary encoder and a 0.91" OLED status display.

> 使用说明（按键图示、OLED 图标含义、特殊键值、Vial 改键等）见 [中文版 docs/manual.md](docs/manual.md) / [docs/manual.html](docs/manual.html) 或 [English docs/manual_en.md](docs/manual_en.md) / [docs/manual_en.html](docs/manual_en.html)。

## Hardware

| Item | Value |
|---|---|
| Keyboard / product name | `numpad17` (repository `number17`) |
| MCU | nRF52832 (QFAA, 512 KB flash / 64 KB RAM) |
| Power | Li-ion 3.7 V nominal / 4.2 V full; 806 K + 2 M divider on `P0.02` |
| Power switch | Side of the keyboard: slide **down = ON**, up = OFF |
| Regulator | DCDC enabled (10 µH inductor) |
| Crystals | 32 MHz HFXO + 32.768 kHz LFXO |
| Matrix | 5 rows × 4 columns, COL2ROW |
| Encoder | EC11, 30 detents / 15 pulses, push switch |
| OLED | 0.91" 128×32, SSD1306, I2C, mounted vertical (Rotate270) |
| RGB | Not populated / temporarily abandoned; PMOS gate `P0.10` kept low (ON) because OLED shares the rail |
| Indicator LEDs | LED1 `P0.23` = boot blink 2 Hz for 5 s then off; LED2 `P0.24` = off |
| Flashing | SWD, J-Link, `numpad17.hex` |

### Pin map

| Function | Pin |
|---|---|
| ROW0 / ROW1 / ROW2 / ROW3 / ROW4 | `P0.04` / `P0.05` / `P0.03` / `P0.25` / `P0.27` |
| COL0 / COL1 / COL2 / COL3 | `P0.29` / `P0.30` / `P0.28` / `P0.31` |
| EC11 A / EC11 B | `P0.11` / `P0.09` |
| OLED SDA / SCL | `P0.13` / `P0.12` |
| RGB data | `P0.26` |
| PMOS gate (OLED/RGB rail, low = ON) | `P0.10` |
| LED1 / LED2 | `P0.23` / `P0.24` |
| Battery ADC | `P0.02` |

> `P0.09` and `P0.10` are NFC pins by default; the firmware enables `nfc-pins-as-gpio`.

## Matrix

```
         COL0          COL1        COL2        COL3
ROW0     MO(1)         /           *           -
ROW1     7             8           9           +        (2U tall, switch at 1,3)
ROW2     4             5           6           EC11 push (drawn right of -)
ROW3     1             2           3           Enter    (2U tall, switch at 3,3)
ROW4     (no switch)   0           .           (no switch)
```

- `(4,0)` has no switch (left half of the 2U `0` cap); `(4,1)` is the `0` switch.
- `(4,2)` is `.`; `(4,3)` has no switch (lower half of the 2U `Enter` cap).
- EC11 push is electrically `(2,3)` and physically to the right of `-`.

See [docs/layout.md](docs/layout.md), [docs/layout.svg](docs/layout.svg), and the key diagram [docs/manual_keymap.svg](docs/manual_keymap.svg).

## Firmware features

- RMK 0.9.0 with local patches in `third_party/rmk/`; BLE-only (no USB), 3 BLE profiles (BT0/BT1/BT2).
- Vial host protocol over BLE.
- 6 layers: L0 base numpad, L1 function layer (`MO(1)`), L2–L5 reserved.
- EC11: custom `DetentPhase` (one event per detent + debounce), clockwise = volume up, push = Mute (on both L0 and L1).
- OLED 32×128 status page (7 modules with 4 px gaps):
  - connection state `CONN / ADV / OFF` at the top (no `BT` title), channels `0 1 2`
  - active channel inverted; bonded/paired channel has an underline
  - layer `L0`–`L5`, battery percentage (`--%` until first reading)
  - `SLEEP` value `1h`–`9h` (default 1 h), `OLED` value `1m`/`10m`/…/`90m` (default 10 min)
  - `DEB` value `2ms`–`15ms` (default 8 ms, changes via `DEBOUNCE_TIME`)
  - `NLOCK` at bottom, inverted when host NumLock is on
- SLEEP_TIME / OLED_TIME custom keys cycle values, show an inverted highlight for 1.5 s, and persist in flash.
- DEBOUNCE_TIME custom key (`user!(8)`) cycles the matrix debounce time from 2–15 ms (default 8 ms, +1 ms per press); the setting takes effect immediately and persists in flash.
- OLED turns off after OLED_TIME without key/encoder activity; the first key wakes the screen and still sends its keycode.
- Idle sleep after SLEEP_TIME (soft sleep); any key wakes and re-advertises. Advertising timeout is 10 minutes.
- Battery ADC reports percentage via RMK `BatteryProcessor`.
- Flash layout: app `0x00000–0x6FFFF` (448 KB), RMK/Vial storage `0x70000–0x7EFFF` (15 sectors = 60 KB), last sector `0x7F000` reserved.
- RAM configuration: `macro_space_size = 256`, `morse_max_num = 16`, `fork_max_num = 4`; trouble-host default packet pool reduced to 8 packets and unused RMK display feature disabled to keep enough stack (~25 KB available).

## L1 function layer

Hold the top-left `MO(1)` key and press:

- 8 up (`/` position) = Previous track; 9 up (`*` position) = Next track; `-` = Play/Pause; EC11 push = Mute
- `7` = NumLock; `8` = Tab; `9` = Delete; `+` = Backspace
- `4` = Calculator; `5` = MyComputer; `6` = DEBOUNCE_TIME (cycle 2–15 ms)
- `1` = BT0; `2` = BT1; `3` = BT2; `Enter` = BT_CLEAR
- `0` = OLED_TIME; `.` = SLEEP_TIME

## Build and flash

GitHub Actions builds the main firmware only; artifacts include:

- `numpad17.hex` / `numpad17.bin` — main firmware
- `number17` — ELF file for size/stack inspection

Flash `numpad17.hex` over SWD with J-Link. Local build command (CI uses `thumbv7em-none-eabihf`):

```bash
cargo build --release --bin number17
cargo objcopy --release --bin number17 -- -O ihex numpad17.hex
```

## Remapping

Use Vial Web: <https://vial.rocks/> (Chrome/Edge with WebHID), or Vial desktop: <https://github.com/vial-kb/vial-gui/releases>. See [docs/manual.md](docs/manual.md) for details.

## License

MIT OR Apache-2.0
