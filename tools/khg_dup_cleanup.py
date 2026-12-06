#!/usr/bin/env python3
"""Collapse accidental consecutive duplicate blocks in three KHG files.

Usage:
  python3 tools/khg_dup_cleanup.py --check
  python3 tools/khg_dup_cleanup.py --fix

Only exactly consecutive identical blocks are removed. No other line is
changed. The script is idempotent.
"""
import sys

ROOT = __file__.rsplit('/tools/', 1)[0]

TARGETS = [
    ("app/src/main/cpp/UE1/Source/Core/Src/UnPlat.cpp", 6),
    ("app/src/main/cpp/UE1/Source/Unreal/Src/SDLLaunch.cpp", 6),
    ("app/src/main/cpp/UE1/Source/Unreal/CMakeLists.txt", 4),
]

def collapse(lines, width):
    out, removed, i = [], 0, 0
    while i < len(lines):
        block = lines[i:i + width]
        if len(block) == width:
            j = i + width
            while lines[j:j + width] == block:
                j += width
                removed += width
            out.extend(block)
            i = j
        else:
            out.append(lines[i])
            i += 1
    return out, removed

def main():
    fix = "--fix" in sys.argv
    check = "--check" in sys.argv
    if not (fix or check):
        print("use --check or --fix", file=sys.stderr)
        return 2
    dirty = 0
    for rel, width in TARGETS:
        path = f"{ROOT}/{rel}"
        with open(path, encoding="utf-8", errors="surrogateescape") as f:
            lines = f.read().splitlines(keepends=True)
        out, removed = collapse(lines, width)
        if removed:
            dirty += 1
            print(f"{rel}: {removed} duplicate line(s)")
            if fix:
                with open(path, "w", encoding="utf-8", errors="surrogateescape") as f:
                    f.writelines(out)
        else:
            print(f"{rel}: clean")
    if check and dirty:
        return 1
    return 0

if __name__ == "__main__":
    sys.exit(main())
