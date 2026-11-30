#pragma once
#include <stdint.h>
typedef struct { const void *event; } zmk_event_t;
struct zmk_listener { int (*callback)(const zmk_event_t *); };
enum { ZMK_EV_EVENT_BUBBLE = 0, ZMK_EV_EVENT_HANDLED = 1, ZMK_EV_EVENT_CAPTURED = 2 };
#define ZMK_LISTENER(mod, cb) const struct zmk_listener zmk_listener_##mod = {.callback = cb};
#define ZMK_SUBSCRIPTION(mod, ev)
#define ZMK_EVENT_RAISE_AFTER(ev, mod) test_raise_after(&(ev).data, #mod)
