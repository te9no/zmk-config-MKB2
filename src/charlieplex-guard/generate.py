"""Instrument the two reviewed ZMK sources without touching the west checkout."""
import hashlib
import pickle
import sys
from pathlib import Path


def checked(path, expected):
    if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
        raise ValueError(f"review upstream changes in {path}")
    return path.read_text()


def local_cells(transforms, count):
    # All supported scanners use zero offsets within any parent composite.
    cells = set()
    for transform in transforms:
        for rc in transform["map"]:
            row = (rc >> 8) - transform.get("row-offset", 0)
            col = (rc & 255) - transform.get("col-offset", 0)
            if 0 <= row < count and 0 <= col < count and row != col:
                cells.add(row * count + col)
    if not cells or count > 8:
        raise ValueError("unsupported Charlieplex matrix")
    return sum(1 << i for i in cells)


def main(driver, activity, edt_path, zephyr, out):
    sys.path.insert(0, str(zephyr / "scripts/dts/python-devicetree/src"))
    edt = pickle.loads(edt_path.read_bytes())
    scanner, = edt.compat2okay["zmk,kscan-gpio-charlieplex"]
    count = len(scanner.props["gpios"].val)
    for composite in edt.compat2okay.get("zmk,kscan-composite", []):
        for child in composite.children.values():
            if child.props["kscan"].val == scanner:
                for key in ("row-offset", "column-offset", "col-offset"):
                    if key in child.props and child.props[key].val:
                        raise ValueError("nonzero composite offsets require explicit translation")
    transforms = [{k: p.val for k, p in node.props.items()}
                  for node in edt.compat2okay["zmk,matrix-transform"]]
    mask = local_cells(transforms, count)
    source = checked(driver, "3e3a7fe4fcf9178742dfd0a5db878a2da2bf222d719da64b7041d852fde37d3b")
    power = checked(activity, "e14a6ae9687ac86ad24d3e3254c475e0d3d16ccde8c3253a2e394ef5ec0c2a16")
    source = source.replace("static int kscan_charlieplex_read(const",
        f'#define MAPPED_CELLS UINT64_C({mask:#x})\n#include "guard.h"\n\nstatic int kscan_charlieplex_read(const')
    source = source.replace("bool continue_scan = false;", "bool continue_scan = false;\n    uint64_t active_cells = 0;")
    source = source.replace("continue_scan = continue_scan || zmk_debounce_is_active(state);",
        """if (zmk_debounce_is_active(state)) {
                active_cells |= BIT64(row * config->cells.len + col);
                continue_scan = true;
            }""")
    source = source.replace("    if (continue_scan) {", """    uint32_t guard_delay = guard_scan_delay(active_cells, config->cells.len);
    if (guard_delay) {
        data->scan_time = k_uptime_get() + guard_delay;
        k_work_reschedule(&data->work, K_TIMEOUT_ABS_MS(data->scan_time));
    } else if (continue_scan) {""")
    # The polling variant has no interrupt port. disable() already checks use_interrupt.
    source = source.replace("        kscan_charlieplex_interrupt_configure(dev, GPIO_INT_DISABLE);\n        kscan_charlieplex_disconnect_all(dev);",
        """        int err = kscan_charlieplex_disable(dev);
        if (err) {
            return err;
        }
        return kscan_charlieplex_disconnect_all(dev);""").replace(
        "\n\n        return kscan_charlieplex_disable(dev);\n    case PM_DEVICE_ACTION_RESUME:", "\n    case PM_DEVICE_ACTION_RESUME:")
    power = '#include "policy.h"\n' + power
    power = power.replace("    if (activity_settings.sleep_ms > 0", """    static struct sleep_retry retry;
    if (activity_state == ZMK_ACTIVITY_ACTIVE) {
        retry = (struct sleep_retry){0};
    }
    if (activity_settings.sleep_ms > 0""")
    power = power.replace("        // Put devices in suspend power mode before sleeping", """        if (k_uptime_get() < retry.until) {
            return;
        }""")
    power = power.replace("        sys_poweroff();", """        extern int charlieplex_prepare_wake(void);
        int wake_err = charlieplex_prepare_wake();
        if (wake_err) {
            zmk_pm_resume_devices();
            LOG_WRN("Key wake unavailable (%d), sleep deferred", wake_err);
            return;
        }
        sys_poweroff();""")
    power = power.replace("            zmk_pm_resume_devices();", """            zmk_pm_resume_devices();
            defer_sleep(&retry, k_uptime_get());
            if (activity_state == ZMK_ACTIVITY_SLEEP) {
                set_state(ZMK_ACTIVITY_IDLE);
            }""")
    out.mkdir(exist_ok=True)
    (out / driver.name).write_text(source)
    (out / activity.name).write_text(power)
    print(f"Charlieplex {count} lines, mapped {mask:#x}, {len(transforms)} transform(s)")


if __name__ == "__main__":
    main(*map(Path, sys.argv[1:]))
