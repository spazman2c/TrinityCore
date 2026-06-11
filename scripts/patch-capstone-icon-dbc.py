#!/usr/bin/env python3
"""Patch Ragefire Capstone item and display DBC rows for custom icons."""

from __future__ import annotations

import csv
import shutil
import struct
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SERVER_DBC = ROOT / "run" / "data" / "dbc"
PATCH_DBC = ROOT / "downloads" / "patch-x-stage" / "DBFilesClient"
LOCALE_PATCH_DBC = ROOT / "downloads" / "patch-enus-x-stage" / "DBFilesClient"
CONTAINER = "trinitycore-mysql"

CAPSTONE_ITEM_START = 13642
CAPSTONE_DISPLAY_START = 914520


def mysql(query: str) -> list[dict[str, str]]:
    result = subprocess.run(
        [
            "docker",
            "exec",
            CONTAINER,
            "mysql",
            "-utrinity",
            "-ptrinity",
            "--batch",
            "--raw",
            "world",
            "-e",
            query,
        ],
        cwd=ROOT,
        text=True,
        encoding="utf-8",
        errors="replace",
        capture_output=True,
        check=True,
    )
    return list(csv.DictReader(result.stdout.splitlines(), delimiter="\t"))


def read_dbc(path: Path, expected_fields: int, expected_record_size: int) -> tuple[list[tuple[int, ...]], bytearray]:
    data = path.read_bytes()
    magic, record_count, field_count, record_size, string_size = struct.unpack_from("<4sIIII", data, 0)
    if magic != b"WDBC":
        raise SystemExit(f"{path}: unsupported DBC magic {magic!r}")
    if field_count != expected_fields or record_size != expected_record_size:
        raise SystemExit(
            f"{path}: unexpected DBC layout fields={field_count} record_size={record_size}; "
            f"expected fields={expected_fields} record_size={expected_record_size}"
        )

    offset = 20
    records = [
        struct.unpack_from("<" + "I" * field_count, data, offset + index * record_size)
        for index in range(record_count)
    ]
    strings = bytearray(data[offset + record_count * record_size : offset + record_count * record_size + string_size])
    return records, strings


def write_dbc(path: Path, records: list[tuple[int, ...]], strings: bytearray) -> None:
    field_count = len(records[0])
    record_size = field_count * 4
    header = struct.pack("<4sIIII", b"WDBC", len(records), field_count, record_size, len(strings))
    body = b"".join(struct.pack("<" + "I" * field_count, *record) for record in records)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(header + body + bytes(strings))


def read_item_dbc(path: Path) -> tuple[list[tuple[int, ...]], bytearray]:
    data = path.read_bytes()
    magic, record_count, field_count, record_size, string_size = struct.unpack_from("<4sIIII", data, 0)
    if magic != b"WDBC":
        raise SystemExit(f"{path}: unsupported DBC magic {magic!r}")
    if field_count != 8 or record_size != 32:
        raise SystemExit(f"{path}: unexpected Item.dbc layout fields={field_count} record_size={record_size}")

    offset = 20
    records = [
        struct.unpack_from("<IIIiiIII", data, offset + index * record_size)
        for index in range(record_count)
    ]
    strings = bytearray(data[offset + record_count * record_size : offset + record_count * record_size + string_size])
    return records, strings


def write_item_dbc(path: Path, records: list[tuple[int, ...]], strings: bytearray) -> None:
    header = struct.pack("<4sIIII", b"WDBC", len(records), 8, 32, len(strings))
    body = b"".join(struct.pack("<IIIiiIII", *record) for record in records)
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


def patch_item_display_info(path: Path) -> None:
    records, strings = read_dbc(path, 25, 100)
    by_id = {record[0]: list(record) for record in records}
    base = by_id.get(9632)
    if not base:
        raise SystemExit(f"{path}: missing base ItemDisplayInfo row 9632")

    for tier in range(1, 11):
        display_id = CAPSTONE_DISPLAY_START + tier - 1
        icon = f"PSX_Ragefire_Capstone_{tier:02d}"
        record = list(base)
        record[0] = display_id
        record[5] = add_string(strings, icon)
        by_id[display_id] = record

    patched = [tuple(by_id[record_id]) for record_id in sorted(by_id)]
    write_dbc(path, patched, strings)
    print(f"Patched {path} with Ragefire Capstone ItemDisplayInfo rows {CAPSTONE_DISPLAY_START}-{CAPSTONE_DISPLAY_START + 9}.")


def patch_item(path: Path) -> None:
    records, strings = read_item_dbc(path)
    by_id = {record[0]: list(record) for record in records}

    rows = mysql(
        f"""
        SELECT entry, class, subclass, SoundOverrideSubclass, Material, displayid, InventoryType, sheath
          FROM item_template
         WHERE entry BETWEEN {CAPSTONE_ITEM_START} AND {CAPSTONE_ITEM_START + 9}
         ORDER BY entry
        """
    )
    if len(rows) != 10:
        raise SystemExit(f"Expected 10 Ragefire Capstone item_template rows, found {len(rows)}")

    for row in rows:
        entry = int(row["entry"])
        tier = entry - CAPSTONE_ITEM_START + 1
        by_id[entry] = [
            entry,
            int(row["class"]),
            int(row["subclass"]),
            int(row["SoundOverrideSubclass"]),
            int(row["Material"]),
            CAPSTONE_DISPLAY_START + tier - 1,
            int(row["InventoryType"]),
            int(row["sheath"]),
        ]

    patched = [tuple(by_id[record_id]) for record_id in sorted(by_id)]
    write_item_dbc(path, patched, strings)
    print(f"Patched {path} with Ragefire Capstone Item rows {CAPSTONE_ITEM_START}-{CAPSTONE_ITEM_START + 9}.")


def main() -> None:
    PATCH_DBC.mkdir(parents=True, exist_ok=True)
    LOCALE_PATCH_DBC.mkdir(parents=True, exist_ok=True)

    patch_item_display_info(SERVER_DBC / "ItemDisplayInfo.dbc")
    shutil.copy2(SERVER_DBC / "ItemDisplayInfo.dbc", PATCH_DBC / "ItemDisplayInfo.dbc")

    patch_item(PATCH_DBC / "Item.dbc")

    shutil.copy2(PATCH_DBC / "Item.dbc", LOCALE_PATCH_DBC / "Item.dbc")
    shutil.copy2(PATCH_DBC / "ItemDisplayInfo.dbc", LOCALE_PATCH_DBC / "ItemDisplayInfo.dbc")
    print(f"Copied capstone Item DBC overrides into {LOCALE_PATCH_DBC}.")


if __name__ == "__main__":
    main()
