/* Host stubs: one thread, a manual clock and one delayable work item. */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define ARG_UNUSED(x) (void)(x)
struct k_spinlock { int unused; };
typedef int k_spinlock_key_t;
static inline k_spinlock_key_t k_spin_lock(struct k_spinlock *l) { (void)l; return 0; }
static inline void k_spin_unlock(struct k_spinlock *l, k_spinlock_key_t k) { (void)l; (void)k; }
struct k_work { int unused; };
typedef void (*k_work_handler_t)(struct k_work *);
struct k_work_delayable { struct k_work work; k_work_handler_t handler; int64_t at; };
#define K_WORK_DELAYABLE_DEFINE(name, fn) struct k_work_delayable name = {.handler = fn, .at = -1}
typedef struct { int64_t at; } k_timeout_t;
#define K_TIMEOUT_ABS_MS(ms) ((k_timeout_t){.at = (ms)})
extern int64_t test_now;
static inline int64_t k_uptime_get(void) { return test_now; }
static inline int k_work_reschedule(struct k_work_delayable *w, k_timeout_t t) { w->at = t.at; return 0; }
