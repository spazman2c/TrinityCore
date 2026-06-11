#!/usr/bin/env python3
"""Patch custom Private Server X title rows into CharTitles.dbc."""

from __future__ import annotations

import struct
import shutil
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SERVER_DBC = ROOT / "run" / "data" / "dbc" / "CharTitles.dbc"
PATCH_DBCS = [
    ROOT / "downloads" / "patch-x-stage" / "DBFilesClient" / "CharTitles.dbc",
    ROOT / "downloads" / "patch-enus-x-stage" / "DBFilesClient" / "CharTitles.dbc",
]

TITLES = [
    (178, 143, "%s, Founding Flame"),
    (179, 144, "%s, Ragefire Runner"),
    (180, 145, "%s, Flawless Flame"),
    (181, 146, "%s, Ember Broker"),
    (182, 147, "%s, Ashen Champion"),
    (183, 148, "%s, Zero Hour"),
    (184, 149, "%s, Cinder Sovereign"),
]


def read_dbc(path: Path) -> tuple[list[list[int]], bytearray]:
    data = path.read_bytes()
    magic, record_count, field_count, record_size, string_size = struct.unpack_from("<4sIIII", data, 0)
    if magic != b"WDBC":
        raise SystemExit(f"{path}: unsupported DBC magic {magic!r}")
    if field_count != 37 or record_size != 148:
        raise SystemExit(f"{path}: unexpected CharTitles.dbc layout fields={field_count} record_size={record_size}")

    offset = 20
    records = [
        list(struct.unpack_from("<" + "I" * field_count, data, offset + index * record_size))
        for index in range(record_count)
    ]
    strings = bytearray(data[offset + record_count * record_size : offset + record_count * record_size + string_size])
    return records, strings


def write_dbc(path: Path, records: list[list[int]], strings: bytearray) -> None:
    header = struct.pack("<4sIIII", b"WDBC", len(records), 37, 148, len(strings))
    body = b"".join(struct.pack("<" + "I" * 37, *record) for record in records)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(header + body + bytes(strings))


def add_string(strings: bytearray, value: str) -> int:
    encoded = value.encode("utf-8") + b"\0"
    existing = bytes(strings).find(encoded)
    if existing >= 0:
        return existing

    offset = len(strings)
    strings.extend(encoded)
    return offset


def patch(path: Path) -> None:
    source = path if path.exists() else SERVER_DBC
    records, strings = read_dbc(source)
    by_id = {record[0]: record for record in records}

    for title_id, mask_id, title_text in TITLES:
        text_offset = add_string(strings, title_text)
        record = [0] * 37
        record[0] = title_id
        record[2] = text_offset
        record[18] = 0x00FF01FE
        record[19] = text_offset
        record[35] = 0x00FF01FE
        record[36] = mask_id
        by_id[title_id] = record

    patched = [by_id[title_id] for title_id in sorted(by_id)]
    write_dbc(path, patched, strings)
    print(f"Patched {path} with custom title IDs 178-184.")


def main() -> None:
    patch(SERVER_DBC)
    for path in PATCH_DBCS:
        path.parent.mkdir(parents=True, exist_ok=True)
        if not path.exists():
            shutil.copy2(SERVER_DBC, path)
        patch(path)


if __name__ == "__main__":
    main()
