CREATE TABLE IF NOT EXISTS `custom_dungeon_runs` (
  `id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `instance_id` INT UNSIGNED NOT NULL,
  `dungeon_name` VARCHAR(80) NOT NULL,
  `started_at` DATETIME NOT NULL,
  `completed_at` DATETIME NOT NULL,
  `duration_seconds` INT UNSIGNED NOT NULL,
  `time_limit_seconds` INT UNSIGNED NOT NULL,
  `deaths` INT UNSIGNED NOT NULL DEFAULT 0,
  `bosses_killed` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `bosses_required` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `score` INT UNSIGNED NOT NULL DEFAULT 0,
  `participants` TEXT NOT NULL,
  PRIMARY KEY (`id`),
  KEY `idx_custom_dungeon_runs_map_score` (`map_id`, `score`),
  KEY `idx_custom_dungeon_runs_completed_at` (`completed_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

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

CALL `add_dl_column`('custom_dungeon_runs', 'season_id', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `season_id` INT UNSIGNED NOT NULL DEFAULT 1 AFTER `id`');
CALL `add_dl_column`('custom_dungeon_runs', 'league_id', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `league_id` TINYINT UNSIGNED NOT NULL DEFAULT 1 AFTER `season_id`');
CALL `add_dl_column`('custom_dungeon_runs', 'dungeon_id', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `dungeon_id` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `league_id`');
CALL `add_dl_column`('custom_dungeon_runs', 'mode', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `mode` VARCHAR(16) NOT NULL DEFAULT ''core'' AFTER `dungeon_id`');
CALL `add_dl_column`('custom_dungeon_runs', 'is_valid', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `is_valid` TINYINT UNSIGNED NOT NULL DEFAULT 1 AFTER `score`');
CALL `add_dl_column`('custom_dungeon_runs', 'invalid_reason', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `invalid_reason` VARCHAR(255) NULL AFTER `is_valid`');
CALL `add_dl_column`('custom_dungeon_runs', 'rewarded', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `rewarded` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `invalid_reason`');
DROP PROCEDURE IF EXISTS `add_dl_column`;

CREATE TABLE IF NOT EXISTS `dl_seasons` (
  `season_id` INT UNSIGNED NOT NULL,
  `slug` VARCHAR(40) NOT NULL,
  `name` VARCHAR(80) NOT NULL,
  `status` ENUM('planned','active','ended','archived') NOT NULL DEFAULT 'planned',
  `starts_at` DATETIME NULL,
  `ends_at` DATETIME NULL,
  `reset_power` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `notes` TEXT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`season_id`),
  UNIQUE KEY `uk_dl_seasons_slug` (`slug`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_leagues` (
  `league_id` TINYINT UNSIGNED NOT NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `slug` VARCHAR(40) NOT NULL,
  `name` VARCHAR(60) NOT NULL,
  `rank_order` TINYINT UNSIGNED NOT NULL,
  `min_rating` INT UNSIGNED NOT NULL DEFAULT 0,
  `base_hp_multiplier` DECIMAL(6,3) NOT NULL DEFAULT 1.000,
  `base_damage_multiplier` DECIMAL(6,3) NOT NULL DEFAULT 1.000,
  `max_affixes` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `capstone_dungeon_id` INT UNSIGNED NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`league_id`),
  UNIQUE KEY `uk_dl_leagues_season_slug` (`season_id`, `slug`),
  KEY `idx_dl_leagues_season_order` (`season_id`, `rank_order`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_dungeons` (
  `dungeon_id` INT UNSIGNED NOT NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `league_id` TINYINT UNSIGNED NOT NULL,
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `internal_name` VARCHAR(80) NOT NULL,
  `display_name` VARCHAR(100) NOT NULL,
  `mode` ENUM('core','capstone','endless','practice') NOT NULL DEFAULT 'core',
  `target_time_seconds` INT UNSIGNED NOT NULL,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `is_capstone` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `reward_table_id` INT UNSIGNED NULL,
  `notes` TEXT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`dungeon_id`),
  UNIQUE KEY `uk_dl_dungeons_season_league_map_mode` (`season_id`, `league_id`, `map_id`, `mode`),
  KEY `idx_dl_dungeons_map_enabled` (`map_id`, `enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_dungeon_objectives` (
  `objective_id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `dungeon_id` INT UNSIGNED NOT NULL,
  `objective_type` ENUM('boss_kill','trash_count','area_reach','script_event') NOT NULL,
  `target_entry` INT UNSIGNED NOT NULL DEFAULT 0,
  `required_count` SMALLINT UNSIGNED NOT NULL DEFAULT 1,
  `objective_score` INT UNSIGNED NOT NULL DEFAULT 0,
  `description` VARCHAR(160) NOT NULL,
  `required` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  PRIMARY KEY (`objective_id`),
  UNIQUE KEY `uk_dl_dungeon_objective_target` (`dungeon_id`, `objective_type`, `target_entry`),
  KEY `idx_dl_dungeon_objectives_dungeon_required` (`dungeon_id`, `required`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

REPLACE INTO `dl_seasons`
(`season_id`, `slug`, `name`, `status`, `starts_at`, `ends_at`, `reset_power`, `notes`)
VALUES
(1, 'season-1-founding-trials', 'Season 1: Founding Trials', 'active', NOW(), NULL, 1,
 'Opening private server X season. Level 60 characters start at the hub and begin with customized Ragefire Chasm progression.');

REPLACE INTO `dl_leagues`
(`league_id`, `season_id`, `slug`, `name`, `rank_order`, `min_rating`, `base_hp_multiplier`, `base_damage_multiplier`, `max_affixes`, `capstone_dungeon_id`)
VALUES
(1, 1, 'recruit', 'Recruit', 1, 0, 1.000, 1.000, 0, NULL);

REPLACE INTO `dl_dungeons`
(`dungeon_id`, `season_id`, `league_id`, `map_id`, `internal_name`, `display_name`, `mode`, `target_time_seconds`, `enabled`, `is_capstone`, `reward_table_id`, `notes`)
VALUES
(1001, 1, 1, 389, 'ragefire_chasm_founding_trial', 'Ragefire Chasm: Founding Trial', 'core', 1200, 1, 0, NULL,
 'Season 1 opening dungeon. This is the first fully customizable dungeon target.');

DELETE FROM `dl_dungeon_objectives` WHERE `dungeon_id` = 1001;
INSERT INTO `dl_dungeon_objectives`
(`dungeon_id`, `objective_type`, `target_entry`, `required_count`, `objective_score`, `description`, `required`)
VALUES
(1001, 'boss_kill', 11517, 1, 1000, 'Defeat Oggleflint', 1),
(1001, 'boss_kill', 11520, 1, 1000, 'Defeat Taragaman the Hungerer', 1),
(1001, 'boss_kill', 11518, 1, 1000, 'Defeat Jergosh the Invoker', 1),
(1001, 'boss_kill', 11519, 1, 1000, 'Defeat Bazzalan', 1);

DELETE FROM `creature_template` WHERE `entry` = 43286;
INSERT INTO `creature_template`
(`entry`, `modelid1`, `name`, `subname`, `gossip_menu_id`, `minlevel`, `maxlevel`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `BaseAttackTime`, `RangeAttackTime`, `unit_class`, `unit_flags`, `type`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `ExperienceModifier`, `RegenHealth`, `flags_extra`, `ScriptName`, `VerifiedBuild`)
VALUES
(43286, 1470, 'Dungeon Challenge', 'Private Server X', 0, 80, 80, 35, 1, 1, 1.14286, 1, 2000, 2000, 1, 768, 7, 1, 1, 1, 1, 1, 1, 2, 'npc_dungeon_challenge_controller', 0);

DELETE FROM `npc_text` WHERE `ID` = 43286;
INSERT INTO `npc_text` (`ID`, `text0_0`, `Probability0`, `VerifiedBuild`) VALUES
(43286, 'Season 1 dungeon challenge active. Ready up to lower the fire gate and start the scored RFC timer.', 1, 0);
