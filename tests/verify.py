"""Check the board mapping and Intel HEX before publishing a SWD image."""
from pathlib import Path
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
dts = (ROOT / "boards/others/number17/number17.dts").read_text()
keymap = (ROOT / "config/number17.keymap").read_text()
positions = [(int(r), int(c)) for r, c in re.findall(r"RC\((\d),(\d)\)", dts)]
expected = {(r, c) for r in range(5) for c in range(4)} - {(4, 0), (4, 3)}
for edge in ("press", "release"):
    assert f"debounce-{edge}-ms = <4>;" in dts
assert len(positions) == dts.count("&key_physical_attrs") == 18
assert set(positions) == expected
layers = re.findall(r"^ +bindings = <([^>]+)>;", keymap, re.M)
assert len(layers) == 4
assert keymap.count("sensor-bindings = <&knob>;") == len(layers)
assert 'compatible = "zmk,behavior-runtime-sensor-rotate";' in keymap
assert "cw-binding = <&kp C_VOL_UP>;" in keymap and "ccw-binding = <&kp C_VOL_DN>;" in keymap
assert "triggers-per-rotation = <30>;" in dts
bindings = [[b.strip() for b in layer.split("&")[1:]] for layer in layers]
assert all(len(row) == 18 for row in bindings)
for rc, base, fn in [((2, 3), "kp C_MUTE", "kp C_MUTE"),
                     ((2, 2), "kp KP_N6", "debounce"),
                     ((4, 1), "kp KP_N0", "oled_time"),
                     ((4, 2), "kp KP_DOT", "sleep_time")]:
    i = positions.index(rc)
    assert (bindings[0][i], bindings[1][i]) == (base, fn)
assert "unlock_studio {" not in keymap and bindings[0][0] == "mo 1"
assert positions[0] == (0, 0)
assert bindings[0][1] == "kp KP_SLASH" and bindings[0][3] == "kp KP_MINUS"

if len(sys.argv) > 2:
    config = set(Path(sys.argv[2]).read_text().splitlines())
    for option in ("ZMK_STUDIO", "ZMK_STUDIO_TRANSPORT_BLE", "ZMK_STUDIO_LOCKING",
                   "ZMK_KEYMAP_SETTINGS_STORAGE", "ZMK_SLEEP", "EC11", "ZMK_BATTERY_REPORTING",
                   "ZMK_SETTINGS_RPC_STUDIO", "ZMK_CUSTOM_SETTINGS_STUDIO_RPC",
                   "ZMK_RUNTIME_MACRO_STUDIO_RPC", "ZMK_RUNTIME_TAPDANCE_STUDIO_RPC",
                   "ZMK_RUNTIME_COMBO_STUDIO_RPC", "ZMK_RUNTIME_SENSOR_ROTATE_STUDIO_RPC",
                   "ZMK_BEHAVIOR_LOCAL_IDS_IN_BINDINGS"):
        assert f"CONFIG_{option}=y" in config, option
    assert "CONFIG_ZMK_RUNTIME_TAPDANCE_MAX_TAPDANCES=6" in config
    assert "CONFIG_ZMK_RUNTIME_TAPDANCE_MAX_ACTIVE=4" in config
    assert "CONFIG_BT_MAX_PAIRED=3" in config
    assert "CONFIG_BT_BAS=y" in config
    assert "CONFIG_ZMK_BATTERY_VOLTAGE_DIVIDER=y" in config
    assert "CONFIG_ZMK_BATTERY_REPORTING_FETCH_MODE_STATE_OF_CHARGE=y" in config
    assert "CONFIG_ZMK_BATTERY_REPORT_INTERVAL=60" in config
    for p in ("MIN_INT=6", "MAX_INT=6", "LATENCY=15", "TIMEOUT=600"):
        assert "CONFIG_BT_PERIPHERAL_PREF_" + p in config
    assert "CONFIG_BT_GAP_AUTO_UPDATE_CONN_PARAMS=y" not in config
    assert "CONFIG_ZMK_STUDIO_TRANSPORT_BLE_PREF_LATENCY=0" in config
    assert "CONFIG_ZMK_STUDIO_LOCK_BLE_DIRECT_ADVERTISING_ON_UNLOCK=y" in config
    assert "CONFIG_ZMK_STUDIO_LOCK_IDLE_TIMEOUT_SEC=600" in config
    assert "CONFIG_ZMK_STUDIO_LOCK_ON_DISCONNECT=y" in config
    assert "CONFIG_ZMK_KSCAN_MATRIX_POLLING=y" not in config

image = {}
base = 0
eof = False
for line in Path(sys.argv[1]).read_text().splitlines():
    assert not eof and line.startswith(":")
    record = bytes.fromhex(line[1:])
    size, offset, kind = struct.unpack(">BHB", record[:4])
    assert size + 5 == len(record) and sum(record) % 256 == 0
    data = record[4:-1]
    if kind == 0:
        for i, value in enumerate(data, base + offset):
            assert i < 0x70000 and i not in image, hex(i)
            image[i] = value
    elif kind == 1:
        eof = True
    elif kind in (2, 4):
        base = int.from_bytes(data, "big") << (4 if kind == 2 else 16)
    else:
        assert kind in (3, 5)
assert eof
# The website discovers editors by the exact subsystem IDs and behavior names.
# Check the linked firmware, not only Kconfig, for missing registrations.
rom = bytes(image.get(i, 0xff) for i in range(max(image) + 1))
for name in ("zmk__settings", "cormoran_custom_settings", "debounce_ms",
             "cormoran__runtime_macro", "cormoran__runtime_tapdance",
             "cormoran__runtime_combo", "cormoran_rsr", "Runtime Macro", "Runtime Tap Dance"):
    assert name.encode() + bytes([0]) in rom, name
print("DYA: six subsystem identifiers including rotary encoder, debounce setting and both runtime behaviors present")
sp, reset = struct.unpack("<II", bytes(image[i] for i in range(8)))
assert 0x20000000 < sp <= 0x20010000
assert reset & 1 and (reset & ~1) in image
print(f"4 layers x 18 positions, HEX verified, last flash byte {max(image):#x}, reset {reset:#x}")
