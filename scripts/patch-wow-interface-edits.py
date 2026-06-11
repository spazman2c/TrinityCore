#!/usr/bin/env python3
from pathlib import Path
import shutil
import sys


PATCHES = {
    0x0D9BE5: bytes.fromhex("eb37909090"),
    0x0D9C1E: bytes.fromhex("90909090909090909090"),
    0x129FD9: bytes.fromhex("eb37909090"),
    0x12A012: bytes.fromhex("90909090909090909090"),
}

EXPECTED = {
    0x0D9BE5: bytes.fromhex("83f8037734"),
    0x0D9C1E: bytes.fromhex("6a09e89b8bf2ff83c404"),
    0x129FD9: bytes.fromhex("83f8037734"),
    0x12A012: bytes.fromhex("6a0ae8a787edff83c404"),
}


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: patch-wow-interface-edits.py /path/to/Wow.exe", file=sys.stderr)
        return 2

    wow = Path(sys.argv[1])
    if not wow.is_file():
        print(f"missing Wow.exe: {wow}", file=sys.stderr)
        return 1

    backup = wow.with_name(f"{wow.name}.before-interface-edits")
    if not backup.exists():
        shutil.copy2(wow, backup)

    data = bytearray(wow.read_bytes())
    changed = False
    for offset, patch in PATCHES.items():
        current = bytes(data[offset:offset + len(patch)])
        if current == patch:
            print(f"{offset:#x}: already patched")
            continue
        if current != EXPECTED[offset]:
            print(
                f"{offset:#x}: unexpected bytes {current.hex()} "
                f"(expected {EXPECTED[offset].hex()} or {patch.hex()})",
                file=sys.stderr,
            )
            return 1
        data[offset:offset + len(patch)] = patch
        changed = True
        print(f"{offset:#x}: patched")

    if changed:
        wow.write_bytes(data)

    print(f"backup: {backup}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
