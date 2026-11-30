#pragma once
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <zmk/event_manager.h>
#define ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL UINT8_MAX
struct zmk_position_state_changed { uint8_t source; uint32_t position; bool state; int64_t timestamp; };
struct zmk_position_state_changed_event { zmk_event_t header; struct zmk_position_state_changed data; };
extern const char zmk_event_zmk_position_state_changed;
static inline const struct zmk_position_state_changed *as_zmk_position_state_changed(const zmk_event_t *eh) {
    return eh->event == &zmk_event_zmk_position_state_changed
        ? &((const struct zmk_position_state_changed_event *)eh)->data : 0;
}
static inline struct zmk_position_state_changed_event
copy_raised_zmk_position_state_changed(const struct zmk_position_state_changed *ev) {
    const char *base = (const char *)ev - offsetof(struct zmk_position_state_changed_event, data);
    return *(const struct zmk_position_state_changed_event *)base;
}
int test_raise_after(struct zmk_position_state_changed *ev, const char *listener);
