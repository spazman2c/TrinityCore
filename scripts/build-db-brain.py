#!/usr/bin/env python3
"""Generate a local TrinityCore database knowledge pack.

The script introspects the local Docker MySQL container used by this project and
emits searchable Markdown plus JSON metadata under docs/trinitycore-db-brain.
"""

from __future__ import annotations

import csv
import json
import re
import subprocess
from collections import defaultdict
from datetime import datetime, timezone
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs" / "trinitycore-db-brain"
CONTAINER = "trinitycore-mysql"
MYSQL = ["docker", "exec", CONTAINER, "mysql", "-utrinity", "-ptrinity", "--batch", "--raw", "--skip-column-names"]
SCHEMAS = ("auth", "characters", "world")
SAMPLE_ROWS = 5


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
    rows: list[list[str]] = []
    for row in csv.reader(result.stdout.splitlines(), delimiter="\t"):
        rows.append(["" if value == "NULL" else value for value in row])
    return rows


def mysql_optional(query: str) -> list[list[str]] | None:
    try:
        return mysql(query)
    except subprocess.CalledProcessError:
        return None


def qident(name: str) -> str:
    return "`" + name.replace("`", "``") + "`"


def md_table(headers: list[str], rows: list[list[object]]) -> str:
    if not rows:
        return "_None found._\n"
    lines = [
        "| " + " | ".join(headers) + " |",
        "| " + " | ".join(["---"] * len(headers)) + " |",
    ]
    for row in rows:
        cells = []
        for value in row:
            text = str(value)
            text = text.replace("\n", " ").replace("|", "\\|")
            if len(text) > 180:
                text = text[:177] + "..."
            cells.append(text)
        lines.append("| " + " | ".join(cells) + " |")
    return "\n".join(lines) + "\n"


def sql_string(value: str) -> str:
    return "'" + value.replace("\\", "\\\\").replace("'", "\\'") + "'"


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "tables").mkdir(exist_ok=True)

    generated_at = datetime.now(timezone.utc).isoformat()

    columns_query = f"""
SELECT table_schema, table_name, ordinal_position, column_name, column_type,
       is_nullable, column_key, column_default, extra, column_comment
FROM information_schema.columns
WHERE table_schema IN ({",".join(sql_string(schema) for schema in SCHEMAS)})
ORDER BY table_schema, table_name, ordinal_position;
"""
    columns = mysql(columns_query)

    tables_query = f"""
SELECT table_schema, table_name, table_type, table_rows, data_length, index_length, table_comment
FROM information_schema.tables
WHERE table_schema IN ({",".join(sql_string(schema) for schema in SCHEMAS)})
ORDER BY table_schema, table_name;
"""
    tables = mysql(tables_query)

    index_query = f"""
SELECT table_schema, table_name, index_name, non_unique, seq_in_index, column_name
FROM information_schema.statistics
WHERE table_schema IN ({",".join(sql_string(schema) for schema in SCHEMAS)})
ORDER BY table_schema, table_name, index_name, seq_in_index;
"""
    indexes = mysql(index_query)

    metadata: dict[str, object] = {
        "generated_at": generated_at,
        "schemas": {},
    }

    table_columns: dict[tuple[str, str], list[dict[str, str]]] = defaultdict(list)
    for schema, table, pos, name, col_type, nullable, key, default, extra, comment in columns:
        table_columns[(schema, table)].append(
            {
                "ordinal": pos,
                "name": name,
                "type": col_type,
                "nullable": nullable,
                "key": key,
                "default": default,
                "extra": extra,
                "comment": comment,
            }
        )

    table_indexes: dict[tuple[str, str], dict[str, list[str]]] = defaultdict(lambda: defaultdict(list))
    for schema, table, index_name, non_unique, seq, column in indexes:
        label = index_name if non_unique == "0" else f"{index_name} (nonunique)"
        table_indexes[(schema, table)][label].append(column)

    table_info = {}
    for schema, table, table_type, est_rows, data_len, index_len, comment in tables:
        count_result = mysql_optional(f"SELECT COUNT(*) FROM {qident(schema)}.{qident(table)};")
        count = count_result[0][0] if count_result else ""
        table_info[(schema, table)] = {
            "type": table_type,
            "estimated_rows": est_rows,
            "row_count": int(count) if count != "" else None,
            "data_length": int(data_len or 0),
            "index_length": int(index_len or 0),
            "comment": comment,
        }

    for schema in SCHEMAS:
        metadata["schemas"][schema] = {"tables": {}}

    overview_rows = []
    for schema in SCHEMAS:
        schema_tables = [table for s, table in sorted(table_info) if s == schema]
        for table in schema_tables:
            key = (schema, table)
            info = table_info[key]
            cols = table_columns[key]
            indexes_for_table = table_indexes[key]
            primary = indexes_for_table.get("PRIMARY", [])
            order_by = ", ".join(qident(col) for col in primary[:2]) if primary else "1"

            sample = []
            if info["row_count"]:
                sample_result = mysql_optional(
                    f"SELECT * FROM {qident(schema)}.{qident(table)} "
                    f"ORDER BY {order_by} LIMIT {SAMPLE_ROWS};"
                )
                sample = sample_result or []

            profile = {
                "schema": schema,
                "table": table,
                "type": info["type"],
                "row_count": info["row_count"],
                "data_length": info["data_length"],
                "index_length": info["index_length"],
                "columns": cols,
                "indexes": dict(indexes_for_table),
                "sample_rows": sample,
            }
            metadata["schemas"][schema]["tables"][table] = profile

            overview_rows.append(
                [
                    schema,
                    table,
                    "" if info["row_count"] is None else info["row_count"],
                    len(cols),
                    ", ".join(primary) if primary else "",
                    info["data_length"],
                ]
            )

            table_md = [
                f"# {schema}.{table}",
                "",
                f"- Type: `{info['type']}`",
                f"- Rows: `{info['row_count']}`",
                f"- Columns: `{len(cols)}`",
                f"- Primary key: `{', '.join(primary) if primary else 'none'}`",
                f"- Data bytes: `{info['data_length']}`",
                f"- Index bytes: `{info['index_length']}`",
                "",
                "## Columns",
                md_table(
                    ["#", "Name", "Type", "Null", "Key", "Default", "Extra", "Comment"],
                    [
                        [
                            col["ordinal"],
                            col["name"],
                            col["type"],
                            col["nullable"],
                            col["key"],
                            col["default"],
                            col["extra"],
                            col["comment"],
                        ]
                        for col in cols
                    ],
                ),
                "## Indexes",
                md_table(
                    ["Index", "Columns"],
                    [[name, ", ".join(columns)] for name, columns in sorted(indexes_for_table.items())],
                ),
            ]
            if sample:
                table_md.extend(
                    [
                        "## Sample Rows",
                        md_table([col["name"] for col in cols], sample),
                    ]
                )
            else:
                table_md.extend(["## Sample Rows", "_Table is empty._\n"])

            (OUT / "tables" / f"{schema}.{table}.md").write_text("\n".join(table_md), encoding="utf-8")

    (OUT / "schema.json").write_text(json.dumps(metadata, indent=2), encoding="utf-8")

    by_schema = defaultdict(list)
    for row in overview_rows:
        by_schema[row[0]].append(row)

    tables_md = ["# TrinityCore Table Inventory", "", f"Generated: `{generated_at}`", ""]
    for schema in SCHEMAS:
        tables_md.extend(
            [
                f"## {schema}",
                md_table(
                    ["Schema", "Table", "Rows", "Columns", "Primary Key", "Data Bytes"],
                    by_schema[schema],
                ),
            ]
        )
    (OUT / "tables.md").write_text("\n".join(tables_md), encoding="utf-8")

    domains = {
        "Account and Login": ["account", "realm", "rbac", "battlenet", "ip"],
        "Characters": ["character", "guild", "arena", "mail", "auction", "petition"],
        "Creatures and NPCs": ["creature", "npc", "gossip", "trainer", "vendor"],
        "Game Objects": ["gameobject", "pool", "spawn"],
        "Items and Loot": ["item", "loot", "disenchant", "prospect", "milling"],
        "Quests": ["quest", "conditions"],
        "Spells and Skills": ["spell", "skill", "talent", "achievement"],
        "World and Travel": ["map", "zone", "graveyard", "transport", "taxi", "areatrigger"],
        "Scripts and SmartAI": ["script", "smart", "waypoint", "event"],
    }
    domain_rows = []
    for label, patterns in domains.items():
        matched = []
        for schema, table, rows, col_count, primary, data_bytes in overview_rows:
            haystack = table.lower()
            if any(pattern in haystack for pattern in patterns):
                matched.append(f"{schema}.{table} ({rows})")
        domain_rows.append([label, "; ".join(matched[:40]) + ("; ..." if len(matched) > 40 else "")])

    readme = [
        "# TrinityCore Database Brain",
        "",
        f"Generated from the local MySQL container on `{generated_at}`.",
        "",
        "This folder is a local, searchable knowledge pack for the TrinityCore `auth`, `characters`, and `world` databases. It is meant to be used before edits so we can inspect the exact schema, key columns, indexes, and representative values that exist in this install.",
        "",
        "## Files",
        "",
        "- `schema.json`: machine-readable full schema, indexes, row counts, and sample rows.",
        "- `tables.md`: all tables with row counts, column counts, primary keys, and sizes.",
        "- `tables/*.md`: one profile per table with columns, indexes, and sample rows.",
        "",
        "## Fast Search",
        "",
        "```bash",
        "rg -n \"quest_template|creature_template|realmlist|item_template\" docs/trinitycore-db-brain",
        "```",
        "",
        "## Major Domains",
        "",
        md_table(["Domain", "Likely Tables"], domain_rows),
        "## Editing Posture",
        "",
        "- Prefer editing template/reference data in `world` for game content changes.",
        "- Prefer editing live character/account state in `characters` or `auth` only when the request is specifically about accounts, realms, characters, inventory, mail, guilds, auctions, or bans.",
        "- Check each table profile before writing SQL; TrinityCore tables often use composite primary keys and flag fields.",
        "- For high-risk edits, create a SQL backup first with `mysqldump` for the target tables.",
    ]
    (OUT / "README.md").write_text("\n".join(readme), encoding="utf-8")

    helper = ROOT / "scripts" / "db-brain-search.sh"
    helper.write_text(
        "#!/usr/bin/env bash\n"
        "set -euo pipefail\n"
        "cd \"$(dirname \"$0\")/..\"\n"
        "if [ \"$#\" -eq 0 ]; then\n"
        "  echo \"Usage: scripts/db-brain-search.sh <pattern>\" >&2\n"
        "  exit 2\n"
        "fi\n"
        "rg -n --glob '*.md' --glob '*.json' \"$*\" docs/trinitycore-db-brain\n",
        encoding="utf-8",
    )
    helper.chmod(0o755)

    print(f"Wrote {OUT}")
    print(f"Tables profiled: {len(overview_rows)}")
    print(f"Columns profiled: {sum(len(cols) for cols in table_columns.values())}")


if __name__ == "__main__":
    main()
