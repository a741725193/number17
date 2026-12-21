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
# Compile the same layout with both the page renderer and full-frame reference.
sed -n '/^static uint8_t packet/,/^} view;/p; /^static const uint8_t font/,/^\/\* Read negotiated/{ /^\/\* Read negotiated/!p; }; /^static void draw_page/,/^}/p' number17/firmware/panel.c > "$tmp/panel.inc"
printf 'static uint8_t reference[4][128];\n' >> "$tmp/panel.inc"
sed -n '/^static void rect/,/^\/\* Read negotiated/{ /^\/\* Read negotiated/!p; }; /^static void draw_page/,/^}/p' number17/firmware/panel.c |
    sed -e 's/static void draw_page(int page)/static void reference_draw(void)/' \
        -e 's/left = page \* 8;/memset(reference, 0, sizeof(reference));/' \
        -e '/packet/d' -e 's/MAX(x, left)/x/g;s/MIN(x + width, left + 8)/x + width/g' \
        -e 's/MAX(0, left - x)/0/g;s/MIN(5, left + 8 - x)/5/g' \
        -e 's/rect(/ref_rect(/g;s/line(/ref_line(/g;s/text(/ref_text(/g' \
        -e 's/pixel(\([^,]*\), \([^)]*\));/reference[(\1) \/ 8][\2] ^= BIT((\1) % 8);/g' >> "$tmp/panel.inc"
cc -std=c11 -I"$tmp" -Inumber17/firmware number17/tests/panel.c -o "$tmp/panel"
"$tmp/panel"
mkdir -p "$tmp/src/runtime_tapdance"
cp zmk-feature-runtime-tapdance/src/runtime_tapdance/runtime_tapdance.c "$tmp/src/runtime_tapdance/"
git -C "$tmp" apply --ignore-space-change "$PWD/number17/patches/tapdance.patch"
sed -n '/^static int refresh_next_id(/,/^}/p' "$tmp/src/runtime_tapdance/runtime_tapdance.c" > "$tmp/tapdance_ids.inc"
cc -std=c11 -I"$tmp" number17/tests/tapdance_ids.c -o "$tmp/tapdance_ids"
"$tmp/tapdance_ids"
sed -n '/^struct link_memory {/,/^int number17_link_result(/{ /^int number17_link_result(/!p; }' number17/firmware/link.c > "$tmp/memory.inc"
cc -std=c11 -Inumber17/firmware -I"$tmp" number17/tests/link_memory.c -o "$tmp/link_memory"
"$tmp/link_memory"
