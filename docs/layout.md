# number17 layout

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

- `(4,0)` has no switch; it is under the left half of the 2U `0` keycap.
- `(4,1)` is the `0` switch.
- `(4,2)` is `.`.
- `(4,3)` has no switch; it is under the lower half of the 2U `Enter` keycap.
- `+` is 2U tall; its switch is `(1,3)`.
- `Enter` is 2U tall; its switch is `(3,3)`.
- `EC11 push` is electrically `(2,3)`, but is drawn to the right of `-`.

## Visual layout (what Vial should show)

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
        └─────────────┴─────┴─────┘
```

The `0` key is 2U wide; its switch is in the right half `(4,1)`, so the cap is drawn extending left from `(4,1)`.

## `keyboard.toml` layout snippet (draft)

```toml
[layout]
rows = 5
cols = 4
map = """
(0,0) (0,1) (0,2) (0,3) (2,3)
(1,0) (1,1) (1,2) (1,3,@2u_tall)
(2,0) (2,1) (2,2)
(3,0) (3,1) (3,2) (3,3,@2u_tall)
(4,1,@zero_2u_left) (4,2)
"""

[layout.shapes]
# 2U wide, extending left from the switch at (4,1)
zero_2u_left = { w = 2.0, x = -1.0 }
```

The keymap `keys` strings follow this map order (18 entries):

```
MO(1) / * - <EC11 push>
7 8 9 +
4 5 6
1 2 3 Enter
0 .
```

## Layer plan

| Layer | Purpose |
|---|---|
| L0 | Base numpad; top-left `MO(1)` |
| L1 | Function layer; `NumLock` on the `0` position `(4,1)` |
| L2–L5 | Reserved / empty |

When NumLock is off, the host OS maps the keypad keycodes to navigation keys; no dedicated navigation layer is needed.
