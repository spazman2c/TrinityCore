#!/usr/bin/env python3
"""Patch ranked Tier 1 item sets and scaled set-bonus spells into DBC files."""

from __future__ import annotations

import csv
import shutil
import struct
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CONTAINER = "trinitycore-mysql"

SERVER_ITEMSET_DBC = ROOT / "run" / "data" / "dbc" / "ItemSet.dbc"
SERVER_SPELL_DBC = ROOT / "run" / "data" / "dbc" / "Spell.dbc"
PATCH_ITEMSET_DBC = ROOT / "downloads" / "patch-x-stage" / "DBFilesClient" / "ItemSet.dbc"
PATCH_SPELL_DBC = ROOT / "downloads" / "patch-x-stage" / "DBFilesClient" / "Spell.dbc"

CUSTOM_ITEMSET_BASE = 925000
CUSTOM_SPELL_BASE = 930000

CLASS_BASE_ITEMSET = {
    1: 209,   # Warrior
    2: 208,   # Paladin
    3: 206,   # Hunter
    4: 204,   # Rogue
    5: 202,   # Priest
    6: 209,   # Death Knight inspection shell; DKs are disabled in character creation.
    7: 207,   # Shaman
    8: 201,   # Mage
    9: 203,   # Warlock
    11: 205,  # Druid
}

CLASS_ORDER = [1, 2, 3, 4, 5, 6, 7, 8, 9, 11]

SET_MULTIPLIERS = {
    1: 1.00,
    2: 1.20,
    3: 1.45,
    4: 1.75,
    5: 2.10,
    6: 2.50,
    7: 3.00,
    8: 3.55,
    9: 4.20,
    10: 5.00,
}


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
            f"{path}: expected {expected_fields} fields/{expected_record_size} bytes, "
            f"got {field_count} fields/{record_size} bytes"
        )

    records_start = 20
    strings_start = records_start + record_count * record_size
    records = [
        struct.unpack_from("<" + "I" * field_count, data, records_start + index * record_size)
        for index in range(record_count)
    ]
    strings = bytearray(data[strings_start : strings_start + string_size])
    return records, strings


def write_dbc(path: Path, records: list[tuple[int, ...]], strings: bytearray) -> None:
    field_count = len(records[0]) if records else 0
    record_size = field_count * 4
    header = struct.pack("<4sIIII", b"WDBC", len(records), field_count, record_size, len(strings))
    body = b"".join(struct.pack("<" + "I" * field_count, *record) for record in records)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(header + body + strings)


def string_at(strings: bytearray, offset: int) -> str:
    if offset == 0:
        return ""
    end = strings.find(b"\0", offset)
    return strings[offset:end].decode("utf-8", errors="replace")


def append_string(strings: bytearray, value: str) -> int:
    if not value:
        return 0
    offset = len(strings)
    strings.extend(value.encode("utf-8") + b"\0")
    return offset


def signed(value: int) -> int:
    return struct.unpack("<i", struct.pack("<I", value))[0]


def unsigned(value: int) -> int:
    return struct.unpack("<I", struct.pack("<i", value))[0]


def custom_itemset_id(rank: int, class_id: int) -> int:
    return CUSTOM_ITEMSET_BASE + ((rank - 1) * 100) + class_id


def custom_spell_id(rank: int, source_spell_id: int, spell_index: dict[int, int]) -> int:
    return CUSTOM_SPELL_BASE + (rank * 100) + spell_index[source_spell_id]


def scale_basepoint(source_spell_id: int, rank: int, effect_index: int, raw_value: int) -> int:
    value = signed(raw_value)
    if value == 0:
        return raw_value

    # Druid Thorns bonus: tooltip is base points + 1. Rank 10 should read 34.
    if source_spell_id == 23557 and effect_index == 0:
        display_value = round(4 + ((rank - 1) * (30 / 9)))
        return unsigned(max(1, display_value - 1))
    if source_spell_id == 23557 and effect_index == 1:
        return raw_value

    multiplier = SET_MULTIPLIERS[rank]

    if value > 0:
        return unsigned(max(1, round(value * multiplier)))

    magnitude = abs(value)
    if magnitude > 500:
        return raw_value

    capped = min(95, round(magnitude * min(multiplier, 1.75)))
    return unsigned(-capped)


def patch_spell_file(path: Path, source_spell_ids: list[int], spell_index: dict[int, int]) -> None:
    records, strings = read_dbc(path, 234, 936)
    by_id = {record[0]: record for record in records}

    missing = [spell_id for spell_id in source_spell_ids if spell_id not in by_id]
    if missing:
        raise SystemExit(f"{path}: missing source spell rows {missing}")

    custom_ids = {
        custom_spell_id(rank, spell_id, spell_index)
        for rank in range(1, 11)
        for spell_id in source_spell_ids
    }
    kept = [record for record in records if record[0] not in custom_ids]

    for rank in range(1, 11):
        for spell_id in source_spell_ids:
            values = list(by_id[spell_id])
            values[0] = custom_spell_id(rank, spell_id, spell_index)
            for effect_index, field_index in enumerate((80, 81, 82)):
                values[field_index] = scale_basepoint(spell_id, rank, effect_index, values[field_index])
            kept.append(tuple(values))

    kept.sort(key=lambda record: record[0])
    write_dbc(path, kept, strings)
    print(f"Patched {path}: {len(records)} -> {len(kept)} Spell.dbc records")


def patch_itemset_file(
    path: Path,
    gear_by_rank_class: dict[tuple[int, int], dict[str, object]],
    source_spell_ids: list[int],
    spell_index: dict[int, int],
) -> None:
    records, strings = read_dbc(path, 53, 212)
    base_by_id = {record[0]: record for record in records}
    kept = [record for record in records if not (CUSTOM_ITEMSET_BASE <= record[0] < CUSTOM_ITEMSET_BASE + 1000)]

    for rank in range(1, 11):
        for class_id in CLASS_ORDER:
            key = (rank, class_id)
            if key not in gear_by_rank_class:
                continue

            base_id = CLASS_BASE_ITEMSET[class_id]
            source = list(base_by_id[base_id])
            row = [0] * 53
            row[0] = custom_itemset_id(rank, class_id)

            set_name = f"{gear_by_rank_class[key]['set_name']} +{rank}"
            row[1] = append_string(strings, set_name)
            for index in range(2, 17):
                row[index] = 0
            row[17] = source[17]

            items = list(gear_by_rank_class[key]["items"])
            for offset in range(17):
                row[18 + offset] = items[offset] if offset < len(items) else 0

            for offset in range(8):
                source_spell_id = source[35 + offset]
                row[35 + offset] = (
                    custom_spell_id(rank, source_spell_id, spell_index)
                    if source_spell_id in source_spell_ids
                    else 0
                )
                row[43 + offset] = source[43 + offset]

            row[51] = source[51]
            row[52] = source[52]
            kept.append(tuple(row))

    kept.sort(key=lambda record: record[0])
    write_dbc(path, kept, strings)
    print(f"Patched {path}: {len(records)} -> {len(kept)} ItemSet.dbc records")


def main() -> None:
    rows = mysql(
        """
        SELECT g.gear_rank, g.class_id, g.set_name, g.item_entry, i.InventoryType
          FROM psx_tier1_ranked_gear g
          JOIN item_template i ON i.entry = g.item_entry
         ORDER BY g.gear_rank, g.class_id, i.InventoryType, g.item_entry
        """
    )
    if not rows:
        raise SystemExit("No ranked Tier 1 gear rows found")

    gear_by_rank_class: dict[tuple[int, int], dict[str, object]] = {}
    for row in rows:
        key = (int(row["gear_rank"]), int(row["class_id"]))
        bucket = gear_by_rank_class.setdefault(key, {"set_name": row["set_name"], "items": []})
        bucket["items"].append(int(row["item_entry"]))

    base_records, _ = read_dbc(SERVER_ITEMSET_DBC, 53, 212)
    base_by_id = {record[0]: record for record in base_records}
    source_spell_ids = sorted(
        {
            spell_id
            for class_id in CLASS_ORDER
            for spell_id in base_by_id[CLASS_BASE_ITEMSET[class_id]][35:43]
            if spell_id
        }
    )
    spell_index = {spell_id: index + 1 for index, spell_id in enumerate(source_spell_ids)}

    patch_spell_file(SERVER_SPELL_DBC, source_spell_ids, spell_index)
    patch_spell_file(PATCH_SPELL_DBC, source_spell_ids, spell_index)
    patch_itemset_file(SERVER_ITEMSET_DBC, gear_by_rank_class, source_spell_ids, spell_index)
    PATCH_ITEMSET_DBC.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(SERVER_ITEMSET_DBC, PATCH_ITEMSET_DBC)
    print(f"Copied patched ItemSet.dbc into {PATCH_ITEMSET_DBC}")


if __name__ == "__main__":
    main()
