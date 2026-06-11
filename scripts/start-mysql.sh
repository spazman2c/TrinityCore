#!/usr/bin/env zsh
set -euo pipefail

docker compose up -d mysql
echo "Waiting for MySQL on 127.0.0.1:3306..."
until /opt/homebrew/opt/mysql-client/bin/mysqladmin ping \
  -h 127.0.0.1 \
  -P 3306 \
  -u trinity \
  -ptrinity \
  --silent; do
  sleep 2
done

echo "MySQL is ready."
