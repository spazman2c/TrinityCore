#!/usr/bin/env zsh
set -euo pipefail

MYSQL=(/opt/homebrew/opt/mysql-client/bin/mysql -h 127.0.0.1 -P 3306 -u trinity -ptrinity)

"${MYSQL[@]}" auth < sql/base/auth_database.sql
"${MYSQL[@]}" characters < sql/base/characters_database.sql

if [[ -f sql/base/dev/world_database.sql ]]; then
  "${MYSQL[@]}" world < sql/base/dev/world_database.sql
fi

echo "Imported checked-in base databases. Replace the dev world DB with a TDB full world dump for real gameplay."
