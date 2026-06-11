#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BACKUP_DIR="${MYSQL_BACKUP_DIR:-$ROOT_DIR/backups/mysql}"
RETENTION_DAYS="${MYSQL_BACKUP_RETENTION_DAYS:-14}"
CONTAINER="${MYSQL_CONTAINER:-trinitycore-mysql}"
MYSQL_BACKUP_USER="${MYSQL_BACKUP_USER:-${MYSQL_TRINITY_USER:-trinity}}"
MYSQL_BACKUP_PASSWORD="${MYSQL_BACKUP_PASSWORD:-${MYSQL_TRINITY_PASSWORD:-trinity}}"
DATABASES="${MYSQL_BACKUP_DATABASES:-auth characters world}"

STAMP="$(date -u +"%Y%m%dT%H%M%SZ")"
TARGET="$BACKUP_DIR/$STAMP"

mkdir -p "$TARGET"

for db in $DATABASES; do
  echo "Backing up $db..."
  docker exec "$CONTAINER" mysqldump \
    -u"$MYSQL_BACKUP_USER" \
    -p"$MYSQL_BACKUP_PASSWORD" \
    --single-transaction \
    --quick \
    --routines \
    --triggers \
    --events \
    --hex-blob \
    --no-tablespaces \
    --default-character-set=utf8mb4 \
    "$db" | gzip -9 > "$TARGET/$db.sql.gz"
done

find "$BACKUP_DIR" -mindepth 1 -maxdepth 1 -type d -mtime +"$RETENTION_DAYS" -print -exec rm -rf {} +

echo "Backup written to $TARGET"
