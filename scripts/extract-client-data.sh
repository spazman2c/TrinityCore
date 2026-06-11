#!/usr/bin/env zsh
set -euo pipefail

if [[ $# -ne 1 ]]; then
  echo "Usage: $0 /path/to/WoW-3.3.5a-client"
  exit 2
fi

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
CLIENT_DIR="$1"

if [[ ! -d "$CLIENT_DIR" ]]; then
  echo "Client directory not found: $CLIENT_DIR"
  exit 1
fi

for tool in mapextractor vmap4extractor vmap4assembler mmaps_generator; do
  if [[ ! -x "$ROOT_DIR/run/bin/$tool" ]]; then
    echo "Missing extractor: $ROOT_DIR/run/bin/$tool"
    exit 1
  fi
done

(
  cd "$CLIENT_DIR"
  "$ROOT_DIR/run/bin/mapextractor"
  "$ROOT_DIR/run/bin/vmap4extractor"
  mkdir -p vmaps
  "$ROOT_DIR/run/bin/vmap4assembler" Buildings vmaps
  mkdir -p mmaps
  "$ROOT_DIR/run/bin/mmaps_generator"
)

mkdir -p "$ROOT_DIR/run/data"
rsync -a "$CLIENT_DIR/dbc" "$CLIENT_DIR/maps" "$CLIENT_DIR/vmaps" "$CLIENT_DIR/mmaps" "$ROOT_DIR/run/data/"

echo "Client data copied into $ROOT_DIR/run/data."
