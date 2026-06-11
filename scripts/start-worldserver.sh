#!/usr/bin/env zsh
set -euo pipefail

cd "$(dirname "$0")/.."
exec ./run/bin/worldserver
