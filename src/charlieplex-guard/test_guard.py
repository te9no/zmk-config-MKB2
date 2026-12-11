import subprocess
import tempfile
import unittest
from pathlib import Path

from generate import local_cells

HERE = Path(__file__).resolve().parent


class GuardTests(unittest.TestCase):
    def test_union_and_right_offset(self):
        maps = [{"map": [0x504, 0x50c, 0x000], "col-offset": 8},
                {"map": [0x00d], "col-offset": 8}]
        self.assertEqual(local_cells(maps, 7), (1 << 39) | (1 << 5))
        self.assertEqual(local_cells([{"map": [0x504, 0x101]}], 7), 1 << 39)

    def test_invalid_map(self):
        with self.assertRaises(ValueError):
            local_cells([{"map": [0x000, 0x101]}], 6)

    def test_driver_policy_and_gpio(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "hal").mkdir()
            (root / "hal/nrf_gpio.h").touch()
            for low, skip in [(0, 0), (1, 0), (0, 32), (1, 32)]:
                with self.subTest(active_low=low, excluded=skip):
                    subprocess.run(["cc", "-std=c11", "-Wall", "-Werror", "-I", temp,
                                    f"-DLOW={low}", f"-DCONFIG_CHARLIEPLEX_WAKE_EXCLUDE={skip}",
                                    str(HERE / "test_guard.c"), "-o", str(root / "test")], check=True)
                    subprocess.run([root / "test"], check=True)


if __name__ == "__main__":
    unittest.main()
