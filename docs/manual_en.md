# numpad17 User Manual

> Product name: **numpad17**  
> Hardware: nRF52832 Bluetooth numpad, 17 keys + EC11 rotary encoder (with push switch) + 0.91" OLED status display  
> Connection: BLE (Bluetooth Low Energy), 3 Bluetooth channels (BT0 / BT1 / BT2)  
> GitHub: <https://github.com/a741725193/number17>

---

## 1. Power Switch and Power Supply

- **The battery switch is on the side of the keyboard**:
  - Slide **down** = **ON**
  - Slide **up** = **OFF**
- Battery: 3.7 V Li-ion battery (about 4.2 V when fully charged).
- After power-on:
  - The OLED lights up and shows the status page;
  - **LED1** blinks rapidly for about 5 seconds (power-on indication), then turns off;
  - LED2 is unused and stays off.

---

## 2. Key Layout Diagram

![numpad17 L0 / L1 key layout](manual_keymap_en.svg)

> You can also open [manual_keymap_en.svg](manual_keymap_en.svg) directly to view the full-size diagram.

---

## 3. Key Functions

### 3.1 L0 Base Layer (Default)

| Physical key | Function |
|---|---|
| Top-left `MO(1)` | Hold to enter the L1 function layer; release to return to L0 |
| `/`, `*`, `-` | Keypad divide, multiply, subtract (`KpSlash` / `KpAsterisk` / `KpMinus`) |
| `7`, `8`, `9`, `+` | Keypad 7 / 8 / 9 / plus |
| `4`, `5`, `6` | Keypad 4 / 5 / 6 |
| `1`, `2`, `3`, `Enter` | Keypad 1 / 2 / 3 / Enter |
| `0` (2U wide) | Digit `0` (`Kp0`) |
| `.` | Decimal point (`KpDot`) |
| EC11 rotate | Clockwise = volume up, counter-clockwise = volume down |
| EC11 push | Mute (`AudioMute`) |

> To type numbers, make sure NumLock is enabled on the computer; otherwise the system will treat the keypad as navigation keys.

### 3.2 L1 Function Layer (hold the top-left `MO(1)`)

| Position (corresponds to L0 key) | Function | Vial / RMK keycode |
|---|---|---|
| `/` above 8 | Previous track | `MediaPrevTrack` |
| `*` above 9 | Next track | `MediaNextTrack` |
| `-` | Play / Pause | `MediaPlayPause` |
| EC11 push | Mute (same as L0) | `AudioMute` |
| `7` | NumLock | `NumLock` |
| `8` | Tab | `Tab` |
| `9` | Delete | `Delete` |
| `+` (2U tall) | Backspace | `Backspace` |
| `4` | Open Calculator | `Calculator` |
| `5` | Open My Computer / File Explorer | `MyComputer` |
| `6` | Cycle key debounce time | `DEBOUNCE_TIME` (`user!(8)`) |
| `1` | Switch to Bluetooth channel 0 | `BT0` (`user!(0)`) |
| `2` | Switch to Bluetooth channel 1 | `BT1` (`user!(1)`) |
| `3` | Switch to Bluetooth channel 2 | `BT2` (`user!(2)`) |
| `Enter` (2U tall) | Clear pairing for the current Bluetooth channel | `BT_CLEAR` (`user!(5)`) |
| `0` (2U wide) | Cycle OLED screen-off time | `OLED_TIME` (`user!(7)`) |
| `.` | Cycle sleep time | `SLEEP_TIME` (`user!(6)`) |

All 17 physical keys have defined functions on L1; positions without switches pass through.

---

## 4. OLED Display Reference

The screen is a 0.91" 128×32 SSD1306 mounted vertically, with a 32×128 logical canvas. The main status page, from top to bottom:

```
      CONN
      0  1  2
      ─  ─
        L0
      ─────
       82%
      ─────
      SLEEP
        1h
       OLED
       10m
        DEB
        8ms
  ─────────────
      NLOCK
  ─────────────
```

### 4.1 Top Bluetooth Area

| Display | Meaning |
|---|---|
| `CONN` | Current channel is connected to a host (Connected; shown directly at the top) |
| `ADV` | Current channel is advertising and waiting for a host connection (Advertising) |
| `OFF` | Bluetooth is not connected/advertising (disconnected, switching channels, or sleeping) |
| `0` `1` `2` | Three Bluetooth channels, corresponding to BT0 / BT1 / BT2 |
| Digit with an inverted block | The Bluetooth channel currently in use |
| Horizontal line below a digit | This channel has been paired/bonded with a host; other channels with saved pairing also show a line |
| No line below a digit | This channel has not been paired |

For example, if the current channel is 0 and channels 0 and 1 are paired: `0` is shown with an inverted block and a line below it, `1` also has a line below it, and `2` has no line.

### 4.2 Layer / Battery

| Display | Meaning |
|---|---|
| `L0` ~ `L5` | Currently active layer (default L0; L1 while holding MO(1)) |
| Line below `L0` | Layer display separator |
| `82%` | Remaining battery percentage; shows `--%` before the first sample |
| Line below `82%` | Battery display separator |

### 4.3 Time & Debounce Settings

| Display | Meaning |
|---|---|
| `SLEEP` + `1h` ~ `9h` | Idle auto-sleep time, default `1h` (1 hour); press `L1 + .` to add 1 hour and wrap around |
| `OLED` + `1m` / `10m` / … / `90m` | Idle auto screen-off time, default `10m` (10 minutes); press `L1 + 0` to cycle |
| `DEB` + `1ms` ~ `25ms` | Key debounce time, default `8ms`; press `L1 + 6` (`DEBOUNCE_TIME`) to add 1 ms and cycle, wrapping from 25 ms back to 1 ms |
| Value inverted for about 1.5 seconds | The setting was just changed via `SLEEP_TIME` / `OLED_TIME` / `DEBOUNCE_TIME` and will be saved to the keyboard automatically |

### 4.4 Debounce Time (DEB) and Switch Performance Testing

- The `DEB` module on the screen shows the current key debounce time in `ms`; the default is `8ms`, adjustable from `1ms` to `25ms`.
- Debounce filters contact bounce when a mechanical switch closes or opens. A lower value gives faster key response; a higher value tolerates more contact bounce.
- **Better mechanical switch performance allows a lower debounce value**: new or healthy switches usually have clean contacts and stable return, so lower values such as 2–7 ms can be tried for faster response.
- **Older or worn switches can use a higher debounce value**: switches with oxidized contacts or fatigued springs are more prone to double typing, chatter, jitter, or false triggers; increasing the value to 10–25 ms can help filter the bounce.
- **Switch performance testing**: adjust the debounce value step by step from low to high and test the keys, watching for chatter, double triggers, missed presses, or occasional non-responses to roughly evaluate switch contact condition and consistency; it can also be used to compare different switches.
- Note: lower or higher is not always better; choose a balance between response speed and stability for the actual switch condition. If a key chatters, try increasing debounce first.

### 4.5 Bottom NLOCK

| Display | Meaning |
|---|---|
| `NLOCK` normal display (lines above and below) | NumLock is currently **off** on the host |
| `NLOCK` entire bar inverted (black text on white) | NumLock is currently **on** on the host (follows the computer's NumLock state) |

### 4.6 Screen-Off and Wake Behavior

- Any key press or EC11 rotation/press counts as activity and **lights the screen and resets both timers**.
- After `OLED_TIME` (default 10 minutes) without activity, the OLED turns off and the screen goes black (the keyboard and Bluetooth still work).
- The **first key pressed while the screen is off is sent normally**, and the screen turns back on and resets the timers.
- After `SLEEP_TIME` (default 1 hour) without activity, the keyboard enters sleep and the OLED turns off; press any key to wake it and light the screen.
- When not connected to a host, advertising continues for **10 minutes**; if no host connects within 10 minutes, advertising stops and the keyboard enters sleep automatically. Press any key to wake it and resume advertising.

---

## 5. Special Keycodes (Vial Custom Keys)

The following keycodes are available in Vial's **CUSTOM** area and can be bound to L1 or any other layer:

| Display name | Keycode number | Function |
|---|---|---|
| `BT0` | `user!(0)` | Switch to Bluetooth channel 0 |
| `BT1` | `user!(1)` | Switch to Bluetooth channel 1 |
| `BT2` | `user!(2)` | Switch to Bluetooth channel 2 |
| `BT_NEXT` | `user!(3)` | Switch to the next Bluetooth channel |
| `BT_PREV` | `user!(4)` | Switch to the previous Bluetooth channel |
| `BT_CLEAR` | `user!(5)` | Clear pairing for the current Bluetooth channel and restart advertising (re-pair on the host) |
| `SLEEP_TIME` | `user!(6)` | Cycle sleep time: 1–9 hours (default 1h) |
| `OLED_TIME` | `user!(7)` | Cycle screen-off time: 1 / 10 / 20 / … / 90 minutes (default 10m) |
| `DEBOUNCE_TIME` | `user!(8)` | Cycle key debounce time: 1–25 ms (default 8 ms, +1 ms per press, wraps) |

Notes:

- `BT0/BT1/BT2` switch directly to the corresponding channel; if that channel has no saved pairing, it stays in `ADV` advertising state waiting for a host connection.
- `BT_CLEAR` clears the saved pairing for the current channel; the line under that channel on the OLED disappears, and you need to pair again in the system Bluetooth settings.
- Changes to `SLEEP_TIME` and `OLED_TIME` take effect immediately and are **saved across power loss**, so the settings are kept after the next power-on.
- `DEBOUNCE_TIME` takes effect immediately and is **saved across power loss**; each press adds 1 ms and wraps from 25 ms back to 1 ms (default 8 ms).
- `BT_NEXT` / `BT_PREV` are not assigned to any physical key on L1 by default; you can bind them in Vial as needed.

---

## 6. Remapping and Configuration (Vial)

### Web Remapping (Recommended)

1. Open the following in a desktop browser (Chrome / Edge recommended; WebHID support required):  
   **<https://vial.rocks/>**  
   Note: When using Vial Web, **Hardware Acceleration** must be enabled in the browser settings; otherwise the Vial page may fail to open properly.
2. After connecting the keyboard to the computer via Bluetooth, turn on the battery switch on the side of the keyboard (slide down);
3. Click **Connect** on the page and select **numpad17**;
4. Once connected, you can remap visually:
   - Edit keys on each layer (L0 / L1 / …);
   - Assign Vial custom keys (`BT0` / `SLEEP_TIME` / `OLED_TIME`, etc.);
   - Configure macros, Tap Dance, Combo, Fork, etc.;
   - Changes are saved to the keyboard automatically.
5. If the web version cannot connect or asks you to unlock, download the desktop Vial app:  
   <https://github.com/vial-kb/vial-gui/releases>

> Note: After flashing a new firmware version, the keymap/settings saved in the keyboard may be reset to defaults; reconfigure them in Vial if needed.

---

## 7. Firmware and Flashing

- GitHub repository: <https://github.com/a741725193/number17>
- Firmware files:
  - Main firmware: **`numpad17.hex`** / `numpad17.bin`
- Flashing method: Use a **J-Link OB** or **J-Link V9 / V10** probe to flash `numpad17.hex` to the nRF52832 via SWD.
- Flashing header: Located **next to the `0` key**; it is a **4-pin, 2.54 mm pitch** through-hole header.
  - From bottom to top: **GND, SWCLK, SWDIO, VCC**.
  - The **square pin hole is GND**; the other pins can be identified in this order.
- Current configuration:
  - 6 layers (L0 base, L1 function, L2–L5 reserved)
  - 3 Bluetooth channels
  - Matrix debounce default 8 ms (adjustable 1–25 ms via `DEBOUNCE_TIME`)
  - Macro space 256 bytes, Tap Dance 16 entries, Fork 4 entries
  - Advertising timeout 10 minutes; sleep/screen-off times are adjustable and saved across power loss

---

## 8. FAQ

**Q1: The screen does not light up after turning the switch on?**  
Make sure the side battery switch is slid **down** (ON) and the battery has charge. Press any key to check whether the screen is simply in auto screen-off; check charging/battery voltage.

**Q2: The computer cannot find numpad17?**  
Press any key to wake the keyboard. If the keyboard is in sleep or advertising-timeout state, pressing any key will resume advertising. You can also press `L1 + 1/2/3` to switch channels and search again.

**Q3: Keys do not respond?**  
Make sure the computer is connected to numpad17 via Bluetooth and check the system NumLock state. Press `L1 + 7` to toggle NumLock and see whether `NLOCK` at the bottom of the screen changes.

**Q4: How do I unpair/clear the computer pairing?**  
Hold `MO(1)` and press `Enter` (`BT_CLEAR`); the line under the current channel disappears. Then remove the old device in the computer's Bluetooth settings and pair again.

**Q5: How do I adjust the screen-off / sleep time?**  
Hold `MO(1)` and press `0` (`OLED_TIME`) or `.` (`SLEEP_TIME`); the corresponding value on the screen is inverted for about 1.5 seconds, indicating that the new setting has been applied and saved.

**Q6: The screen is black but the keys still work?**  
This only means the screen has turned off automatically after `OLED_TIME`; press any key to light it immediately. This is normal power-saving behavior.

**Q7: How long before advertising stops when not connected?**  
After 10 minutes of advertising without a host connection, the keyboard enters sleep automatically; press any key to wake it.
