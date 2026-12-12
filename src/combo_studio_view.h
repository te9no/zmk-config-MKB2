#pragma once

#include <errno.h>
#include <zephyr/device.h>
#include <cormoran/runtime_combo/runtime_combo.h>

/* Only the list/get response uses this view. A missing action must neither
 * hide other slots nor cause an unknown binding to fire on the keyboard. */
static int mkb_studio_combo_read(uint32_t index, struct zmk_runtime_combo_config *combo) {
    *combo = (struct zmk_runtime_combo_config){0};
    int ret = zmk_runtime_combo_read(index, combo);
    if (ret != -ENODEV || combo->key_position_len < 2 ||
        combo->key_position_len > CONFIG_ZMK_RUNTIME_COMBO_MAX_POSITIONS_PER_COMBO) {
        return ret;
    }

    const char *none = DEVICE_DT_NAME(DT_NODELABEL(none));
    zmk_behavior_local_id_t id = zmk_behavior_get_local_id(none);
    if (id == 0 || id == UINT16_MAX) {
        return ret;
    }
    combo->enabled = false;
    combo->behavior = (struct zmk_behavior_binding){.behavior_dev = none};
    return 0;
}
