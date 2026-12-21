/* Run the patched allocation/encoding macro with two differently sized mock
 * messages. Exercise repeated nanopb sizing, initialization and stale callbacks. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef int pb_ostream_t;
typedef int pb_field_t;
typedef struct {
    struct { bool (*encode)(pb_ostream_t *, const pb_field_t *, void *const *); } funcs;
    void *arg;
} pb_callback_t;
typedef struct { int value; } first;
typedef struct { int value, extra; } second;
#define first_fields 1
#define second_fields 2
#define first_init_zero {0}
#define second_init_zero {0}
#define LOG_DBG(...)
static union { first a; second b; } number17_reply;
static uintptr_t number17_reply_seq;
static bool zmk_rpc_custom_subsystem_encode_response_payload(int *out, const int *field,
                                                             int tag, const void *msg) {
    assert(tag == *field);
    *out = *(const int *)msg;
    return true;
}
#include "reply_macro.inc"
ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER(a, first)
ZMK_RPC_CUSTOM_SUBSYSTEM_RESPONSE_BUFFER(b, second)

int main(void) {
    int out, a = 1, b = 2;
    for (int i = 1; i <= 1000; i++) {
        pb_callback_t ca, cb;
        first *p = zmk_rpc_custom_subsystem_response_buffer_allocate_a(&ca);
        assert(p->value == 0);
        p->value = i;
        assert(ca.funcs.encode(&out, &a, &ca.arg) && out == i);
        assert(ca.funcs.encode(&out, &a, &ca.arg) && out == i);
        second *q = zmk_rpc_custom_subsystem_response_buffer_allocate_b(&cb);
        assert(q->value == 0 && q->extra == 0);
        q->value = -i;
        q->extra = i;
        assert(!ca.funcs.encode(&out, &a, &ca.arg));
        assert(cb.funcs.encode(&out, &b, &cb.arg) && out == -i);
    }
    puts("DYA reply reuse: 1000 alternating request pairs passed");
}
