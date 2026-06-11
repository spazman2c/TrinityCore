-- Phase 8: persist affix snapshots and prepare durable season archives.

DROP PROCEDURE IF EXISTS `add_dl_column`;
DELIMITER //
CREATE PROCEDURE `add_dl_column`(
  IN tableName VARCHAR(64),
  IN columnName VARCHAR(64),
  IN alterSql TEXT
)
BEGIN
  IF NOT EXISTS (
    SELECT 1 FROM `information_schema`.`COLUMNS`
    WHERE `TABLE_SCHEMA` = DATABASE()
      AND `TABLE_NAME` = tableName
      AND `COLUMN_NAME` = columnName
  ) THEN
    SET @ddl = alterSql;
    PREPARE stmt FROM @ddl;
    EXECUTE stmt;
    DEALLOCATE PREPARE stmt;
  END IF;
END//
DELIMITER ;

CALL `add_dl_column`('dl_runs', 'affixes', 'ALTER TABLE `dl_runs` ADD COLUMN `affixes` VARCHAR(255) NULL AFTER `invalid_reason`');

DROP PROCEDURE IF EXISTS `add_dl_column`;

CREATE TABLE IF NOT EXISTS `dl_season_archives` (
  `archive_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `season_id` INT UNSIGNED NOT NULL,
  `archived_at` DATETIME NOT NULL,
  `accounts_archived` INT UNSIGNED NOT NULL DEFAULT 0,
  `runs_archived` INT UNSIGNED NOT NULL DEFAULT 0,
  `leaderboards_archived` INT UNSIGNED NOT NULL DEFAULT 0,
  `cosmetics_preserved` INT UNSIGNED NOT NULL DEFAULT 0,
  `titles_preserved` INT UNSIGNED NOT NULL DEFAULT 0,
  `mounts_preserved` INT UNSIGNED NOT NULL DEFAULT 0,
  `profile_flair_preserved` INT UNSIGNED NOT NULL DEFAULT 0,
  `notes` VARCHAR(255) NULL,
  PRIMARY KEY (`archive_id`),
  KEY `idx_dl_season_archives_season` (`season_id`, `archived_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_account_season_archive` (
  `archive_id` BIGINT UNSIGNED NOT NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `highest_league_id` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `rating` INT UNSIGNED NOT NULL DEFAULT 0,
  `best_score` INT UNSIGNED NOT NULL DEFAULT 0,
  `highest_capstone_tier` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `core_clears` INT UNSIGNED NOT NULL DEFAULT 0,
  `capstone_clears` INT UNSIGNED NOT NULL DEFAULT 0,
  `cosmetics_json` TEXT NULL,
  `profile_flair_json` TEXT NULL,
  `archived_at` DATETIME NOT NULL,
  PRIMARY KEY (`archive_id`, `account_id`, `season_id`),
  KEY `idx_dl_account_season_archive_account` (`account_id`, `season_id`, `archived_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
