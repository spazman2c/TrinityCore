#!/usr/bin/env bash
set -euo pipefail

SEASON_ID="${1:-}"
if [[ -z "${SEASON_ID}" ]]; then
  echo "Usage: $0 <season_id>" >&2
  exit 64
fi

MYSQL_BIN="${MYSQL_BIN:-/opt/homebrew/opt/mysql-client/bin/mysql}"
MYSQL_HOST="${MYSQL_HOST:-127.0.0.1}"
MYSQL_PORT="${MYSQL_PORT:-3306}"
MYSQL_USER="${MYSQL_USER:-trinity}"
MYSQL_PASSWORD="${MYSQL_PASSWORD:-trinity}"

mysql_world=("${MYSQL_BIN}" -h "${MYSQL_HOST}" -P "${MYSQL_PORT}" -u "${MYSQL_USER}" "-p${MYSQL_PASSWORD}" world)
mysql_characters=("${MYSQL_BIN}" -h "${MYSQL_HOST}" -P "${MYSQL_PORT}" -u "${MYSQL_USER}" "-p${MYSQL_PASSWORD}" characters)

rules="$("${mysql_world[@]}" --batch --raw --skip-column-names -e "
SELECT preserve_cosmetics, preserve_titles, preserve_mounts, preserve_profile_flair, reset_currency, reset_power, archive_leaderboards
FROM dl_season_archive_rules
WHERE season_id = ${SEASON_ID}
LIMIT 1;
")"

if [[ -z "${rules}" ]]; then
  echo "No dl_season_archive_rules row exists for season ${SEASON_ID}." >&2
  exit 65
fi

read -r preserve_cosmetics preserve_titles preserve_mounts preserve_profile_flair reset_currency reset_power archive_leaderboards <<<"${rules}"

"${mysql_characters[@]}" <<SQL
START TRANSACTION;

INSERT INTO dl_season_archives
(season_id, archived_at, accounts_archived, runs_archived, leaderboards_archived, cosmetics_preserved, titles_preserved, mounts_preserved, profile_flair_preserved, notes)
SELECT
  ${SEASON_ID},
  NOW(),
  (SELECT COUNT(*) FROM dl_account_season_progress WHERE season_id = ${SEASON_ID}),
  (SELECT COUNT(*) FROM dl_runs WHERE season_id = ${SEASON_ID}),
  (SELECT COUNT(*) FROM dl_leaderboard_entries WHERE season_id = ${SEASON_ID}),
  ${preserve_cosmetics},
  ${preserve_titles},
  ${preserve_mounts},
  ${preserve_profile_flair},
  'Archived by scripts/archive-dungeon-league-season.sh';

SET @archive_id := LAST_INSERT_ID();

INSERT INTO dl_account_season_archive
(archive_id, account_id, season_id, highest_league_id, rating, best_score, highest_capstone_tier, core_clears, capstone_clears, cosmetics_json, profile_flair_json, archived_at)
SELECT
  @archive_id,
  account_id,
  season_id,
  highest_league_id,
  rating,
  best_score,
  highest_capstone_tier,
  core_clears,
  capstone_clears,
  IF(${preserve_cosmetics}, JSON_OBJECT('preserve_cosmetics', true, 'preserve_titles', ${preserve_titles}, 'preserve_mounts', ${preserve_mounts}), NULL),
  IF(${preserve_profile_flair}, JSON_OBJECT('highest_league_id', highest_league_id, 'rating', rating, 'best_score', best_score, 'highest_capstone_tier', highest_capstone_tier), NULL),
  NOW()
FROM dl_account_season_progress
WHERE season_id = ${SEASON_ID}
ON DUPLICATE KEY UPDATE
  highest_league_id = VALUES(highest_league_id),
  rating = VALUES(rating),
  best_score = VALUES(best_score),
  highest_capstone_tier = VALUES(highest_capstone_tier),
  core_clears = VALUES(core_clears),
  capstone_clears = VALUES(capstone_clears),
  cosmetics_json = VALUES(cosmetics_json),
  profile_flair_json = VALUES(profile_flair_json),
  archived_at = VALUES(archived_at);

UPDATE dl_leaderboard_entries
SET archived = IF(${archive_leaderboards}, 1, archived),
    archive_reason = IF(${archive_leaderboards}, 'season_archived', archive_reason),
    archived_at = IF(${archive_leaderboards}, NOW(), archived_at)
WHERE season_id = ${SEASON_ID};

COMMIT;
SQL

if [[ "${reset_power}" == "1" ]]; then
  "${mysql_characters[@]}" <<SQL
UPDATE dl_account_season_progress
SET current_league_id = 1,
    rating = 0,
    best_score = 0,
    core_clears = 0,
    capstone_clears = 0,
    highest_capstone_tier = 0,
    failed_runs = 0,
    abandoned_runs = 0,
    last_progress_at = NOW()
WHERE season_id = ${SEASON_ID};
SQL
fi

if [[ "${reset_currency}" == "1" ]]; then
  "${mysql_characters[@]}" <<SQL
UPDATE dl_account_currency
SET balance = 0
WHERE season_id = ${SEASON_ID}
  AND currency_key IN (
    SELECT currency_key FROM world.dl_currency_types WHERE season_id = ${SEASON_ID} AND reset_each_season = 1
  );
SQL
fi

"${mysql_world[@]}" -e "UPDATE dl_seasons SET status = 'archived', updated_at = NOW() WHERE season_id = ${SEASON_ID};"

echo "Archived Dungeon League season ${SEASON_ID}."
