#!/usr/bin/env python3
"""Set the main thread's stack size in a Wii U .rpx.

wut-tools' elf2rpl always writes 64 KiB. The battle, save and recovery paths
keep state images of up to about 90 KiB in one frame, so the game needs more
(docs/PORTABILITY_DECISIONS.md, handheld main stacks).

usage: set_wiiu_stack.py FILE.rpx BYTES
"""
import struct
import sys
from pathlib import Path

RPL_FILEINFO = 0x80000004  # section type
STACK_SIZE = 0x2C          # offset of stackSize in the section
DEFLATED = 0x08000000      # section flag


def set_stack(data: bytearray, size: int) -> int:
    """Changes data in place and returns the previous size."""
    if data[:4] != b"\x7fELF" or data[5] != 2:
        raise ValueError("not a Wii U program")
    table, = struct.unpack_from(">I", data, 0x20)
    entry, count = struct.unpack_from(">HH", data, 0x2E)
    for index in range(count):
        _, kind, flags, _, offset, length = struct.unpack_from(">6I", data, table + index * entry)
        if kind != RPL_FILEINFO:
            continue
        version, = struct.unpack_from(">I", data, offset)
        if flags & DEFLATED or length < 0x60 or version != 0xCAFE0402:
            raise ValueError("unexpected file information section")
        previous, = struct.unpack_from(">I", data, offset + STACK_SIZE)
        # The CRC table holds 0 for this section, so nothing else changes.
        struct.pack_into(">I", data, offset + STACK_SIZE, size)
        return previous
    raise ValueError("no file information section")


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__.strip().splitlines()[-1], file=sys.stderr)
        return 2
    path, size = Path(sys.argv[1]), int(sys.argv[2], 0)
    if size % 4096 or not 0x10000 <= size <= 0x1000000:
        print("The stack size must be whole 4 KiB pages, 64 KiB to 16 MiB.", file=sys.stderr)
        return 2
    data = bytearray(path.read_bytes())
    previous = set_stack(data, size)
    path.write_bytes(data)
    print(f"{path.name}: main thread stack {previous // 1024} KiB -> {size // 1024} KiB")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
