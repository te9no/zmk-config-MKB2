/* Host-only GPIO and time stubs for the firmware policy. */
#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#define MAPPED_CELLS (1ULL << 39)
#define CONFIG_ZMK_SLEEP 1
#define CONFIG_CHARLIEPLEX_UNUSED_POLL_MS 5
#define BIT(i) (1U << (i))
#define DT_INST_PROP(i, p) 1
#define IS_ENABLED(x) x
#define DT_NODE_HAS_PROP(n, p) 1
#define GPIO_DT_SPEC_GET(n, p) {1, 11, LOW}
#define DT_FOREACH_PROP_ELEM_SEP(...) {0,0}, {0,1}, {0,2}, {0,3}, {0,4}, {0,5}
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#define BUILD_ASSERT _Static_assert
#define gpio0 0
#define gpio1 1
#define DEVICE_DT_GET(x) x
#define DT_NODELABEL(x) x
#define GPIO_ACTIVE_LOW 1
#define GPIO_OUTPUT_ACTIVE 3
#define NRF_GPIO_PIN_PULLUP 4
#define NRF_GPIO_PIN_PULLDOWN 5
#define NRF_GPIO_PIN_SENSE_LOW 6
#define NRF_GPIO_PIN_SENSE_HIGH 7
#define LOG_WRN(...) reports++
struct gpio_dt_spec { int port, pin, dt_flags; };
static unsigned reports, now, driven, inputs, sense, level;
static int fail = -1;
static unsigned k_uptime_get_32(void) { return now; }
static void k_busy_wait(int us) { assert(us >= 1); }
static void nrf_gpio_cfg_input(int pin, int pull) {
    assert(pin == 43 && pull == (LOW ? 4 : 5));
}
static int kscan_charlieplex_set_as_input(const struct gpio_dt_spec *line) {
    inputs |= BIT(line->pin);
    return 0;
}
static int gpio_pin_configure_dt(const struct gpio_dt_spec *line, int flags) {
    assert(flags == GPIO_OUTPUT_ACTIVE);
    driven |= BIT(line->pin);
    return fail == line->pin ? -EIO : 0;
}
static unsigned nrf_gpio_pin_read(int pin) { assert(pin == 43); return level; }
static void nrf_gpio_cfg_sense_set(int pin, int mode) { assert(pin == 43); sense = mode; }
#include "guard.h"

int main(void) {
    now = UINT32_MAX - 500;
    assert(!guard_scan_delay(1, 7));
    now += 1999;
    assert(!guard_scan_delay(1, 7));
    now++;
    assert(guard_scan_delay(1, 7));
    assert(guard_scan_delay(1, 7) == 5 && reports == 1);
    now += 27999;
    assert(guard_scan_delay(1, 7) == 5);
    now++;
    assert(guard_scan_delay(1, 7) == 10 && reports == 1);
    struct sleep_retry retry = {0};
    const unsigned delays[] = {5000, 15000, 60000, 300000, 300000};
    for (unsigned i = 0; i < ARRAY_SIZE(delays); i++) {
        defer_sleep(&retry, INT64_C(4294967296));
        assert(retry.until == INT64_C(4294967296) + delays[i]);
    }
    assert(!guard_scan_delay(1 | MAPPED_CELLS, 7));
    now += 3000;
    assert(!guard_scan_delay(1 | MAPPED_CELLS, 7));
    assert(!guard_scan_delay(0, 7));
    assert(!guard_scan_delay(2, 7));
    level = !LOW;
    assert(charlieplex_prepare_wake() == -EBUSY && sense == 0);
    fail = 2;
    assert(charlieplex_prepare_wake() == -EIO && sense == 0);
    driven = inputs = 0;
    fail = -1;
    level = LOW;
    assert(charlieplex_prepare_wake() == 0);
    assert(sense == (LOW ? 6 : 7));
    assert(inputs == CONFIG_CHARLIEPLEX_WAKE_EXCLUDE && driven == (63 ^ inputs));
}
