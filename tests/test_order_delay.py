"""Check the central key-order delay: queue logic on the host, listener order in a real build."""
import os
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class OrderDelayLogic(unittest.TestCase):
    def test_harness(self):
        cc = shutil.which("cc")
        if not cc:
            self.skipTest("no host C compiler")
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "order_delay"
            subprocess.run([cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined",
                            "-DCONFIG_SAA_SPLIT_ORDER_DELAY_MS=10", "-I", str(ROOT / "tests/order_delay_stubs"),
                            str(ROOT / "tests/order_delay_harness.c"), "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True, check=True)
            self.assertIn("PASS", result.stdout)


class OrderDelayLink(unittest.TestCase):
    """ORDER_MAP=path/to/zephyr.map from a right-half (central) build."""

    def test_listener_runs_first(self):
        path = os.environ.get("ORDER_MAP")
        if not path:
            self.skipTest("set ORDER_MAP to a central build's zephyr.map")
        names = re.findall(r"zmk_event_sub_(\w+?)zmk_position_state_changed\b", Path(path).read_text())
        self.assertTrue(names, "no position listeners found in the map")
        self.assertEqual(names[0], "saa_split_order", names)
        self.assertEqual(names.count("saa_split_order"), 1)


if __name__ == "__main__":
    unittest.main()
