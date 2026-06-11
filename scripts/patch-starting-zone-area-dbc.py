#!/usr/bin/env python3
"""Add the Private Server X starting-zone area name to AreaTable.dbc."""

from __future__ import annotations

import struct
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SERVER_AREA_DBC = ROOT / "run" / "data" / "dbc" / "AreaTable.dbc"
PATCH_AREA_DBC = ROOT / "downloads" / "patch-x-stage" / "DBFilesClient" / "AreaTable.dbc"
STARTING_AREA_ID = 910015
ELWYNN_AREA_ID = 12
AREA_NAME = "Founding Grounds"


def read_dbc(path: Path) -> tuple[list[tuple[int, ...]], bytes]:
    data = path.read_bytes()
    magic, record_count, field_count, record_size, string_size = struct.unpack_from("<4sIIII", data, 0)
    if magic != b"WDBC":
        raise SystemExit(f"{path}: unsupported DBC magic {magic!r}")
    if field_count != 36 or record_size != 144:
        raise SystemExit(f"{path}: expected AreaTable.dbc layout 36x4 bytes, got fields={field_count}, record_size={record_size}")

    offset = 20
    records = [
        struct.unpack_from("<36i", data, offset + index * record_size)
        for index in range(record_count)
    ]
    string_block = data[offset + record_count * record_size : offset + record_count * record_size + string_size]
    return records, string_block


def append_string(string_block: bytes, value: str) -> tuple[bytes, int]:
    encoded = value.encode("utf-8") + b"\0"
    existing = string_block.find(encoded)
    if existing >= 0:
        return string_block, existing

    offset = len(string_block)
    return string_block + encoded, offset


def write_dbc(path: Path, records: list[tuple[int, ...]], string_block: bytes) -> None:
    header = struct.pack("<4sIIII", b"WDBC", len(records), 36, 144, len(string_block))
    body = b"".join(struct.pack("<36i", *record) for record in records)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(header + body + string_block)


def patch_file(path: Path) -> None:
    records, string_block = read_dbc(path)
    rows = {record[0]: list(record) for record in records}
    if ELWYNN_AREA_ID not in rows:
        raise SystemExit(f"{path}: missing source Elwynn Forest AreaTable row {ELWYNN_AREA_ID}")

    string_block, name_offset = append_string(string_block, AREA_NAME)
    row = list(rows.get(STARTING_AREA_ID, rows[ELWYNN_AREA_ID]))
    row[0] = STARTING_AREA_ID
    row[1] = 0
    row[2] = ELWYNN_AREA_ID
    row[3] = 0
    row[10] = 0
    for index in range(11, 27):
        row[index] = name_offset if index == 11 else 0

    rows[STARTING_AREA_ID] = row
    write_dbc(path, [tuple(rows[item_id]) for item_id in sorted(rows)], string_block)


def main() -> None:
    PATCH_AREA_DBC.parent.mkdir(parents=True, exist_ok=True)
    if not PATCH_AREA_DBC.exists():
        PATCH_AREA_DBC.write_bytes(SERVER_AREA_DBC.read_bytes())

    patch_file(SERVER_AREA_DBC)
    PATCH_AREA_DBC.write_bytes(SERVER_AREA_DBC.read_bytes())
    print(f"Patched AreaTable.dbc with area {STARTING_AREA_ID}: {AREA_NAME}")


if __name__ == "__main__":
    main()
