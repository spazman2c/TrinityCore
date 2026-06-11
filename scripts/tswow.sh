#!/usr/bin/env zsh
set -euo pipefail

cd "$(dirname "$0")/.."

tswow_root="${TSWOW_ROOT:-$(pwd)/.tswow}"
tswow_install="$tswow_root/install"
start_js="$tswow_install/start.js"

if [[ ! -f "$start_js" ]]; then
  cat >&2 <<MSG
TSWoW runtime has not been built yet.

Run:
  scripts/setup-tswow.sh
  cd "$tswow_root/source" && npm install && npm run build-interactive

Then run 'build full' in the TSWoW prompt, or at least generate the install config.
MSG
  exit 1
fi

cd "$tswow_install"
exec node start.js "$@"
