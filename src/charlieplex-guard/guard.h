#pragma once

#include "policy.h"

static uint32_t guard_scan_delay(uint64_t active, size_t count) {
    static struct scan_watch watch;
    uint32_t now = k_uptime_get_32();
    if (!scan_stalled(&watch, active, MAPPED_CELLS, now)) {
        return 0;
    }
    if (!watch.reported) {
        watch.reported = true;
        LOG_WRN("Unmapped scan active for 2s, width=%u cells=%08x%08x",
                (unsigned)count, (unsigned)(active >> 32), (unsigned)active);
    }
    uint32_t delay = CONFIG_CHARLIEPLEX_UNUSED_POLL_MS;
    if (delay && now - watch.since >= 30000U) {
        delay = 10;
    }
    return delay > DT_INST_PROP(0, debounce_scan_period_ms) ? delay : 0;
}

#if IS_ENABLED(CONFIG_ZMK_SLEEP)
#include <hal/nrf_gpio.h>

#define SCANNER DT_DRV_INST(0)
#if DT_NODE_HAS_PROP(SCANNER, interrupt_gpios)
#define WAKE_SPEC GPIO_DT_SPEC_GET(SCANNER, interrupt_gpios)
#else
#define WAKE_SPEC GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), charlieplex_wake_gpios)
#endif

static const struct gpio_dt_spec wake_lines[] = {
    DT_FOREACH_PROP_ELEM_SEP(SCANNER, gpios, GPIO_DT_SPEC_GET_BY_IDX, (, ))
};
static const struct gpio_dt_spec wake_irq = WAKE_SPEC;
BUILD_ASSERT(CONFIG_CHARLIEPLEX_WAKE_EXCLUDE < BIT(ARRAY_SIZE(wake_lines)) - 1,
             "Invalid wake exclusion or all lines excluded");

/* Called only after the normal idle suspend succeeded. Keep the wake pin
 * independent of GPIOTE callbacks while the scanner is suspended. */
int charlieplex_prepare_wake(void) {
    bool low = wake_irq.dt_flags & GPIO_ACTIVE_LOW;
    uint32_t pin = wake_irq.pin;
    if (wake_irq.port == DEVICE_DT_GET(DT_NODELABEL(gpio1))) {
        pin += 32;
    } else if (wake_irq.port != DEVICE_DT_GET(DT_NODELABEL(gpio0))) {
        return -ENOTSUP;
    }
    nrf_gpio_cfg_input(pin, low ? NRF_GPIO_PIN_PULLUP : NRF_GPIO_PIN_PULLDOWN);
    for (size_t i = 0; i < ARRAY_SIZE(wake_lines); i++) {
        const struct gpio_dt_spec *line = &wake_lines[i];
        int err = (CONFIG_CHARLIEPLEX_WAKE_EXCLUDE & BIT(i))
                      ? kscan_charlieplex_set_as_input(line)
                      : gpio_pin_configure_dt(line, GPIO_OUTPUT_ACTIVE);
        if (err) {
            return err;
        }
    }
    k_busy_wait(20);
    if (nrf_gpio_pin_read(pin) != low) {
        return -EBUSY;
    }
    nrf_gpio_cfg_sense_set(pin, low ? NRF_GPIO_PIN_SENSE_LOW : NRF_GPIO_PIN_SENSE_HIGH);
    return 0;
}
#endif
