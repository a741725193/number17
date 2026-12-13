# number17 — decisions and open questions

## Confirmed

- Keyboard/product name: `numpad17`; repository: `number17`.
- MCU: nRF52832, 512 KB flash / 64 KB RAM.
- Matrix: 5 rows × 4 columns, COL2ROW.
- EC11: 30 detents / 15 pulses, `resolution = 2`; clockwise = volume up.
- EC11 push: toggle OLED on/off (no other key function).
- `0` switch is at `(4,1)`; the 2U cap covers `(4,0)–(4,1)`.
- `+` switch is at `(1,3)`; 2U tall.
- `Enter` switch is at `(3,3)`; 2U tall.
- `(4,3)` has no switch; `(4,0)` has no switch.
- Top-left `(0,0)` = `MO(1)`; L1 `NumLock` is on the `0` position `(4,1)`.
- 6 layers: L0 base numpad, L1 function, L2–L5 reserved/empty.
- OLED: 0.91" 128×32 SSD1306, I2C, vertical, no reset pin.
- OLED off after 30 s without key activity.
- OLED displays 3 BLE channels, current channel inverted, bonded channels circled; layer and battery percentage; no Caps Lock/WPM/modifier/sleep/RSSI.
- BLE channel display: **Plan B** — small RMK patch/fork to expose per-profile bond status.
- Battery: 4.2 V Li-ion, 806 K / 2 M divider on `P0.02`, RMK default curve.
- RGB: not populated for now. Bring-up test: `P0.10` toggles at 1 Hz to verify PMOS can cut RGB power.
- LED1: blink 2 Hz for 5 s at boot, then off. LED2: off.
- DCDC enabled (10 µH inductor); 32 MHz and 32.768 kHz external crystals.
- SWD exposed; J-Link; flash `.hex`.
- Repository public under `a741725193/number17`.
- License: MIT OR Apache-2.0.
- BLE channel display Plan B approved; a public RMK fork/patch under `a741725193` is acceptable.
- L1 function keymap is deferred; only `NumLock` on the `0` position for now.
- EC11 press only toggles the OLED; no other key action.

## Open

- PMOS test result: does RGB V+ drop to 0 V?
- OLED rotation: 90° or 270°.
- Public RMK fork under `a741725193` for the BLE profile-status patch (approved, not created yet).
- L1 function keymap details (deferred).
- Whether GitHub Actions should also produce `.uf2` (only useful with a bootloader).
- If flash is tight: reduce storage from 16 to 8 sectors (needs approval).
- Confirm 32.768 kHz crystal is on P0.00/P0.01.
