#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
from pathlib import Path
import runpy
import tempfile
import unittest


reader = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools" / "gbx570fan-read"))


class Reader(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.hw = Path(temp.name)
        for i, label in enumerate(("CPU_FAN", "SYS_FAN1", "SYS_FAN2", "PCH_FAN", "CPU_OPT"), 1):
            values = {f"fan{i}_label": label, f"fan{i}_input": 1500 if i == 1 else 0,
                      f"pwm{i}": 70, f"pwm{i}_enable": 2}
            for p, degrees in enumerate((-1, 25, 65), 1):
                values[f"pwm{i}_auto_point{p}_temp"] = degrees * 1000
            for key, value in values.items():
                self.write(key, value)

    def write(self, name, value):
        path = self.hw / name
        if path.exists():
            path.chmod(0o600)
        path.write_text(str(value) + "\n", encoding="ascii")
        path.chmod(0o444)

    def test_normal(self):
        rows = reader["snapshot"](self.hw)
        self.assertEqual(len(rows), 5)
        self.assertEqual(rows[0], ("CPU_FAN", 1500, 70, "auto", -1, 25, 65))
        self.assertEqual(rows[4][1], 0)

    def test_experimental_names(self):
        for i in range(1, 6):
            self.write(f"fan{i}_label", f"fan{i}")
        self.assertEqual(reader["snapshot"](self.hw)[3][0], "fan4")
        self.write("fan4_label", "PCH_FAN")
        with self.assertRaises(ValueError):
            reader["snapshot"](self.hw)

    def test_invalid(self):
        for name, value in (("pwm1", 256), ("pwm3_enable", 3), ("fan4_input", -1),
                            ("fan5_label", "CPU_FAN"), ("pwm1_auto_point2_temp", 25001)):
            old = (self.hw / name).read_text().strip()
            with self.subTest(name=name):
                self.write(name, value)
                with self.assertRaises(ValueError):
                    reader["snapshot"](self.hw)
            self.write(name, old)

    def test_writable(self):
        (self.hw / "pwm4").chmod(0o644)
        with self.assertRaises(ValueError):
            reader["snapshot"](self.hw)

    def test_missing(self):
        (self.hw / "fan2_input").unlink()
        with self.assertRaises(FileNotFoundError):
            reader["snapshot"](self.hw)


if __name__ == "__main__":
    unittest.main()
