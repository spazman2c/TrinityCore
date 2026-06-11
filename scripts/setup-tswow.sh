#!/usr/bin/env zsh
set -euo pipefail

cd "$(dirname "$0")/.."

usage() {
  cat <<'USAGE'
Usage: scripts/setup-tswow.sh [options]

Bootstraps an ignored side-by-side TSWoW workspace for NightScape.

Options:
  --no-submodules   Clone/update TSWoW without submodules. Useful for a quick scaffold.
  --link-only       Do not clone/update source; only refresh install config and module link.
  --npm-install     Run npm install in the TSWoW source after cloning/updating.
  -h, --help        Show this help.

Environment:
  TSWOW_ROOT              Workspace root. Default: .tswow
  TSWOW_REF               Git tag/branch/commit. Default: build-0be091e
  TSWOW_REPO              Git remote. Default: https://github.com/tswow/tswow.git
  TSWOW_CLIENT_PATH       WoW 3.3.5a client directory. Optional for server-mode setup.
  TSWOW_DATABASE_PREFIX   Prefix for TSWoW-created databases. Default: nightscape_tswow
  MYSQL_BIND              MySQL host. Default: 127.0.0.1
  MYSQL_PORT              MySQL port. Default: 3306
  MYSQL_TSWOW_USER        TSWoW DB user. Default: tswow
  MYSQL_TSWOW_PASSWORD    TSWoW DB password. Default: tswow
USAGE
}

clone_submodules=1
link_only=0
npm_install=0

while [[ $# -gt 0 ]]; do
  case "$1" in
    --no-submodules)
      clone_submodules=0
      ;;
    --link-only)
      link_only=1
      ;;
    --npm-install)
      npm_install=1
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "Unknown option: $1" >&2
      usage >&2
      exit 2
      ;;
  esac
  shift
done

repo_root="$(pwd)"
tswow_root="${TSWOW_ROOT:-$repo_root/.tswow}"
tswow_source="$tswow_root/source"
tswow_build="$tswow_root/build"
tswow_install="$tswow_root/install"
tswow_ref="${TSWOW_REF:-build-0be091e}"
tswow_repo="${TSWOW_REPO:-https://github.com/tswow/tswow.git}"
module_source="$repo_root/tswow/modules/nightscape"
module_target="$tswow_install/modules/nightscape"

mysql_host="${MYSQL_BIND:-127.0.0.1}"
mysql_port="${MYSQL_PORT:-3306}"
mysql_user="${MYSQL_TSWOW_USER:-tswow}"
mysql_password="${MYSQL_TSWOW_PASSWORD:-tswow}"
database_prefix="${TSWOW_DATABASE_PREFIX:-nightscape_tswow}"
client_path="${TSWOW_CLIENT_PATH:-}"

json_string() {
  local value="$1"
  value="${value//\\/\\\\}"
  value="${value//\"/\\\"}"
  printf '"%s"' "$value"
}

set_conf_value() {
  local file="$1"
  local key="$2"
  local value="$3"

  if grep -Eq "^${key}[[:space:]]*=" "$file"; then
    CONF_KEY="$key" CONF_VALUE="$value" perl -0pi -e 's/^(\Q$ENV{CONF_KEY}\E\s*=\s*).*$/$1$ENV{CONF_VALUE}/mg' "$file"
  else
    printf '\n%s = %s\n' "$key" "$value" >> "$file"
  fi
}

contains_space() {
  [[ "$1" == *" "* ]]
}

if contains_space "$tswow_root"; then
  echo "TSWoW cannot run from a path containing spaces: $tswow_root" >&2
  exit 1
fi

if [[ -n "$client_path" ]] && contains_space "$client_path"; then
  echo "TSWoW cannot use a client path containing spaces: $client_path" >&2
  exit 1
fi

if [[ -s "$HOME/.nvm/nvm.sh" ]]; then
  source "$HOME/.nvm/nvm.sh"
fi

if command -v nvm >/dev/null 2>&1; then
  pushd "$repo_root/tswow" >/dev/null
  nvm use >/dev/null 2>&1 || true
  popd >/dev/null
fi

if command -v node >/dev/null 2>&1; then
  node_version="$(node --version)"
  if [[ "$node_version" != "v20.18.0" ]]; then
    echo "Warning: TSWoW docs require Node v20.18.0; current node is $node_version."
    echo "         Use: nvm install 20.18.0 && nvm use 20.18.0"
  fi
else
  echo "Warning: node was not found. Install/use Node v20.18.0 before building TSWoW." >&2
fi

mkdir -p "$tswow_root" "$tswow_build" "$tswow_install/modules"

if [[ "$link_only" -eq 0 ]]; then
  if [[ -d "$tswow_source/.git" ]]; then
    echo "Updating existing TSWoW source in $tswow_source"
    git -C "$tswow_source" fetch --tags --prune origin
    git -C "$tswow_source" checkout "$tswow_ref"
    if [[ "$clone_submodules" -eq 1 ]]; then
      git -C "$tswow_source" submodule update --init --recursive --depth 1
    fi
  else
    echo "Cloning TSWoW $tswow_ref into $tswow_source"
    clone_args=(--depth 1 --branch "$tswow_ref")
    if [[ "$clone_submodules" -eq 1 ]]; then
      clone_args+=(--recurse-submodules --shallow-submodules)
    fi
    git clone "${clone_args[@]}" "$tswow_repo" "$tswow_source"
  fi

  cat > "$tswow_source/build.conf" <<CONF
BuildDirectory = "$(printf '%s' "$tswow_build")"
InstallDirectory = "$(printf '%s' "$tswow_install")"
Terminal.DisplayNames = true
Terminal.DisplayTimestamps = true
CONF

  if [[ "$npm_install" -eq 1 ]]; then
    (cd "$tswow_source" && npm install)
  fi
fi

if [[ -e "$module_target" && ! -L "$module_target" ]]; then
  echo "Leaving existing non-symlink module in place: $module_target" >&2
else
  ln -sfn "$module_source" "$module_target"
  echo "Linked NightScape module: $module_target -> $module_source"
fi

node_conf="$tswow_install/node.conf"
touch "$node_conf"

set_conf_value "$node_conf" "Default.Client" "$(json_string "$client_path")"
set_conf_value "$node_conf" "Default.Realm" '"default.realm"'
set_conf_value "$node_conf" "Default.Dataset" '"default.dataset"'
set_conf_value "$node_conf" "Default.BuildType" '"RelWithDebInfo"'
set_conf_value "$node_conf" "AutoStart.Client" "0"
set_conf_value "$node_conf" "AutoStart.AuthServer" "false"
set_conf_value "$node_conf" "AutoRestart.AuthServer" "false"
set_conf_value "$node_conf" "AutoStart.LauncherServer" "false"
set_conf_value "$node_conf" "AutoStart.Realms" "[]"
set_conf_value "$node_conf" "Database.UsePooling" "false"
set_conf_value "$node_conf" "Database.MySQLExecutable" '""'
set_conf_value "$node_conf" "Database.HostedPort" "0"
set_conf_value "$node_conf" "Database.Prefix" "$(json_string "$database_prefix")"
set_conf_value "$node_conf" "Database.WorldSource" "$(json_string "$mysql_host;$mysql_port;$mysql_user;$mysql_password")"
set_conf_value "$node_conf" "Database.WorldDest" "$(json_string "$mysql_host;$mysql_port;$mysql_user;$mysql_password")"
set_conf_value "$node_conf" "Database.Auth" "$(json_string "$mysql_host;$mysql_port;$mysql_user;$mysql_password")"
set_conf_value "$node_conf" "Database.Characters" "$(json_string "$mysql_host;$mysql_port;$mysql_user;$mysql_password")"
set_conf_value "$node_conf" "Launcher.PatchChunkSize" "33554432"
set_conf_value "$node_conf" "Terminal.History" "100"
set_conf_value "$node_conf" "Terminal.DisplayTimestamps" "true"
set_conf_value "$node_conf" "Terminal.DisplayNames" "true"
set_conf_value "$node_conf" "Positions.WriteToClipboard" "false"

cat > "$tswow_root/README.md" <<README
# Local TSWoW Workspace

This directory is generated by scripts/setup-tswow.sh and intentionally ignored by git.

- source: $tswow_source
- build: $tswow_build
- install: $tswow_install
- ref: $tswow_ref

The tracked NightScape module is linked from:

$module_source
README

echo
echo "TSWoW workspace is ready at $tswow_root"
echo "Config written to $node_conf"
echo "Next build step, using Node 20.18.0:"
echo "  cd \"$tswow_source\" && npm install && npm run build-interactive"
