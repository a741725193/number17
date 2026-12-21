#!/bin/sh
# Run from the west workspace, using the same integrator as the firmware.
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/zephyr/sys"
printf '#define BIT_MASK(n) ((1U << (n)) - 1U)\n' > "$tmp/zephyr/sys/util.h"
cc -std=c11 -I"$tmp" -Izmk/app/module/include -Inumber17/firmware \
   number17/tests/preferences.c number17/firmware/debounce.c \
   zmk/app/module/lib/zmk_debounce/debounce.c -Wl,--wrap=zmk_debounce_update \
   -o "$tmp/check"
"$tmp/check"
cc -std=c11 -Wall -Wextra -Werror -Inumber17/firmware number17/tests/battery.c -o "$tmp/battery"
"$tmp/battery"
sed -n '/^static atomic_t debounce_ms/,/^static int release(/{ /^static int release(/!p; }' number17/firmware/settings.c > "$tmp/debounce_handler.inc"
cc -std=c11 -I"$tmp" -Inumber17/firmware number17/tests/studio_debounce.c -o "$tmp/studio_debounce"
"$tmp/studio_debounce"
