#!/bin/sh
# Run from the west workspace, with this repository at ./number17.
set -eu
patch="$PWD/number17/patches/advertising.patch"
git -C zmk apply --ignore-space-change --check "$patch"
git -C zmk apply --ignore-space-change "$patch"
trap 'git -C zmk apply --ignore-space-change -R "$patch"' EXIT
west build -s zmk/app -b number17 -d build -- \
    -DZMK_CONFIG="$PWD/number17/config" -DZMK_EXTRA_MODULES="$PWD/number17"
grep -E '0x[0-9a-f]+ +__wrap_zmk_debounce_update' build/zephyr/zmk.map
cp build/zephyr/zmk.hex number17-zmk.hex
