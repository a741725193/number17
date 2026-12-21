#pragma once

#include <stdint.h>
#include <cormoran/rsr/custom.pb.h>
#include <cormoran/zmk/custom_settings/custom_settings.pb.h>
#include <cormoran/runtime_combo/runtime_combo.pb.h>
#include <cormoran/runtime_macro/runtime_macro.pb.h>
#include <cormoran/runtime-tapdance/runtime_tapdance.pb.h>
#include <zmk/settings/core.pb.h>

/* rpc_main dispatches exactly one request and finishes encoding it before
 * reading another. Only replies share storage. Notifications, transport
 * buffers and macro playback are independent and may run concurrently. */
union number17_reply {
    cormoran_rsr_Response cormoran_rsr;
    cormoran_zmk_custom_settings_Response cormoran_custom_settings;
    cormoran_runtime_combo_Response cormoran__runtime_combo;
    cormoran_runtime_macro_Response cormoran__runtime_macro;
    cormoran_runtime_tapdance_Response cormoran__runtime_tapdance;
    zmk_settings_Response zmk__settings;
};

extern union number17_reply number17_reply;
extern uintptr_t number17_reply_seq;
