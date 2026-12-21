"""Build with nanopb storage sized for Number17, keeping DYA wire formats intact."""
from contextlib import ExitStack
from pathlib import Path
import re
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
config = dict(line.split("=", 1) for line in (root / "config/number17.conf").read_text().splitlines()
              if line.startswith("CONFIG_"))
combo_count = int(config["CONFIG_ZMK_RUNTIME_COMBO_MAX_COMBOS"])
combo_keys = int(config["CONFIG_ZMK_RUNTIME_COMBO_MAX_POSITIONS_PER_COMBO"])
macro_count = int(config["CONFIG_ZMK_RUNTIME_MACRO_COUNT"])
assert 1 <= combo_count <= 16 and 2 <= combo_keys <= 16 and 1 <= macro_count <= 16

# All settings registered by this board and the pinned modules use at most
# one range and no enumerated options. Stock nanopb allocates an 8x8 matrix
# inline in both the custom-settings response and notification buffers.
limits = {
    "custom-settings": {
        "SettingConstraintOptions.values": (8, 1),
        "SettingConstraintOptions.labels": (8, 1),
        "SettingMeta.constraints": (8, 1),
    },
    "runtime-combo": {
        "Combo.key_positions": (16, combo_keys),
        "SetComboRequest.key_positions": (16, combo_keys),
        "ListCombosResponse.combos": (16, combo_count),
    },
    "rsr": {
        "GetAllLayerBindingsResponse.bindings": (16, 4),
        "GetSensorsResponse.sensors": (10, 1),
    },
    "runtime-macro": {"ListMacrosResponse.macros": (16, macro_count)},
}


def build(command):
    with ExitStack() as cleanup:
        # Drop only the historical fixed-slot importer for the pinned module.
        # Restore the exact original file even on test or build failure.
        td = root.parent / "zmk-feature-runtime-tapdance"
        source = td / "src/runtime_tapdance/runtime_tapdance.c"
        patch = root / "patches/tapdance.patch"
        cleanup.callback(source.write_bytes, source.read_bytes())
        subprocess.run(["git", "apply", "--ignore-space-change", str(patch)], cwd=td, check=True)
        for module, fields in limits.items():
            if module == "rsr":
                path = root.parent / "zmk-behavior-runtime-sensor-rotate/proto/cormoran/rsr/custom.options"
            else:
                folder = root.parent / ("zmk-feature-" + module) / "proto"
                path, = folder.rglob(module.replace("-", "_") + ".options")
            original = path.read_bytes()
            data = original.decode("utf-8")
            for field, (old, new) in fields.items():
                pattern = rf"(?m)(^\S+\.{re.escape(field)}[ \t]+max_count:){old}\b"
                data, count = re.subn(pattern, rf"\g<1>{new}", data)
                if count != 1:
                    raise RuntimeError(f"Review nanopb options for {module}: {field}")
            cleanup.callback(path.write_bytes, original)
            path.write_bytes(data.encode("utf-8"))
        return subprocess.run(command).returncode


if __name__ == "__main__":
    sys.exit(build(sys.argv[1:]))
