/* Drives split_order_delay.c with a manual clock and records what the keymap sees. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/split_order_delay.c"

int64_t test_now;
const char zmk_event_zmk_position_state_changed;
static struct { uint8_t source; uint32_t position; bool state; int64_t timestamp; } seen[64];
static int seen_count;

int test_raise_after(struct zmk_position_state_changed *ev, const char *listener) {
    assert(strcmp(listener, "saa_split_order") == 0);
    seen[seen_count].source = ev->source;
    seen[seen_count].position = ev->position;
    seen[seen_count].state = ev->state;
    seen[seen_count].timestamp = ev->timestamp;
    seen_count++;
    return 0;
}

/* What the event manager does: offer the event to this listener first. */
static void raise(uint8_t source, uint32_t position, bool state) {
    struct zmk_position_state_changed_event ev = {
        .header = {.event = &zmk_event_zmk_position_state_changed},
        .data = {.source = source, .position = position, .state = state, .timestamp = test_now}};
    int ret = zmk_listener_saa_split_order.callback(&ev.header);
    if (ret == ZMK_EV_EVENT_BUBBLE) test_raise_after(&ev.data, "saa_split_order");
    else assert(ret == ZMK_EV_EVENT_CAPTURED && source == ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL);
}

/* Advance the clock and run the work item whenever it falls due. */
static void advance(int64_t to) {
    while (release_work.at >= 0 && release_work.at <= to) {
        test_now = release_work.at > test_now ? release_work.at : test_now;
        release_work.at = -1;
        release_work.handler(&release_work.work);
    }
    test_now = to;
}

#define LOCAL ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL
#define EXPECT(i, src, pos, st) assert(seen[i].source == (src) && seen[i].position == (pos) && seen[i].state == (st))

int main(void) {
    assert(DELAY_MS == 10);

    /* "ta" on the left (peripheral 0), "i" on the right (local).
     * Physical order: a at 0 ms, i at 4 ms. a reaches the central at 9 ms. */
    test_now = 4; raise(LOCAL, 40, true);       /* i down (right, local) */
    advance(9);  raise(0, 13, true);            /* a down arrives from the left */
    assert(seen_count == 1); EXPECT(0, 0, 13, true);
    advance(13); assert(seen_count == 1);       /* i still held */
    advance(14); assert(seen_count == 2); EXPECT(1, LOCAL, 40, true);
    assert(seen[1].timestamp == 14);

    /* Local press and release stay in order and keep the same delay. */
    test_now = 20; raise(LOCAL, 41, true);
    test_now = 22; raise(LOCAL, 41, false);
    advance(29); assert(seen_count == 2);
    advance(30); assert(seen_count == 3); EXPECT(2, LOCAL, 41, true);
    advance(31); assert(seen_count == 3);
    advance(32); assert(seen_count == 4); EXPECT(3, LOCAL, 41, false);
    assert(release_work.at == -1 || count == 0);

    /* A burst larger than the queue: nothing is dropped and order holds. */
    test_now = 100;
    for (int i = 0; i < DEPTH + 5; i++) raise(LOCAL, (uint32_t)i, i % 2 == 0);
    assert(seen_count == 4 + 5);
    advance(200);
    assert(seen_count == 4 + DEPTH + 5);
    for (int i = 0; i < DEPTH + 5; i++) EXPECT(4 + i, LOCAL, (uint32_t)i, i % 2 == 0);
    for (int i = 1; i < seen_count; i++) assert(seen[i].timestamp >= seen[i - 1].timestamp);
    assert(count == 0);

    puts("order delay harness: PASS");
    return 0;
}
