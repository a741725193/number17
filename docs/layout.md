# numpad17 layout

## Electrical matrix (5 × 4, COL2ROW)

```
         COL0          COL1        COL2        COL3
      ┌─────────────┬───────────┬───────────┬─────────────┐
ROW0  │ MO(1)       │ /         │ *         │ -           │
      ├─────────────┼───────────┼───────────┼─────────────┤
ROW1  │ 7           │ 8         │ 9         │ +  (1,3)    │
      ├─────────────┼───────────┼───────────┼─────────────┤
ROW2  │ 4           │ 5         │ 6         │ EC11 (2,3)  │
      ├─────────────┼───────────┼───────────┼─────────────┤
ROW3  │ 1           │ 2         │ 3         │ Enter (3,3) │
      ├─────────────┼───────────┼───────────┼─────────────┤
ROW4  │ (4,0)       │ 0 (4,1)   │ . (4,2)   │ (4,3)       │
      └─────────────┴───────────┴───────────┴─────────────┘
```

- `(4,0)` has no switch (under the left half of the 2U `0` keycap).
- `(4,1)` is the `0` switch.
- `(4,2)` is `.`.
- `(4,3)` has no switch (under the lower half of the 2U `Enter` keycap).
- `+` is 2U tall; its switch is `(1,3)`.
- `Enter` is 2U tall; its switch is `(3,3)`.
- `EC11 push` is electrically `(2,3)`, but is drawn physically to the right of `-`.

## Visual layout (what Vial shows)

```
        ┌───────┬─────┬─────┬─────┐   ┌──────────┐
        │ MO(1) │  /  │  *  │  -  │   │ EC11 按下│
        ├───────┼─────┼─────┼─────┤   └──────────┘
        │   7   │  8  │  9  │  +  │
        ├───────┼─────┼─────┤     │
        │   4   │  5  │  6  │ 2U  │
        ├───────┼─────┼─────┼─────┤
        │   1   │  2  │  3  │Enter│
        ├───────┴─────┼─────┤ 2U  │
        │     0 2U    │  .  │     │
        └─────────────┴─────┘
```

## Layer snapshots

### L0 — base numpad

```
MO(1)   /        *        -
7       8        9        + (2U tall)
4       5        6
1       2        3        Enter (2U tall)
0 (2U wide)      .
```

EC11 rotate = volume up/down; EC11 push = MUTE (`AudioMute`).

### L1 — function layer (hold MO(1))

```
_t      PrevTrack  NextTrack  PlayPause    EC11: Mute
NumLock Tab        Delete     Backspace (2U tall)
Calculator MyComputer Mute
BT0     BT1        BT2        BT_CLEAR (2U tall)
OLED_TIME (2U wide) SLEEP_TIME
```

`_` = transparent (passes the L0 key through). The 2U `0` position holds `OLED_TIME`,
and the `.` position holds `SLEEP_TIME`. Detailed descriptions and key diagram:
[manual.md](manual.md) / [manual_keymap.svg](manual_keymap.svg).

### L2–L5

Reserved / empty.

When NumLock is off, the host OS maps keypad keycodes to navigation keys; no dedicated navigation layer is needed.
