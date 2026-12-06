#!/usr/bin/env python3
"""Read-only UE1 save/package header checker.

Usage: python3 tools/khg_save_header.py FILE...
Prints tag, version, license, flags. Never writes the file.
"""
import struct
import sys

def main(paths):
    if not paths:
        print(__doc__.strip(), file=sys.stderr)
        return 2
    rc = 0
    for path in paths:
        with open(path, "rb") as f:
            head = f.read(64)
        if len(head) < 40:
            print(f"{path}: too short", file=sys.stderr)
            rc = 1
            continue
        tag, ver, lic, flags = struct.unpack("<IIII", head[:16])
        ncount, noff, ecount, eoff, icount, ioff = struct.unpack("<IIIIII", head[16:40])
        print(f"{path}: tag=0x{tag:08X} version={ver} license={lic} flags=0x{flags:08X} "
              f"names={ncount}@{noff} exports={ecount}@{eoff} imports={icount}@{ioff}")
        if tag != 0x9E2A83C1:
            print("  warning: not a UE1 package tag", file=sys.stderr)
            rc = 1
        if ver != 61:
            print(f"  warning: expected version 61, got {ver}", file=sys.stderr)
            rc = 1
    return rc

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
