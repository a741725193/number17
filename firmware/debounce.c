#include <zmk/debounce.h>
#include "preferences.h"

/* The only ZMK debouncer on this board is the GPIO matrix. Keep ZMK's
 * integrator and scan timing. Substitute both thresholds for each sample. */
void __real_zmk_debounce_update(struct zmk_debounce_state *, bool, int,
                                const struct zmk_debounce_config *);

void __wrap_zmk_debounce_update(struct zmk_debounce_state *state, bool active, int elapsed_ms,
                                const struct zmk_debounce_config *defaults) {
    const uint8_t ms = number17_debounce_ms();
    const struct zmk_debounce_config config = {
        .debounce_press_ms = ms,
        .debounce_release_ms = ms,
    };
    __real_zmk_debounce_update(state, active, elapsed_ms, &config);
}
