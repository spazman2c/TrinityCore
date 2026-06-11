#!/usr/bin/env zsh
set -euo pipefail

cd "$(dirname "$0")/.."

if [[ -f .env ]]; then
  set -a
  source .env
  set +a
fi

mysql_bin="${MYSQL_BIN:-}"
if [[ -z "$mysql_bin" ]]; then
  if [[ -x /opt/homebrew/opt/mysql-client/bin/mysql ]]; then
    mysql_bin=/opt/homebrew/opt/mysql-client/bin/mysql
  elif command -v mysql >/dev/null 2>&1; then
    mysql_bin="$(command -v mysql)"
  else
    echo "mysql client not found. Install mysql-client or set MYSQL_BIN." >&2
    exit 1
  fi
fi

mysql_host="${MYSQL_BIND:-127.0.0.1}"
mysql_port="${MYSQL_PORT:-3306}"
root_password="${MYSQL_ROOT_PASSWORD:-dev-only-change-this-root-password}"
tswow_user="${MYSQL_TSWOW_USER:-tswow}"
tswow_password="${MYSQL_TSWOW_PASSWORD:-tswow}"

mysql_escape() {
  printf '%s' "$1" | sed "s/'/''/g"
}

tswow_user_escaped="$(mysql_escape "$tswow_user")"
tswow_password_escaped="$(mysql_escape "$tswow_password")"

sql=$(cat <<SQL
CREATE USER IF NOT EXISTS '${tswow_user_escaped}'@'%' IDENTIFIED BY '${tswow_password_escaped}';
ALTER USER '${tswow_user_escaped}'@'%' IDENTIFIED BY '${tswow_password_escaped}';
GRANT ALL PRIVILEGES ON *.* TO '${tswow_user_escaped}'@'%' WITH GRANT OPTION;
FLUSH PRIVILEGES;
SQL
)

if ! "$mysql_bin" \
  -h "$mysql_host" \
  -P "$mysql_port" \
  -uroot \
  -p"$root_password" <<<"$sql"; then
  echo "Root TCP login failed; trying Docker Compose socket access..."
  if ! docker compose ps mysql >/dev/null 2>&1; then
    echo "Docker Compose mysql service was not found. Set MYSQL_ROOT_PASSWORD correctly and rerun." >&2
    exit 1
  fi

  if ! docker compose exec -T mysql sh -lc 'mysql --protocol=socket -uroot -p"$MYSQL_ROOT_PASSWORD"' <<<"$sql" \
    && ! docker compose exec -T mysql sh -lc 'mysql --protocol=socket -uroot' <<<"$sql"; then
    cat >&2 <<MSG
Could not authenticate as MySQL root.

This existing Docker volume appears to use a root password different from the
current MYSQL_ROOT_PASSWORD environment value. Set MYSQL_ROOT_PASSWORD to the
original root password for this volume and rerun:

  MYSQL_ROOT_PASSWORD=... ./scripts/create-tswow-db-user.sh

No TSWoW database user was created.
MSG
    exit 1
  fi
fi

echo "Created/updated MySQL user '$tswow_user' for local TSWoW development."
