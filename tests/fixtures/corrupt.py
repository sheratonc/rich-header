#!/usr/bin/env python3
"""Makes a copy of a PE file with one Rich header entry edited.

    python corrupt.py sample64.dll corrupt64.dll

The count of the first entry is increased by one and re-masked with the
original key, so the header still decodes but its checksum no longer
matches. This is the kind of edit the checksum exists to catch.
"""

import struct
import sys

DANS, RICH = 0x536E6144, 0x68636952


def main() -> None:
    src, dst = sys.argv[1], sys.argv[2]
    data = bytearray(open(src, "rb").read())
    e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    rich = data.rfind(b"Rich", 0x40, e_lfanew)
    key = struct.unpack_from("<I", data, rich + 4)[0]
    dans = rich - 4
    while struct.unpack_from("<I", data, dans)[0] ^ key != DANS:
        dans -= 4
    count_at = dans + 16 + 4  # first entry: comp.id, then count
    count = struct.unpack_from("<I", data, count_at)[0] ^ key
    struct.pack_into("<I", data, count_at, (count + 1) ^ key)
    open(dst, "wb").write(data)
    print(f"{dst}: entry 0 count {count} -> {count + 1} at offset {count_at:#x}")


if __name__ == "__main__":
    main()
