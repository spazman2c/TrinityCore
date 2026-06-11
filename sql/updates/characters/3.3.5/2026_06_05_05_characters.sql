-- Phase 3: account-wide league profile, per-league progress, and durable capstone gate proofs.

CREATE TABLE IF NOT EXISTS `dl_account_season_progress` (
  `account_id` INT UNSIGNED NOT NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `current_league_id` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `highest_league_id` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `rating` INT UNSIGNED NOT NULL DEFAULT 0,
  `best_score` INT UNSIGNED NOT NULL DEFAULT 0,
  `core_clears` INT UNSIGNED NOT NULL DEFAULT 0,
  `capstone_clears` INT UNSIGNED NOT NULL DEFAULT 0,
  `highest_capstone_tier` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `failed_runs` INT UNSIGNED NOT NULL DEFAULT 0,
  `abandoned_runs` INT UNSIGNED NOT NULL DEFAULT 0,
  `last_run_at` DATETIME NULL,
  `last_progress_at` DATETIME NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`account_id`, `season_id`),
  KEY `idx_dl_account_season_progress_league_rating` (`season_id`, `current_league_id`, `rating`),
  KEY `idx_dl_account_season_progress_highest` (`season_id`, `highest_league_id`, `updated_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_account_league_progress` (
  `account_id` INT UNSIGNED NOT NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `league_id` TINYINT UNSIGNED NOT NULL,
  `core_clears` INT UNSIGNED NOT NULL DEFAULT 0,
  `capstone_clears` INT UNSIGNED NOT NULL DEFAULT 0,
  `highest_capstone_tier` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `rating` INT UNSIGNED NOT NULL DEFAULT 0,
  `best_score` INT UNSIGNED NOT NULL DEFAULT 0,
  `runs_completed` INT UNSIGNED NOT NULL DEFAULT 0,
  `failed_runs` INT UNSIGNED NOT NULL DEFAULT 0,
  `abandoned_runs` INT UNSIGNED NOT NULL DEFAULT 0,
  `unlocked_at` DATETIME NULL,
  `last_run_at` DATETIME NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`account_id`, `season_id`, `league_id`),
  KEY `idx_dl_account_league_progress_rating` (`season_id`, `league_id`, `rating`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_capstone_unlocks` (
  `unlock_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `account_id` INT UNSIGNED NOT NULL,
  `character_guid` INT UNSIGNED NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `league_id` TINYINT UNSIGNED NOT NULL,
  `unlocked_league_id` TINYINT UNSIGNED NULL,
  `capstone_dungeon_id` INT UNSIGNED NOT NULL,
  `capstone_tier` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `source_run_id` BIGINT UNSIGNED NULL,
  `clear_time_seconds` INT UNSIGNED NOT NULL DEFAULT 0,
  `deaths` INT UNSIGNED NOT NULL DEFAULT 0,
  `stars` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `score` INT UNSIGNED NOT NULL DEFAULT 0,
  `timed` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `completed_at` DATETIME NOT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`unlock_id`),
  UNIQUE KEY `uk_dl_capstone_unlock_account_gate` (`account_id`, `season_id`, `league_id`, `capstone_dungeon_id`, `capstone_tier`),
  KEY `idx_dl_capstone_unlocks_account` (`account_id`, `season_id`, `completed_at`),
  KEY `idx_dl_capstone_unlocks_rule` (`account_id`, `season_id`, `league_id`, `capstone_dungeon_id`, `capstone_tier`, `timed`, `deaths`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO `dl_account_season_progress`
(`account_id`, `season_id`, `current_league_id`, `highest_league_id`, `rating`, `best_score`, `core_clears`, `last_run_at`, `last_progress_at`)
SELECT
  `account_id`,
  `season_id`,
  GREATEST(1, MAX(`league_id`)),
  GREATEST(1, MAX(`league_id`)),
  MAX(`rating`),
  MAX(`best_score`),
  SUM(`runs_completed`),
  MAX(`last_run_at`),
  MAX(`last_run_at`)
FROM `dl_player_season_progress`
GROUP BY `account_id`, `season_id`
ON DUPLICATE KEY UPDATE
  `highest_league_id` = GREATEST(`highest_league_id`, VALUES(`highest_league_id`)),
  `current_league_id` = GREATEST(`current_league_id`, VALUES(`current_league_id`)),
  `rating` = GREATEST(`rating`, VALUES(`rating`)),
  `best_score` = GREATEST(`best_score`, VALUES(`best_score`)),
  `core_clears` = GREATEST(`core_clears`, VALUES(`core_clears`)),
  `last_run_at` = GREATEST(COALESCE(`last_run_at`, '1970-01-01'), COALESCE(VALUES(`last_run_at`), '1970-01-01')),
  `last_progress_at` = GREATEST(COALESCE(`last_progress_at`, '1970-01-01'), COALESCE(VALUES(`last_progress_at`), '1970-01-01'));

INSERT INTO `dl_account_league_progress`
(`account_id`, `season_id`, `league_id`, `core_clears`, `rating`, `best_score`, `runs_completed`, `unlocked_at`, `last_run_at`)
SELECT
  `account_id`,
  `season_id`,
  `league_id`,
  SUM(`runs_completed`),
  MAX(`rating`),
  MAX(`best_score`),
  SUM(`runs_completed`),
  MIN(`created_at`),
  MAX(`last_run_at`)
FROM `dl_player_season_progress`
GROUP BY `account_id`, `season_id`, `league_id`
ON DUPLICATE KEY UPDATE
  `core_clears` = GREATEST(`core_clears`, VALUES(`core_clears`)),
  `rating` = GREATEST(`rating`, VALUES(`rating`)),
  `best_score` = GREATEST(`best_score`, VALUES(`best_score`)),
  `runs_completed` = GREATEST(`runs_completed`, VALUES(`runs_completed`)),
  `unlocked_at` = COALESCE(`unlocked_at`, VALUES(`unlocked_at`)),
  `last_run_at` = GREATEST(COALESCE(`last_run_at`, '1970-01-01'), COALESCE(VALUES(`last_run_at`), '1970-01-01'));
