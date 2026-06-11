CREATE TABLE IF NOT EXISTS `dl_runs` (
  `run_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `legacy_run_id` BIGINT UNSIGNED NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `league_id` TINYINT UNSIGNED NOT NULL,
  `dungeon_id` INT UNSIGNED NOT NULL,
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `instance_id` INT UNSIGNED NOT NULL,
  `mode` VARCHAR(16) NOT NULL DEFAULT 'core',
  `state` ENUM('completed','abandoned','invalid') NOT NULL DEFAULT 'completed',
  `started_at` DATETIME NOT NULL,
  `completed_at` DATETIME NOT NULL,
  `duration_seconds` INT UNSIGNED NOT NULL,
  `time_limit_seconds` INT UNSIGNED NOT NULL,
  `deaths` INT UNSIGNED NOT NULL DEFAULT 0,
  `bosses_killed` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `bosses_required` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `score` INT UNSIGNED NOT NULL DEFAULT 0,
  `is_valid` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `invalid_reason` VARCHAR(255) NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`run_id`),
  KEY `idx_dl_runs_season_dungeon_score` (`season_id`, `dungeon_id`, `score`),
  KEY `idx_dl_runs_map_instance` (`map_id`, `instance_id`),
  KEY `idx_dl_runs_completed_at` (`completed_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_run_members` (
  `run_id` BIGINT UNSIGNED NOT NULL,
  `character_guid` INT UNSIGNED NOT NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `class` TINYINT UNSIGNED NOT NULL,
  `role` ENUM('unknown','tank','healer','damage') NOT NULL DEFAULT 'unknown',
  `joined_at` DATETIME NOT NULL,
  `completed` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `rewarded` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`run_id`, `character_guid`),
  KEY `idx_dl_run_members_character` (`character_guid`),
  KEY `idx_dl_run_members_account` (`account_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_run_events` (
  `event_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `run_id` BIGINT UNSIGNED NULL,
  `event_type` VARCHAR(40) NOT NULL,
  `account_id` INT UNSIGNED NULL,
  `character_guid` INT UNSIGNED NULL,
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `instance_id` INT UNSIGNED NOT NULL,
  `payload` TEXT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`event_id`),
  KEY `idx_dl_run_events_run` (`run_id`),
  KEY `idx_dl_run_events_type_time` (`event_type`, `created_at`),
  KEY `idx_dl_run_events_character` (`character_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_player_season_progress` (
  `season_id` INT UNSIGNED NOT NULL,
  `character_guid` INT UNSIGNED NOT NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `league_id` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `rating` INT UNSIGNED NOT NULL DEFAULT 0,
  `best_score` INT UNSIGNED NOT NULL DEFAULT 0,
  `runs_completed` INT UNSIGNED NOT NULL DEFAULT 0,
  `last_run_at` DATETIME NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`season_id`, `character_guid`),
  KEY `idx_dl_player_season_progress_account` (`account_id`),
  KEY `idx_dl_player_season_progress_league_rating` (`season_id`, `league_id`, `rating`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
