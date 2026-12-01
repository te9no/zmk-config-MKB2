/* SPDX-License-Identifier: MIT */
/*
 * Keep cross-half key order on the split central.
 *
 * Keys from the other half arrive over the wireless split link several
 * milliseconds after they were pressed, while the central's own keys are
 * handled at once. When both hands type quickly, a later central key can
 * overtake an earlier peripheral key ("taiping" -> "tiaping").
 *
 * This listener holds every local key event for a fixed time, in arrival
 * order, so the peripheral key reaches the keymap first. Peripheral events
 * pass through untouched. It must be the first position listener, so that
 * combos, hold-taps and the keymap see the corrected order; CMake places this
 * source first and the build checks the subscription order.
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>

LOG_MODULE_REGISTER(saa_split_order, LOG_LEVEL_INF);

#define DELAY_MS CONFIG_SAA_SPLIT_ORDER_DELAY_MS
#define DEPTH 32

struct held {
    struct zmk_position_state_changed_event event;
    int64_t due;
};

static struct held queue[DEPTH];
static size_t head, count;
static struct k_spinlock lock;
extern const struct zmk_listener zmk_listener_saa_split_order;
static void release_due(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(release_work, release_due);

static bool pop(struct held *out, int64_t now, bool force) {
    bool popped = false;
    k_spinlock_key_t key = k_spin_lock(&lock);
    if (count && (force || queue[head].due <= now)) {
        *out = queue[head];
        head = (head + 1) % DEPTH;
        count--;
        popped = true;
    }
    k_spin_unlock(&lock, key);
    return popped;
}

#if defined(CONFIG_SAA_SPLIT_ORDER_LOG)
#define TRACE(fmt, ...) LOG_INF(fmt, ##__VA_ARGS__)
#else
#define TRACE(...)
#endif

static void deliver(struct held *item, int64_t now) {
    TRACE("out L p%u %s t=%lld", item->event.data.position, item->event.data.state ? "dn" : "up", now);
    /* Keep event timestamps monotonic in processing order for hold-tap timing. */
    item->event.data.timestamp = now;
    ZMK_EVENT_RAISE_AFTER(item->event, saa_split_order);
}

static void reschedule(void) {
    k_spinlock_key_t key = k_spin_lock(&lock);
    int64_t due = count ? queue[head].due : -1;
    k_spin_unlock(&lock, key);
    if (due >= 0) {
        k_work_reschedule(&release_work, K_TIMEOUT_ABS_MS(due));
    }
}

static void release_due(struct k_work *work) {
    ARG_UNUSED(work);
    struct held item;
    int64_t now = k_uptime_get();
    while (pop(&item, now, false)) {
        deliver(&item, now);
    }
    reschedule();
}

static int hold_local(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(eh);
    if (!ev) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    int64_t now = k_uptime_get();
    if (ev->source != ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL) {
        TRACE("in  P%u p%u %s t=%lld", ev->source, ev->position, ev->state ? "dn" : "up", now);
        return ZMK_EV_EVENT_BUBBLE;
    }
    TRACE("in  L p%u %s t=%lld", ev->position, ev->state ? "dn" : "up", now);
    struct held item;
    /* Never drop a key edge: if the queue is full, deliver the oldest early. */
    while (count >= DEPTH && pop(&item, now, true)) {
        LOG_WRN("Order queue full; releasing a key early");
        deliver(&item, now);
    }
    k_spinlock_key_t key = k_spin_lock(&lock);
    struct held *slot = &queue[(head + count) % DEPTH];
    slot->event = copy_raised_zmk_position_state_changed(ev);
    slot->due = now + DELAY_MS;
    count++;
    k_spin_unlock(&lock, key);
    reschedule();
    return ZMK_EV_EVENT_CAPTURED;
}

ZMK_LISTENER(saa_split_order, hold_local);
ZMK_SUBSCRIPTION(saa_split_order, zmk_position_state_changed);
