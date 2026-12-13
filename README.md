# number17

RMK firmware and hardware notes for **number17**, a 17-key numpad with an EC11 rotary encoder and a 0.91" OLED.

> Status: **design / bring-up phase**. The firmware is not buildable yet. This repository currently documents the confirmed hardware definition and layout.

## Hardware

| Item | Value |
|---|---|
| Keyboard name | `numpad17` (product name); repository `number17` |
| MCU | nRF52832 (QFAA, 512 KB flash / 64 KB RAM) |
| Power | Li-ion 3.7 V nominal / 4.2 V full; 806 K + 2 M divider on `P0.02` |
| Regulator | DCDC enabled (10 µH inductor present) |
| Crystals | 32 MHz HFXO + 32.768 kHz LFXO |
| Matrix | 5 rows × 4 columns, COL2ROW |
| Encoder | EC11, 30 detents / 15 pulses, push switch |
| OLED | 0.91" 128×32, SSD1306, I2C, vertical |
| RGB | 6 × WS2812, 5 V, data `P0.26`, power PMOS gate `P0.10` |
| Indicator LEDs | LED1 `P0.23` (boot blink), LED2 `P0.24` (off) |
| Flashing | SWD, J-Link, `.hex` |

### Pin map

| Function | Pin |
|---|---|
| ROW0 | `P0.04` |
| ROW1 | `P0.05` |
| ROW2 | `P0.03` |
| ROW3 | `P0.25` |
| ROW4 | `P0.27` |
| COL0 | `P0.29` |
| COL1 | `P0.30` |
| COL2 | `P0.28` |
| COL3 | `P0.31` |
| EC11 A | `P0.11` |
| EC11 B | `P0.09` |
| OLED SDA | `P0.13` |
| OLED SCL | `P0.12` |
| RGB data | `P0.26` |
| RGB power (PMOS gate) | `P0.10` |
| LED1 | `P0.23` |
| LED2 | `P0.24` |
| Battery ADC | `P0.02` |

> `P0.09` and `P0.10` are NFC pins by default. The firmware must enable `nfc-pins-as-gpio`; the first flash may require a UICR erase/reset.

## Matrix

```
         COL0          COL1        COL2        COL3
ROW0     MO(1)         /           *           -
ROW1     7             8           9           +        (2U tall, switch at 1,3)
ROW2     4             5           6           EC11 push
ROW3     1             2           3           Enter    (2U tall, switch at 3,3)
ROW4     (no switch)   0           .           (empty)
```

- `(4,0)` is covered by the 2U `0` keycap but has no switch.
- `(4,1)` is the `0` switch.
- `(4,2)` is `.`.
- `(4,3)` is covered by the 2U `Enter` keycap but has no switch.
- The EC11 push is electrically at `(2,3)` but is physically placed to the right of the `-` key.

See [docs/layout.md](docs/layout.md) and [docs/layout.svg](docs/layout.svg).

## Features (planned)

- RMK 0.9.x, BLE-only (no USB), 3 BLE profiles
- Vial host protocol over BLE
- 6 layers: L0 base numpad, L1 function layer (`MO(1)`), L2–L5 reserved
- EC11: 30 detents / 15 pulses, clockwise = volume up
- EC11 push: toggle OLED on/off
- OLED: 3 BLE channels, current channel inverted, bonded channels marked; layer and battery percentage; no Caps Lock/WPM/modifier/sleep/RSSI
- OLED turns off after 30 s without key activity
- 2-hour idle sleep (`async_matrix`)
- LED1 blinks for 5 s at boot, then off; LED2 off
- Bring-up test: `P0.10` toggles at 1 Hz to verify the PMOS can fully cut RGB power

## Build and flash

TBD. Target: `thumbv7em-none-eabihf`, RMK 0.9.x, GitHub Actions producing `.hex` / `.elf`; flash with J-Link.

## License

TBD.
