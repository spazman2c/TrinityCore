#!/usr/bin/env python3
"""Patch client Item.dbc with custom Private Server X item rows.

The server can define custom item templates in SQL, but the 3.3.5 client still
uses DBFilesClient/Item.dbc for inventory icon/display lookup. Without matching
Item.dbc rows, custom item entries render as question-mark icons.
"""

from __future__ import annotations

import csv
import struct
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PATCH_ITEM_DBC = ROOT / "downloads" / "patch-x-stage" / "DBFilesClient" / "Item.dbc"
LOCALE_PATCH_ITEM_DBC = ROOT / "downloads" / "patch-enus-x-stage" / "DBFilesClient" / "Item.dbc"
SERVER_ITEM_DBC = ROOT / "run" / "data" / "dbc" / "Item.dbc"
CONTAINER = "trinitycore-mysql"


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
    rows = list(csv.DictReader(result.stdout.splitlines(), delimiter="\t"))
    return rows


def read_dbc(path: Path) -> tuple[list[tuple[int, ...]], bytes]:
    data = path.read_bytes()
    magic, record_count, field_count, record_size, string_size = struct.unpack_from("<4sIIII", data, 0)
    if magic != b"WDBC":
        raise SystemExit(f"{path}: unsupported DBC magic {magic!r}")
    if field_count != 8 or record_size != 32:
        raise SystemExit(f"{path}: expected Item.dbc layout 8x4 bytes, got fields={field_count}, record_size={record_size}")

    offset = 20
    records = [
        struct.unpack_from("<IIIiiIII", data, offset + index * record_size)
        for index in range(record_count)
    ]
    string_block = data[offset + record_count * record_size : offset + record_count * record_size + string_size]
    return records, string_block


def write_dbc(path: Path, records: list[tuple[int, ...]], string_block: bytes) -> None:
    header = struct.pack("<4sIIII", b"WDBC", len(records), 8, 32, len(string_block))
    body = b"".join(struct.pack("<IIIiiIII", *record) for record in records)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(header + body + string_block)


def main() -> None:
    source = PATCH_ITEM_DBC if PATCH_ITEM_DBC.exists() else SERVER_ITEM_DBC
    records, string_block = read_dbc(source)
    by_id = {record[0]: record for record in records}

    rows = mysql(
        """
        SELECT entry, class, subclass, SoundOverrideSubclass, Material, displayid, InventoryType, sheath
          FROM item_template
         WHERE entry = 914001
            OR entry BETWEEN 914101 AND 914999
            OR entry BETWEEN 925101 AND 934198
            OR entry BETWEEN 935001 AND 944099
            OR entry BETWEEN 945001 AND 954099
         ORDER BY entry
        """
    )
    if not rows:
        raise SystemExit("No custom starter/ranked/off-piece item rows found in world.item_template")

    for row in rows:
        entry = int(row["entry"])
        by_id[entry] = (
            entry,
            int(row["class"]),
            int(row["subclass"]),
            int(row["SoundOverrideSubclass"]),
            int(row["Material"]),
            int(row["displayid"]),
            int(row["InventoryType"]),
            int(row["sheath"]),
        )

    patched_records = [by_id[item_id] for item_id in sorted(by_id)]
    write_dbc(PATCH_ITEM_DBC, patched_records, string_block)
    write_dbc(LOCALE_PATCH_ITEM_DBC, patched_records, string_block)
    write_dbc(SERVER_ITEM_DBC, patched_records, string_block)

    verify_records, _ = read_dbc(PATCH_ITEM_DBC)
    verify_ids = {record[0] for record in verify_records}
    missing = [int(row["entry"]) for row in rows if int(row["entry"]) not in verify_ids]
    if missing:
        raise SystemExit(f"Patched Item.dbc is missing custom item rows: {missing}")

    server_verify_records, _ = read_dbc(SERVER_ITEM_DBC)
    server_verify_ids = {record[0] for record in server_verify_records}
    server_missing = [int(row["entry"]) for row in rows if int(row["entry"]) not in server_verify_ids]
    if server_missing:
        raise SystemExit(f"Server Item.dbc is missing custom item rows: {server_missing}")

    locale_verify_records, _ = read_dbc(LOCALE_PATCH_ITEM_DBC)
    locale_verify_ids = {record[0] for record in locale_verify_records}
    locale_missing = [int(row["entry"]) for row in rows if int(row["entry"]) not in locale_verify_ids]
    if locale_missing:
        raise SystemExit(f"Locale patch Item.dbc is missing custom item rows: {locale_missing}")

    print(
        f"Patched {PATCH_ITEM_DBC}, {LOCALE_PATCH_ITEM_DBC}, and {SERVER_ITEM_DBC} "
        f"with {len(rows)} custom starter/ranked/off-piece/weapon item rows."
    )


if __name__ == "__main__":
    main()
