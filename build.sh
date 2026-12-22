#!/bin/sh
# Run from the west workspace, with this repository at ./number17.
set -eu
patch="$PWD/number17/patches/advertising.patch"
git -C zmk apply --ignore-space-change --check "$patch"
git -C zmk apply --ignore-space-change "$patch"
tmp=$(mktemp -d)
trap 'git -C zmk apply --ignore-space-change -R "$patch"; rm -rf "$tmp"' EXIT
sed -n '/^static void web_refresh(struct k_work \*work);/,/^int zmk_ble_set_directed_advertising(/p; /^int zmk_ble_set_directed_advertising(/,/^}/ { /^int zmk_ble_set_directed_advertising(/!p; }' zmk/app/src/ble.c > "$tmp/web_adv.inc"
cc -std=c11 -I"$tmp" -Inumber17/firmware number17/tests/web_adv.c -o "$tmp/web_adv"
"$tmp/web_adv"
sed -n '/^void activity_work_handler(/,/^}/p' zmk/app/src/activity.c > "$tmp/activity_handler.inc"
cc -std=c11 -I"$tmp" -Inumber17/firmware number17/tests/studio_timeout.c -o "$tmp/studio_timeout"
"$tmp/studio_timeout"
sed -n '/^#define ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER(/,/^$/p' zmk/app/include/zmk/studio/custom.h > "$tmp/reply_macro.inc"
cc -std=c11 -I"$tmp" number17/tests/replies.c -o "$tmp/replies"
"$tmp/replies"
python3 number17/scripts/build_studio.py west build -s zmk/app -b number17 -d build -- \
    -DZMK_CONFIG="$PWD/number17/config" -DZMK_EXTRA_MODULES="$PWD/number17"
grep -E '0x[0-9a-f]+ +__wrap_zmk_debounce_update' build/zephyr/zmk.map
grep -E '0x[0-9a-f]+ +__wrap_mv_to_pct_linear_interpolation' build/zephyr/zmk.map
python3 number17/scripts/ram.py build/zephyr/zmk.elf
cp build/zephyr/zmk.hex number17-zmk.hex
