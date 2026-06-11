#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if [ "$#" -eq 0 ]; then
  echo "Usage: scripts/db-brain-search.sh <pattern>" >&2
  exit 2
fi
rg -n --glob '*.md' --glob '*.json' "$*" docs/trinitycore-db-brain
