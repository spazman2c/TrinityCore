#!/usr/bin/env bash
set -euo pipefail

CONTAINER="${MYSQL_CONTAINER:-trinitycore-mysql}"
MYSQL_ROOT_PASSWORD="${MYSQL_ROOT_PASSWORD:-trinity}"
TRINITY_APP_USER="${TRINITY_APP_DB_USER:-trinity_runtime}"
TRINITY_APP_PASS="${TRINITY_APP_DB_PASSWORD:-change-this-trinity-runtime-password}"

docker exec -i "$CONTAINER" mysql -uroot -p"$MYSQL_ROOT_PASSWORD" <<SQL
CREATE USER IF NOT EXISTS '${TRINITY_APP_USER}'@'%' IDENTIFIED BY '${TRINITY_APP_PASS}';

GRANT SELECT, INSERT, UPDATE, DELETE, EXECUTE ON auth.* TO '${TRINITY_APP_USER}'@'%';
GRANT SELECT, INSERT, UPDATE, DELETE, EXECUTE ON characters.* TO '${TRINITY_APP_USER}'@'%';
GRANT SELECT, INSERT, UPDATE, DELETE, EXECUTE ON world.* TO '${TRINITY_APP_USER}'@'%';

FLUSH PRIVILEGES;
SQL

echo "Runtime DB users are present. Update configs/env to use them before public access."
