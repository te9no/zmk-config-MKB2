// SPDX-License-Identifier: MIT
#include <zeroshift/studio.h>
#include "modules_profile.h"

const char zeroshift_studio_descriptor[] =
#include "descriptor.inc"
;

int zeroshift_studio_profile(bool right, const uint8_t *requested, struct zeroshift_state *state) {
    return !right ? zeroshift_profile(requested, state) : mkb_remote_profile(requested, state);
}

#include <string.h>
#include <zephyr/init.h>
#include <zmk/studio/custom.h>

/* The pinned ZeroShift module registers the handler without a UI URL.
 * Supply only missing metadata before Studio starts serving requests. */
static int mkb_register_zeroshift_ui(void) {
    static char *urls[] = {"https://te9no.github.io/zmk-feature-zeroshift/"};
    STRUCT_SECTION_FOREACH(zmk_rpc_custom_subsystem, subsystem) {
        if (!strcmp(subsystem->identifier, "zeroshift__v1") && subsystem->meta &&
            !subsystem->meta->ui_urls_count) {
            subsystem->meta->ui_urls = urls;
            subsystem->meta->ui_urls_count = ARRAY_SIZE(urls);
            break;
        }
    }
    return 0;
}

SYS_INIT(mkb_register_zeroshift_ui, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
