#!/usr/bin/env python3
"""Add client-visible Dungeon League affix spell records to client Spell.dbc."""

from __future__ import annotations

import argparse
import struct
from pathlib import Path


CLONE_SPELL_ID = 72144  # Orange Blight Residue: harmless visible negative aura shell.
NEGATIVE_ATTRIBUTE = 0x04000000

SPELLS = [
    {
        "id": 910201,
        "name": "Cinderwake",
        "description": "Active affix: non-boss enemies carry Cinderwake. Spread out when it erupts.",
        "tooltip": "Cinderwake affix active.",
        "visual": 963,
        "icon": 33,
    },
    {
        "id": 910203,
        "name": "Molten Command",
        "description": "Active affix: bosses pulse fire pressure and empower nearby enemies.",
        "tooltip": "Molten Command affix active.",
        "visual": 46,
        "icon": 31,
    },
]


def append_string(strings: bytearray, value: str) -> int:
    if not value:
        return 0

    encoded = value.encode("utf-8") + b"\0"
    offset = len(strings)
    strings.extend(encoded)
    return offset


def patch_spell_dbc(path: Path, allow_server_dbc: bool) -> None:
    normalized = str(path)
    if not allow_server_dbc and "/run/data/dbc/" in normalized:
        raise SystemExit(
            f"{path}: refusing to patch server DBC. "
            "The server owns these custom spells through world.spell_dbc; patch only client/MPQ Spell.dbc."
        )

    data = bytearray(path.read_bytes())
    magic, record_count, field_count, record_size, string_size = struct.unpack_from("<4sIIII", data, 0)
    if magic != b"WDBC":
        raise SystemExit(f"{path}: unsupported DBC magic {magic!r}")
    if field_count != 234 or record_size != 936:
        raise SystemExit(f"{path}: unexpected Spell.dbc layout {field_count=} {record_size=}")

    records_start = 20
    strings_start = records_start + record_count * record_size
    records = [
        bytes(data[records_start + i * record_size : records_start + (i + 1) * record_size])
        for i in range(record_count)
    ]
    strings = bytearray(data[strings_start : strings_start + string_size])

    clone = None
    kept_records: list[bytes] = []
    custom_ids = {entry["id"] for entry in SPELLS} | {910202}
    for record in records:
        spell_id = struct.unpack_from("<I", record, 0)[0]
        if spell_id == CLONE_SPELL_ID:
            clone = record
        if spell_id not in custom_ids:
            kept_records.append(record)

    if clone is None:
        raise SystemExit(f"{path}: clone spell {CLONE_SPELL_ID} not found")

    for entry in SPELLS:
        values = list(struct.unpack("<234I", clone))
        values[0] = entry["id"]
        values[4] |= NEGATIVE_ATTRIBUTE
        values[131] = entry["visual"]
        values[132] = 0
        values[133] = entry["icon"]
        values[134] = 0

        values[136] = append_string(strings, entry["name"])
        for index in range(137, 153):
            values[index] = 0
        values[153] = 0
        for index in range(154, 170):
            values[index] = 0
        values[170] = append_string(strings, entry["description"])
        for index in range(171, 187):
            values[index] = 0
        values[187] = append_string(strings, entry["tooltip"])
        for index in range(188, 204):
            values[index] = 0

        kept_records.append(struct.pack("<234I", *values))

    output = bytearray()
    output.extend(struct.pack("<4sIIII", magic, len(kept_records), field_count, record_size, len(strings)))
    output.extend(b"".join(kept_records))
    output.extend(strings)
    path.write_bytes(output)
    print(f"Patched {path}: {record_count} -> {len(kept_records)} records, strings {string_size} -> {len(strings)} bytes")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--allow-server-dbc", action="store_true")
    parser.add_argument("dbc", nargs="+", type=Path)
    args = parser.parse_args()

    for dbc_path in args.dbc:
        patch_spell_dbc(dbc_path, args.allow_server_dbc)


if __name__ == "__main__":
    main()
