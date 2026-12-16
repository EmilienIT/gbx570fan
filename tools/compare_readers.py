#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Compare the reviewed AML fragments in raw GSWApp tables without executing AML."""
import hashlib
from pathlib import Path
import sys


EXPECTED = "f71aa11b9c8ca683c54be79598b3402e0721044f245545e3f8c2e046b78ada92"


def signature(table):
    if (len(table) < 36 or table[:4] != b"SSDT" or
            int.from_bytes(table[4:8], "little") != len(table) or
            table[16:24] != b"GSWApp\0\0" or sum(table) % 256):
        raise ValueError("invalid GSWApp table")
    start = table.index(b"\x08SIOG")
    end = table.index(b"\x14\x0bSIOE", start)
    # These four serialized methods have one argument and a two-byte PkgLength.
    # This is a comparator for the observed forms, not a general AML parser.
    parts = [table[start:end]]
    for name in (b"SIO0", b"SIO4", b"SIO5", b"SIO7"):
        index = table.index(name, end)
        if (index + 4 >= len(table) or table[index - 3] != 0x14 or
                table[index - 2] >> 4 != 4 or table[index + 4] != 9):
            raise ValueError("unexpected method encoding")
        length = (table[index - 2] & 15) + (table[index - 1] << 4)
        limit = index - 2 + length
        if limit > len(table) or length < 7:
            raise ValueError("invalid method length")
        parts.append(table[index - 3:limit])
    if list(map(len, parts)) != [541, 118, 180, 120, 120]:
        raise ValueError("unexpected block lengths")
    return hashlib.sha256(b"".join(parts)).hexdigest()


def main(paths):
    if not paths:
        sys.exit("Pass one or more extracted GSWApp SSDT files.")
    result = 0
    for i, path in enumerate(paths, 1):
        try:
            with Path(path).open("rb") as f:
                data = f.read(65537)
            if len(data) > 65536 or signature(data) != EXPECTED:
                raise ValueError("unrecognized reader layout")
        except (OSError, ValueError):
            print(f"Table {i} did not match.")
            result = 1
        else:
            print(f"Table {i} matched the read sequences only.")
    return result


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
