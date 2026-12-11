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
