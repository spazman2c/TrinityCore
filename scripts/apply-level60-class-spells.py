#!/usr/bin/env python3
"""Populate TrinityCore starter spells for a level-60 capped 3.3.5 realm.

The generated rows are trainable class spells with trainer ReqLevel <= 60,
excluding talents from Talent.dbc and keeping only the highest rank in each
spell rank chain. Race-specific existing rows are preserved only when their
trainer or DBC spell level is <= 60.
"""

from __future__ import annotations

import argparse
import csv
import struct
import subprocess
from collections import defaultdict
from datetime import datetime
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DBC = ROOT / "run" / "data" / "dbc"
BACKUPS = ROOT / "backups"
CONTAINER = "trinitycore-mysql"
MYSQL = ["docker", "exec", CONTAINER, "mysql", "-utrinity", "-ptrinity", "--batch", "--raw", "--skip-column-names"]
MYSQL_EXEC = ["docker", "exec", "-i", CONTAINER, "mysql", "-utrinity", "-ptrinity"]
MYSQLDUMP = ["docker", "exec", CONTAINER, "mysqldump", "--no-tablespaces", "-utrinity", "-ptrinity"]


CLASS_MASKS = {
    1: "Warrior",
    2: "Paladin",
    4: "Hunter",
    8: "Rogue",
    16: "Priest",
    32: "Death Knight",
    64: "Shaman",
    128: "Mage",
    256: "Warlock",
    1024: "Druid",
}


CLASS_SKILL_LINES = {
    1: {26, 95, 118, 256, 257},
    2: {95, 184, 267, 594},
    4: {50, 51, 95, 118, 163},
    8: {38, 39, 95, 118, 253},
    16: {56, 78, 613},
    32: {95, 118, 770, 771, 772},
    64: {95, 118, 373, 374, 375},
    128: {6, 8, 237},
    256: {354, 355, 593},
    1024: {134, 573, 574},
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


def quote(value: str) -> str:
    return "'" + value.replace("\\", "\\\\").replace("'", "\\'") + "'"


def read_dbc_records(name: str) -> tuple[list[bytes], bytes]:
    data = (DBC / name).read_bytes()
    magic, record_count, _field_count, record_size, _string_size = struct.unpack_from("<4sIIII", data, 0)
    if magic != b"WDBC":
        raise SystemExit(f"Unsupported DBC magic in {name}: {magic!r}")
    records = [data[20 + i * record_size : 20 + (i + 1) * record_size] for i in range(record_count)]
    strings = data[20 + record_count * record_size :]
    return records, strings


def dbc_string(strings: bytes, offset: int) -> str:
    if not offset:
        return ""
    end = strings.find(b"\0", offset)
    return strings[offset:end].decode("utf-8", "replace")


def load_spells() -> dict[int, dict[str, object]]:
    records, strings = read_dbc_records("Spell.dbc")
    spells = {}
    for record in records:
        spell_id = struct.unpack_from("<I", record, 0)[0]
        spell_level = struct.unpack_from("<I", record, 39 * 4)[0]
        name_offset = struct.unpack_from("<I", record, 136 * 4)[0]
        rank_offset = struct.unpack_from("<I", record, 153 * 4)[0]
        name = dbc_string(strings, name_offset)
        rank = dbc_string(strings, rank_offset)
        spells[spell_id] = {"level": spell_level, "name": name, "rank_text": rank}
    return spells


def load_skill_line_abilities() -> dict[int, list[dict[str, int]]]:
    records, _strings = read_dbc_records("SkillLineAbility.dbc")
    abilities: dict[int, list[dict[str, int]]] = defaultdict(list)
    for record in records:
        values = struct.unpack_from("<14I", record, 0)
        (
            _id,
            skill_line,
            spell_id,
            _race_mask,
            class_mask,
            _exclude_race,
            exclude_class,
            _min_rank,
            _superceded,
            _acquire_method,
            *_rest,
        ) = values
        if spell_id:
            abilities[spell_id].append(
                {
                    "skill_line": skill_line,
                    "class_mask": class_mask,
                    "exclude_class": exclude_class,
                }
            )
    return abilities


def load_talent_spells() -> set[int]:
    records, _strings = read_dbc_records("Talent.dbc")
    talent_spells = set()
    for record in records:
        ranks = struct.unpack_from("<5I", record, 4 * 4)
        talent_spells.update(spell_id for spell_id in ranks if spell_id)
    return talent_spells


def load_rank_map() -> dict[int, tuple[int, int]]:
    rows = mysql("SELECT first_spell_id, spell_id, `rank` FROM world.spell_ranks")
    rank_map = {}
    for first_spell_id, spell_id, rank in rows:
        rank_map[int(spell_id)] = (int(first_spell_id), int(rank))
    return rank_map


def load_trainer_levels() -> dict[int, int]:
    rows = mysql(
        "SELECT SpellId, MIN(ReqLevel) "
        "FROM world.trainer_spell "
        "WHERE ReqLevel BETWEEN 1 AND 60 "
        "GROUP BY SpellId"
    )
    return {int(spell_id): int(req_level) for spell_id, req_level in rows}


def load_existing_race_specific(spells: dict[int, dict[str, object]]) -> list[tuple[int, int, int, str]]:
    rows = mysql(
        "SELECT pcs.racemask, pcs.classmask, pcs.Spell, pcs.Note, MIN(ts.ReqLevel) "
        "FROM world.playercreateinfo_spell_custom pcs "
        "LEFT JOIN world.trainer_spell ts ON ts.SpellId = pcs.Spell AND ts.ReqLevel > 0 "
        "WHERE pcs.racemask <> 0 "
        "GROUP BY pcs.racemask, pcs.classmask, pcs.Spell, pcs.Note"
    )
    kept = []
    for race_mask, class_mask, spell_id, note, req_level in rows:
        spell_id_int = int(spell_id)
        spell = spells.get(spell_id_int, {"level": 0, "name": note or str(spell_id_int), "rank_text": ""})
        level = int(req_level) if req_level and req_level != "NULL" else int(spell["level"] or 0)
        if level <= 60:
            kept.append((int(race_mask), int(class_mask), spell_id_int, note or format_note(spell)))
    return kept


def format_note(spell: dict[str, object]) -> str:
    name = str(spell.get("name") or "")
    rank_text = str(spell.get("rank_text") or "")
    return f"{name} {rank_text}".strip()


def build_rows() -> tuple[list[tuple[int, int, int, str]], dict[int, int]]:
    spells = load_spells()
    abilities = load_skill_line_abilities()
    talent_spells = load_talent_spells()
    rank_map = load_rank_map()
    talent_rank_chains = {rank_map.get(spell_id, (spell_id, 0))[0] for spell_id in talent_spells}
    trainer_levels = load_trainer_levels()

    candidates: dict[int, dict[tuple[int, int], tuple[int, int, str]]] = defaultdict(dict)
    skipped_talents = 0

    for spell_id, req_level in trainer_levels.items():
        first_spell_for_talent_check = rank_map.get(spell_id, (spell_id, 0))[0]
        if spell_id in talent_spells or first_spell_for_talent_check in talent_rank_chains:
            skipped_talents += 1
            continue
        spell = spells.get(spell_id)
        if not spell:
            continue

        for ability in abilities.get(spell_id, []):
            for class_mask in CLASS_MASKS:
                if not (ability["class_mask"] & class_mask):
                    continue
                if ability["exclude_class"] & class_mask:
                    continue
                if ability["skill_line"] not in CLASS_SKILL_LINES[class_mask]:
                    continue

                first_spell, rank = rank_map.get(spell_id, (spell_id, 0))
                key = (first_spell, ability["skill_line"])
                previous = candidates[class_mask].get(key)
                note = format_note(spell)
                value = (rank, spell_id, note)
                if previous is None or value[:2] > previous[:2]:
                    candidates[class_mask][key] = value

    rows: list[tuple[int, int, int, str]] = []
    counts = {}
    for class_mask, class_name in CLASS_MASKS.items():
        class_rows = []
        for _key, (_rank, spell_id, note) in sorted(candidates[class_mask].items(), key=lambda item: item[1][1]):
            class_rows.append((0, class_mask, spell_id, note))
        rows.extend(class_rows)
        counts[class_mask] = len(class_rows)

    rows.extend(load_existing_race_specific(spells))
    return rows, counts


def backup_table(stamp: str) -> Path:
    BACKUPS.mkdir(exist_ok=True)
    path = BACKUPS / f"world.playercreateinfo_spell_custom.before-level60-class-spells.{stamp}.sql"
    with path.open("w", encoding="utf-8") as handle:
        subprocess.run(MYSQLDUMP + ["world", "playercreateinfo_spell_custom"], cwd=ROOT, text=True, stdout=handle, check=True)
    return path


def build_sql(rows: list[tuple[int, int, int, str]]) -> str:
    values = ",\n".join(
        f"({race_mask}, {class_mask}, {spell_id}, {quote(note)})"
        for race_mask, class_mask, spell_id, note in rows
    )
    return (
        "START TRANSACTION;\n"
        "TRUNCATE TABLE playercreateinfo_spell_custom;\n"
        "INSERT INTO playercreateinfo_spell_custom (racemask, classmask, Spell, Note) VALUES\n"
        f"{values};\n"
        "COMMIT;\n"
    )


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--apply", action="store_true", help="write level-60 class spells to MySQL")
    args = parser.parse_args()

    rows, counts = build_rows()
    print("Generated level-60 class spell rows:")
    for class_mask, count in counts.items():
        print(f"{class_mask:>4} {CLASS_MASKS[class_mask]:<12} {count}")
    print(f"Race-specific rows kept: {sum(1 for race_mask, *_ in rows if race_mask != 0)}")
    print(f"Total rows: {len(rows)}")

    if not args.apply:
        print("Dry run only. Re-run with --apply to write these changes.")
        return

    stamp = datetime.now().strftime("%Y%m%d-%H%M%S")
    backup = backup_table(stamp)
    execute_sql(build_sql(rows))
    print(f"Backed up {backup}")
    print("Applied level-60 class starter spells.")


if __name__ == "__main__":
    main()
