/* Refresh runtime combos after persisted settings are restored.
 * The upstream first-key lazy cache can be populated before settings_load().
 * Keep this shim local until the upstream lifecycle handles that ordering.
 */
#include <cormoran/zmk/custom_settings.h>
#include <cormoran/runtime_combo/runtime_combo.h>
#include <zmk/event_manager.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(mkb_combo_boot, CONFIG_ZMK_LOG_LEVEL);

static int mkb_combo_settings_ready(const zmk_event_t *event) {
    if (as_zmk_custom_settings_initialized(event) == NULL) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    zmk_runtime_combo_invalidate_cache();
    LOG_INF("Runtime combo cache refreshed after settings load");
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(mkb_combo_boot, mkb_combo_settings_ready);
ZMK_SUBSCRIPTION(mkb_combo_boot, zmk_custom_settings_initialized);

#if defined(CONFIG_SHIELD_MKB_L_ZS) && defined(CONFIG_ZMK_BEHAVIOR_LOCAL_ID_TYPE_SETTINGS_TABLE)
#include <errno.h>
#include <stdio.h>
#include <zephyr/settings/settings.h>

/* During settings_load, a BEHAVIOR record may be validated before its local
 * ID has been restored. Both the behavior and custom_settings handlers commit
 * at priority 0. Retry only unresolved slots once after both commits. */
static int mkb_restore_combo_bindings(void) {
    static bool done;
    if (done) {
        return 0;
    }
    done = true;
    bool restored = false;
    struct zmk_runtime_combo_config combo;
    uint32_t count = MIN(zmk_runtime_combo_count(), zmk_runtime_combo_max_count());

    for (uint32_t i = 0; i < count; i++) {
        if (zmk_runtime_combo_read(i, &combo) != -ENODEV) {
            continue;
        }
        const struct zmk_custom_setting *binding = zmk_custom_setting_find_array_element(
            ZMK_RUNTIME_COMBO_SUBSYSTEM_ID, ZMK_RUNTIME_COMBO_BEHAVIORS_KEY, i);
        if (!binding || zmk_custom_setting_has_unsaved_value(binding)) {
            continue;
        }
        char path[SETTINGS_MAX_NAME_LEN + 1];
        int n = snprintf(path, sizeof(path), "custom_settings/%s/%s/%u",
                         ZMK_RUNTIME_COMBO_SUBSYSTEM_ID, ZMK_RUNTIME_COMBO_BEHAVIORS_KEY, i);
        if (n < 0 || (size_t)n >= sizeof(path)) {
            continue;
        }
        /* Zephyr can ignore per-record load errors. Verify via the public
         * reader before refreshing the cache. Never persist a fallback. */
        if (settings_load_subtree(path) == 0 && zmk_runtime_combo_read(i, &combo) == 0) {
            restored = true;
        } else {
            LOG_WRN("Combo slot %u still has an unresolved binding", i);
        }
    }
    if (restored) {
        zmk_runtime_combo_invalidate_cache();
    }
    return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE_WITH_CPRIO(mkb_combo_restore, "mkb_combo_restore", NULL, NULL,
                                          mkb_restore_combo_bindings, NULL, 1);
#endif
