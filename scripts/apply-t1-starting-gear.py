#!/usr/bin/env python3
"""Assign classic Tier 1 armor as TrinityCore starting gear by class.

This updates:
- world.playercreateinfo_item for class-specific starter items
- world.playercreateinfo_skills for level-60 mail/plate armor proficiency gaps

Run with --apply to write changes. Without --apply, it only validates and prints
the planned rows.
"""

from __future__ import annotations

import argparse
import csv
import struct
import subprocess
from datetime import datetime
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
BACKUPS = ROOT / "backups"
CONTAINER = "trinitycore-mysql"
MYSQL = ["docker", "exec", CONTAINER, "mysql", "-utrinity", "-ptrinity", "--batch", "--raw", "--skip-column-names"]
MYSQL_EXEC = ["docker", "exec", "-i", CONTAINER, "mysql", "-utrinity", "-ptrinity"]
MYSQLDUMP = ["docker", "exec", CONTAINER, "mysqldump", "--no-tablespaces", "-utrinity", "-ptrinity"]


CLASS_MASKS = {
    1: 1,       # Warrior
    2: 2,       # Paladin
    3: 4,       # Hunter
    4: 8,       # Rogue
    5: 16,      # Priest
    7: 64,      # Shaman
    8: 128,     # Mage
    9: 256,     # Warlock
    11: 1024,   # Druid
}


T1_SETS = {
    1: ("Warrior", "Battlegear of Might", [16861, 16862, 16863, 16864, 16865, 16866, 16867, 16868]),
    2: ("Paladin", "Lawbringer Armor", [16853, 16854, 16855, 16856, 16857, 16858, 16859, 16860]),
    3: ("Hunter", "Giantstalker Armor", [16845, 16846, 16847, 16848, 16849, 16850, 16851, 16852]),
    4: ("Rogue", "Nightslayer Armor", [16820, 16821, 16822, 16823, 16824, 16825, 16826, 16827]),
    5: ("Priest", "Vestments of Prophecy", [16811, 16812, 16813, 16814, 16815, 16816, 16817, 16819]),
    7: ("Shaman", "The Earthfury", [16837, 16838, 16839, 16840, 16841, 16842, 16843, 16844]),
    8: ("Mage", "Arcanist Regalia", [16795, 16796, 16797, 16798, 16799, 16800, 16801, 16802]),
    9: ("Warlock", "Felheart Raiment", [16803, 16804, 16805, 16806, 16807, 16808, 16809, 16810]),
    11: ("Druid", "Cenarion Raiment", [16828, 16829, 16830, 16831, 16833, 16834, 16835, 16836]),
}


STARTING_SKILLS = [
    # raceMask, classMask, skill, rank, comment
    (0, 3, 293, 0, "Private Server X level 60 full start: Warrior/Paladin Plate"),
    (0, 68, 413, 0, "Private Server X level 60 full start: Hunter/Shaman Mail"),
    (0, 4, 45, 0, "Private Server X level 60 full start: Hunter Bows"),
    (0, 4, 136, 0, "Private Server X level 60 full start: Hunter Staves"),
    (0, 1, 46, 0, "Private Server X level 60 full start: Warrior Guns"),
]


EXTRA_KITS = {
    # Neck, cloak, rings, trinkets, weapons/offhands/ranged.
    1: [18404, 17102, 17063, 18821, 11815, 11810, 18348, 17066, 17072],
    2: [17109, 18510, 19140, 13178, 18371, 18472, 17105, 17066],
    3: [18404, 17102, 17063, 18821, 13965, 18473, 18715, 18713],
    4: [18404, 17102, 17063, 18821, 13965, 11815, 18816, 18805, 25877],
    5: [17109, 18510, 19140, 13178, 12930, 18371, 17105, 19312, 23009],
    7: [17109, 18510, 19140, 13178, 18371, 18471, 17105, 19312],
    8: [18814, 17078, 19147, 942, 18820, 12930, 18842, 19130],
    9: [18814, 17078, 19147, 942, 18820, 12930, 19356, 22821],
    11: [17109, 18510, 19140, 13178, 18371, 18470, 20581],
}


KEEP_DEFAULT_OUTFIT_ITEMS = {
    6948,  # Hearthstone
}


def mysql(query: str) -> list[list[str]]:
    result = subprocess.run(
        MYSQL + ["-e", query],
        cwd=ROOT,
        text=True,
        encoding="utf-8",
        errors="replace",
        capture_output=True,
        check=True,
    )
    return list(csv.reader(result.stdout.splitlines(), delimiter="\t"))


def execute_sql(sql: str) -> None:
    subprocess.run(MYSQL_EXEC + ["world"], cwd=ROOT, input=sql, text=True, check=True)


def sql_list(values: list[int]) -> str:
    return ",".join(str(value) for value in values)


def quote(value: str) -> str:
    return "'" + value.replace("\\", "\\\\").replace("'", "\\'") + "'"


def load_default_outfit_removals() -> list[tuple[int, int, int]]:
    """Return exact race/class starter outfit item removals from CharStartOutfit.dbc."""
    path = ROOT / "run" / "data" / "dbc" / "CharStartOutfit.dbc"
    data = path.read_bytes()
    magic, record_count, _field_count, record_size, _string_size = struct.unpack_from("<4sIIII", data, 0)
    if magic != b"WDBC":
        raise SystemExit(f"Unsupported DBC magic in {path}: {magic!r}")

    items_by_race_class: dict[tuple[int, int], list[set[int]]] = {}
    offset = 20
    for index in range(record_count):
        record = data[offset + index * record_size : offset + (index + 1) * record_size]
        race = record[4]
        class_id = record[5]
        if class_id not in T1_SETS:
            continue
        item_ids = struct.unpack_from("<24i", record, 8)
        items_by_race_class.setdefault((race, class_id), []).append(
            {item_id for item_id in item_ids if item_id > 0 and item_id not in KEEP_DEFAULT_OUTFIT_ITEMS}
        )

    removals: set[tuple[int, int, int]] = set()
    for (race, class_id), gender_item_sets in items_by_race_class.items():
        shared_items = set.intersection(*gender_item_sets)
        for item_id in shared_items:
            removals.add((race, class_id, item_id))

    return sorted(removals)


def backup_table(database: str, table: str, stamp: str) -> Path:
    BACKUPS.mkdir(exist_ok=True)
    path = BACKUPS / f"{database}.{table}.before-t1-starting-gear.{stamp}.sql"
    with path.open("w", encoding="utf-8") as handle:
        subprocess.run(MYSQLDUMP + [database, table], cwd=ROOT, text=True, stdout=handle, check=True)
    return path


def validate_items() -> dict[int, dict[str, str]]:
    all_items = sorted(
        {item for _, _, items in T1_SETS.values() for item in items}
        | {item for items in EXTRA_KITS.values() for item in items}
    )
    rows = mysql(
        "SELECT entry, name, itemset, AllowableClass, RequiredLevel, InventoryType "
        f"FROM world.item_template WHERE entry IN ({sql_list(all_items)}) ORDER BY entry;"
    )
    items = {
        int(entry): {
            "name": name,
            "itemset": itemset,
            "allowable_class": allowable_class,
            "required_level": required_level,
            "inventory_type": inventory_type,
        }
        for entry, name, itemset, allowable_class, required_level, inventory_type in rows
    }

    missing = [item for item in all_items if item not in items]
    if missing:
        raise SystemExit(f"Missing item_template rows: {missing}")

    for class_id, (class_name, set_name, item_ids) in T1_SETS.items():
        class_mask = CLASS_MASKS[class_id]
        for item_id in item_ids + EXTRA_KITS[class_id]:
            item = items[item_id]
            if int(item["required_level"]) > 60:
                raise SystemExit(f"{item_id} {item['name']} requires level {item['required_level']}, above 60")
            allowable_class = int(item["allowable_class"])
            if allowable_class not in (-1, 32767) and allowable_class & class_mask != class_mask:
                raise SystemExit(f"{item_id} {item['name']} is not allowed for {class_name}")
        print(f"{class_name}: {set_name} + full kit ({len(item_ids) + len(EXTRA_KITS[class_id])} items) validated")

    return items


def build_sql() -> str:
    outfit_removals = load_default_outfit_removals()
    all_managed_items = sorted(
        {item for _, _, items in T1_SETS.values() for item in items}
        | {item for items in EXTRA_KITS.values() for item in items}
    )
    managed_classes = sorted(T1_SETS)

    lines = [
        "START TRANSACTION;",
        "",
        "-- Remove previously managed class-wide full-kit starter rows, then reinsert the desired mapping.",
        "DELETE FROM playercreateinfo_item",
        f"WHERE race = 0 AND class IN ({sql_list(managed_classes)}) AND itemid IN ({sql_list(all_managed_items)});",
        "",
        "-- Remove previously managed exact starter-outfit removals.",
        "DELETE FROM playercreateinfo_item",
        f"WHERE amount = -1 AND class IN ({sql_list(managed_classes)});",
        "",
    ]

    values = []
    for race, class_id, item_id in outfit_removals:
        values.append(f"({race}, {class_id}, {item_id}, -1)")

    for class_id, (_class_name, _set_name, item_ids) in T1_SETS.items():
        for item_id in item_ids + EXTRA_KITS[class_id]:
            values.append(f"(0, {class_id}, {item_id}, 1)")

    lines.extend(
        [
            "INSERT INTO playercreateinfo_item (race, class, itemid, amount) VALUES",
            ",\n".join(values) + ";",
            "",
            "-- Level-60 T1 armor proficiencies needed at character creation.",
        ]
    )

    for race_mask, class_mask, skill, rank, comment in STARTING_SKILLS:
        lines.append(
            "INSERT INTO playercreateinfo_skills (raceMask, classMask, skill, `rank`, `comment`) "
            f"VALUES ({race_mask}, {class_mask}, {skill}, {rank}, {quote(comment)}) "
            "ON DUPLICATE KEY UPDATE `rank` = VALUES(`rank`), `comment` = VALUES(`comment`);"
        )

    lines.extend(["", "COMMIT;", ""])
    return "\n".join(lines)


def print_summary(items: dict[int, dict[str, str]]) -> None:
    for class_id, (class_name, set_name, item_ids) in T1_SETS.items():
        item_names = ", ".join(items[item_id]["name"] for item_id in item_ids + EXTRA_KITS[class_id])
        print(f"{class_id:>2} {class_name:<8} {set_name}: {item_names}")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--apply", action="store_true", help="write the starter gear rows to MySQL")
    args = parser.parse_args()

    items = validate_items()
    print_summary(items)

    sql = build_sql()
    if not args.apply:
        print("\nDry run only. Re-run with --apply to write these changes.")
        return

    stamp = datetime.now().strftime("%Y%m%d-%H%M%S")
    item_backup = backup_table("world", "playercreateinfo_item", stamp)
    skills_backup = backup_table("world", "playercreateinfo_skills", stamp)
    execute_sql(sql)
    print(f"Backed up {item_backup}")
    print(f"Backed up {skills_backup}")
    print("Applied T1 starting gear and armor proficiency rows.")


if __name__ == "__main__":
    main()
