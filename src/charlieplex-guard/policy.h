#pragma once

#include <stdbool.h>
#include <stdint.h>

struct scan_watch {
    uint64_t previous;
    uint32_t since;
    bool reported;
};

/* A mapped press, bounce or a different combination immediately restores full speed. */
static inline bool scan_stalled(struct scan_watch *watch, uint64_t active,
                                uint64_t mapped, uint32_t now) {
    if (active != watch->previous || !active) {
        watch->previous = active;
        watch->since = now;
        watch->reported = false;
        return false;
    }
    return !(active & mapped) && (uint32_t)(now - watch->since) >= 2000;
}

/* Only the existing activity worker touches this retry state. */
struct sleep_retry {
    int64_t until;
    uint8_t step;
};

static inline void defer_sleep(struct sleep_retry *retry, int64_t now) {
    static const uint32_t delays[] = {5000, 15000, 60000, 300000};
    retry->until = now + delays[retry->step];
    if (retry->step < sizeof(delays) / sizeof(delays[0]) - 1) {
        retry->step++;
    }
}
