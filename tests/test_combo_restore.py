"""Exercise the actual late-commit callback with a read-only settings double."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class RestoreTests(unittest.TestCase):
    def test_late_restore(self):
        src = (Path(__file__).resolve().parents[1] / 'src/runtime_combo_boot.c').read_text()
        code = src[src.index('static int mkb_restore_combo_bindings'):src.index('SETTINGS_STATIC_HANDLER_DEFINE_WITH_CPRIO')]
        stub = r"""
#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#define MIN(a,b) ((a)<(b)?(a):(b))
#define SETTINGS_MAX_NAME_LEN 64
#define ZMK_RUNTIME_COMBO_SUBSYSTEM_ID "cormoran__runtime_combo"
#define ZMK_RUNTIME_COMBO_BEHAVIORS_KEY "behaviors"
#define LOG_WRN(...) ((void)0)
struct zmk_runtime_combo_config { int unused; };
struct zmk_custom_setting { unsigned slot; };
static int states[] = {-ENODEV, -ENODEV, 0, -ENOENT, -ENODEV, -EINVAL};
static int loads, refreshes;
static unsigned zmk_runtime_combo_count(void) {return 7;}
static unsigned zmk_runtime_combo_max_count(void) {return 6;}
static int zmk_runtime_combo_read(unsigned i, struct zmk_runtime_combo_config *c) {
    assert(i<6 && c); return states[i];
}
static struct zmk_custom_setting *zmk_custom_setting_find_array_element(
    const char *id, const char *key, unsigned i) {
    static struct zmk_custom_setting s;
    assert(!strcmp(id,ZMK_RUNTIME_COMBO_SUBSYSTEM_ID) && !strcmp(key,"behaviors"));
    s.slot=i; return &s;
}
static bool zmk_custom_setting_has_unsaved_value(const struct zmk_custom_setting *s) {
    return s->slot==4;
}
static int settings_load_subtree(const char *path) {
    assert(loads<2);
    assert(!strcmp(path,loads?"custom_settings/cormoran__runtime_combo/behaviors/1":
                              "custom_settings/cormoran__runtime_combo/behaviors/0"));
    loads++;
    states[0]=0;
    return 0;
}
static void zmk_runtime_combo_invalidate_cache(void) {refreshes++;}
"""
        with tempfile.TemporaryDirectory() as d:
            executable = Path(d) / 'restore'
            subprocess.run(['cc','-std=c11','-Wall','-Werror','-x','c','-','-o',str(executable)],
                           input=stub+code+"""
int main(void) {
    assert(!mkb_restore_combo_bindings());
    assert(!mkb_restore_combo_bindings());
    assert(loads==2 && refreshes==1 && states[1]==-ENODEV && states[4]==-ENODEV);
}
""", text=True, check=True)
            subprocess.run([executable], check=True)

    def test_studio_read_only_view(self):
        src = (Path(__file__).resolve().parents[1] / 'src/combo_studio_view.h').read_text()
        code = src[src.index('static int mkb_studio_combo_read'):]
        stub = r"""
#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#define CONFIG_ZMK_RUNTIME_COMBO_MAX_POSITIONS_PER_COMBO 4
#define DEVICE_DT_NAME(n) "none"
typedef uint16_t zmk_behavior_local_id_t;
struct zmk_behavior_binding {const char *behavior_dev; int param1;};
struct zmk_runtime_combo_config {
    int key_position_len, positions[4], timeout;
    bool enabled;
    struct zmk_behavior_binding behavior;
};
static uint16_t none_id=2;
static uint16_t zmk_behavior_get_local_id(const char *name) {
    assert(!strcmp(name,"none")); return none_id;
}
static int zmk_runtime_combo_read(uint32_t i, struct zmk_runtime_combo_config *c) {
    if (i==2) return -ENOENT;
    if (i==3) return -ENODEV;
    if (i==4) return -EINVAL;
    *c=(struct zmk_runtime_combo_config){2,{1,2},55,true,{"kp",42}};
    return i==1 ? -ENODEV : 0;
}
"""
        main = r"""
int main(void) {
    struct zmk_runtime_combo_config c;
    assert(!mkb_studio_combo_read(0,&c) && c.enabled && c.behavior.param1==42);
    assert(!mkb_studio_combo_read(1,&c) && !c.enabled && !c.behavior.param1);
    assert(!strcmp(c.behavior.behavior_dev,"none") && c.timeout==55);
    assert(c.key_position_len==2 && c.positions[0]==1 && c.positions[1]==2);
    assert(mkb_studio_combo_read(2,&c)==-ENOENT);
    assert(mkb_studio_combo_read(3,&c)==-ENODEV);
    assert(mkb_studio_combo_read(4,&c)==-EINVAL);
    none_id=UINT16_MAX;
    assert(mkb_studio_combo_read(1,&c)==-ENODEV);
}
"""
        with tempfile.TemporaryDirectory() as d:
            exe = Path(d) / 'view'
            subprocess.run(['cc','-std=c11','-Wall','-Werror','-x','c','-','-o',str(exe)],
                           input=stub+code+main, text=True, check=True)
            subprocess.run([exe], check=True)
