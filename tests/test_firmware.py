#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Test the compiled checker. Real tables are optional and remain private."""
import argparse
from pathlib import Path
import subprocess
import unittest


HERE = Path(__file__).resolve().parent
CHECK = HERE / "check_table"
IO = b"\x08SIOG\x0b\x45\x0a\x5b\x80SIO1\x01SIOG\x0a\x02"
REGION = b"\x5b\x80GGGT\x00\x0c"
VERSION = b"\x08GGGA\x12"
DATE = b"\x08GGGB\r"
accepted = []
rejected = []
candidates = []
BOARDS = ("X570 AORUS ELITE", "X570 AORUS ELITE WIFI", "X570 GAMING X")


def checksum(raw):
    copy = bytearray(raw)
    copy[9] = 0
    copy[9] = -sum(copy) & 255
    return bytes(copy)


def change(raw, marker, offset, n):
    copy = bytearray(raw)
    copy[raw.index(marker) + offset] = n
    return checksum(copy)


def synthetic():
    # Deliberately incomplete. Even correct markers must not grant access.
    header = bytearray(b"SSDT" + bytes(4) + b"\x02\0GBT\0\0\0GSWApp\0\0" + bytes(12))
    body = (REGION + bytes(4) + b"\x0b\x00\x01" +
            VERSION + b"\x2f\x06\rF00a\0\rX570 UD\0\rX570UD\0\r8AMTS008\0" +
            b"\x0c\x00\x00\x00\x01\r12000\0" + IO + DATE + b"20260101\0")
    header[4:8] = (len(body) + 36).to_bytes(4, "little")
    return checksum(header + body)


class Firmware(unittest.TestCase):
    def check(self, data, expected, board="X570 UD", opt_in=False):
        command = [CHECK, board]
        if opt_in:
            command.append("--allow-untested")
        status = subprocess.run(command, input=data, check=False).returncode
        self.assertEqual(status, 0 if expected else 1)

    def test_sizes(self):
        for size in (0, 1, 8, 35, 36, 65535, 65536, 65537):
            with self.subTest(size=size):
                self.check(bytes(size), False)

    def test_unknown_layout(self):
        self.check(synthetic(), False)

    def test_truncated_tags(self):
        for marker in (VERSION, DATE, REGION, IO):
            for extra in range(16):
                data = bytearray(synthetic() + marker + bytes(extra))
                data[4:8] = len(data).to_bytes(4, "little")
                self.check(checksum(data), False)

    def test_unreviewed(self):
        if not rejected:
            self.skipTest("no negative fixtures supplied")
        for path in rejected:
            self.check(path.read_bytes(), False)

    def test_experimental(self):
        if not candidates:
            self.skipTest("no experimental fixtures supplied")
        for board, path in candidates:
            data = Path(path).read_bytes()
            self.assertIn(board, BOARDS)
            for name in (*BOARDS, "X570 UD", "unknown"):
                self.check(data, False, name)
                self.check(data, name == board, name, True)
            for tag, offset, byte in ((VERSION, 12, ord("7")), (IO, 6, 71),
                                      (b"SIO4", 4, 1), (DATE, 6, ord("3"))):
                self.check(change(data, tag, offset, byte), False, board, True)
            moved = bytearray(data)
            i = data.index(REGION) + len(REGION)
            moved[i:i + 7] = b"\x00\x01\x34\x12\x0b\x00\x01"
            self.check(checksum(moved), True, board, True)

    def test_reviewed(self):
        if not accepted:
            self.skipTest("no positive fixtures supplied")
        for path in accepted:
            data = path.read_bytes()
            self.check(data, True)
            self.check(data, True, "X570 UD", True)
            for name in BOARDS:
                self.check(data, False, name, True)
            self.check(data[:-1], False)
            self.check(data + b"\0", False)
            broken = bytearray(data)
            broken[9] ^= 1
            self.check(broken, False)
            # Same-layout changes to the version and date are allowed.
            self.check(change(data, VERSION, 10, ord("9")), True)
            self.check(change(data, DATE, 6, ord("3")), True)
            moved = bytearray(data)
            i = data.index(REGION) + len(REGION)
            moved[i:i + 7] = b"\x00\x01\x34\x12\x0b\x00\x01"
            self.check(checksum(moved), True)
            for tag, offset, byte in (
                (VERSION, 6, 255), (VERSION, 7, 4), (VERSION, 9, ord("Z")),
                (DATE, 6, ord("A")), (REGION, 13, 2), (IO, 6, 71),
                (b"X570 UD", 5, ord("Z")), (b"8AMTS008", 7, ord("5")),
                (b"SIO4", 4, 1), (b"SIO7", 0, ord("Z")),
                (b"SIO5", 0, ord("Z")), (b"FC13", 3, ord("7")),
                (b"SSDT", 0, ord("X")), (b"GSWApp", 1, ord("X")),
            ):
                with self.subTest(tag=tag, offset=offset):
                    self.check(change(data, tag, offset, byte), False)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--accept", type=Path, action="append", default=[])
    parser.add_argument("--reject", type=Path, action="append", default=[])
    parser.add_argument("--candidate", nargs=2, metavar=("BOARD", "FILE"), action="append", default=[])
    args = parser.parse_args()
    candidates = args.candidate
    accepted, rejected = args.accept, args.reject
    unittest.main(argv=[__file__], verbosity=2)
