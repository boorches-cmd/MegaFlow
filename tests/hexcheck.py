#!/usr/bin/env python3
"""Validate Intel HEX records and the Mega 2560 cold-image flash bounds."""
from pathlib import Path
import sys


def image(path):
    base = 0
    contents = {}
    finished = False
    for line in path.read_text(encoding="ascii").splitlines():
        assert line.startswith(":") and not finished, path
        record = bytes.fromhex(line[1:])
        count, high, low, kind, *payload = record
        assert len(payload) == count + 1 and sum(record) % 256 == 0, path
        offset = high * 256 + low
        if kind == 0:
            assert base + offset + count <= 253952, path
            for i, value in enumerate(payload[:-1]):
                address = base + offset + i
                assert address not in contents, path
                contents[address] = value
        elif kind == 1:
            assert count == 0 and offset == 0, path
            finished = True
        elif kind in (2, 4):
            assert count == 2 and offset == 0, path
            base = int.from_bytes(bytes(payload[:-1]), "big") << (4 if kind == 2 else 16)
        else:
            raise AssertionError(f"{path}: unexpected Intel HEX record type {kind}")
    assert finished and set(range(4)) <= contents.keys(), path
    return contents


images = [image(Path(name)) for name in sys.argv[1:]]
assert len(images) == 3 and all(images[i] != images[j] for i in range(3) for j in range(i)), "Expected three distinct HEX images"
for name, contents in zip(sys.argv[1:], images):
    print(f"{Path(name).name}: {len(contents)} flash bytes, end 0x{max(contents):05x}")
