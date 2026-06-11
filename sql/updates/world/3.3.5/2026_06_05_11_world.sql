-- Phase 8: Season 1 affix, weekly rotation, endless scaling, and season archive foundations.

CREATE TABLE IF NOT EXISTS `dl_affixes` (
  `affix_id` INT UNSIGNED NOT NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `slug` VARCHAR(40) NOT NULL,
  `name` VARCHAR(80) NOT NULL,
  `description` VARCHAR(255) NOT NULL,
  `spell_id` INT UNSIGNED NOT NULL DEFAULT 0,
  `visual_spell_id` INT UNSIGNED NOT NULL DEFAULT 0,
  `min_capstone_tier` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `max_capstone_tier` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `health_multiplier` DECIMAL(6,3) NOT NULL DEFAULT 1.000,
  `damage_multiplier` DECIMAL(6,3) NOT NULL DEFAULT 1.000,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`affix_id`),
  UNIQUE KEY `uk_dl_affixes_slug` (`season_id`, `slug`),
  KEY `idx_dl_affixes_season_enabled` (`season_id`, `enabled`, `min_capstone_tier`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_affix_rotation` (
  `rotation_id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `season_id` INT UNSIGNED NOT NULL,
  `dungeon_id` INT UNSIGNED NULL,
  `week_start_date` DATE NOT NULL,
  `slot` TINYINT UNSIGNED NOT NULL,
  `affix_id` INT UNSIGNED NOT NULL,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`rotation_id`),
  UNIQUE KEY `uk_dl_affix_rotation_week_slot` (`season_id`, `dungeon_id`, `week_start_date`, `slot`),
  KEY `idx_dl_affix_rotation_active` (`season_id`, `dungeon_id`, `week_start_date`, `enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_endless_scaling` (
  `season_id` INT UNSIGNED NOT NULL,
  `dungeon_id` INT UNSIGNED NOT NULL,
  `tier` SMALLINT UNSIGNED NOT NULL,
  `health_multiplier` DECIMAL(8,3) NOT NULL DEFAULT 1.000,
  `damage_multiplier` DECIMAL(8,3) NOT NULL DEFAULT 1.000,
  `creature_kill_count_required` INT UNSIGNED NOT NULL DEFAULT 60,
  `three_star_time_seconds` INT UNSIGNED NOT NULL DEFAULT 900,
  `two_star_time_seconds` INT UNSIGNED NOT NULL DEFAULT 1200,
  `one_star_time_seconds` INT UNSIGNED NOT NULL DEFAULT 1500,
  `max_affixes` TINYINT UNSIGNED NOT NULL DEFAULT 2,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  PRIMARY KEY (`season_id`, `dungeon_id`, `tier`),
  KEY `idx_dl_endless_scaling_enabled` (`season_id`, `dungeon_id`, `enabled`, `tier`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_season_archive_rules` (
  `season_id` INT UNSIGNED NOT NULL,
  `preserve_cosmetics` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `preserve_titles` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `preserve_mounts` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `preserve_profile_flair` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `reset_currency` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `reset_power` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `archive_leaderboards` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `notes` VARCHAR(255) NULL,
  PRIMARY KEY (`season_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP PROCEDURE IF EXISTS `add_dl_world_column`;
DELIMITER //
CREATE PROCEDURE `add_dl_world_column`(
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

CALL `add_dl_world_column`('custom_dungeon_runs', 'affixes', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `affixes` VARCHAR(255) NULL AFTER `invalid_reason`');

DROP PROCEDURE IF EXISTS `add_dl_world_column`;

DELETE FROM `dl_affixes` WHERE `season_id` = 1 AND `affix_id` IN (1001, 1002);
INSERT INTO `dl_affixes`
(`affix_id`, `season_id`, `slug`, `name`, `description`, `spell_id`, `visual_spell_id`, `min_capstone_tier`, `max_capstone_tier`, `health_multiplier`, `damage_multiplier`, `enabled`)
VALUES
(1001, 1, 'cinderwake', 'Cinderwake', 'Non-boss enemies mark players with Cinderwake. Spread out before the eruption splashes nearby allies.', 910201, 11970, 2, 0, 1.000, 1.000, 1),
(1002, 1, 'molten_command', 'Molten Command', 'Bosses carry Molten Command, pulse fire pressure, and empower nearby enemies.', 910202, 20800, 4, 0, 1.000, 1.040, 1);

DELETE FROM `dl_affix_rotation` WHERE `season_id` = 1 AND `dungeon_id` = 1001;
INSERT INTO `dl_affix_rotation`
(`season_id`, `dungeon_id`, `week_start_date`, `slot`, `affix_id`, `enabled`)
VALUES
(1, 1001, DATE_SUB(CURDATE(), INTERVAL WEEKDAY(CURDATE()) DAY), 1, 1001, 1),
(1, 1001, DATE_SUB(CURDATE(), INTERVAL WEEKDAY(CURDATE()) DAY), 2, 1002, 1);

INSERT INTO `dl_endless_scaling`
(`season_id`, `dungeon_id`, `tier`, `health_multiplier`, `damage_multiplier`, `creature_kill_count_required`, `three_star_time_seconds`, `two_star_time_seconds`, `one_star_time_seconds`, `max_affixes`, `enabled`)
VALUES
(1, 1001, 11, 3.280, 2.350, 65, 900, 1200, 1500, 2, 1),
(1, 1001, 12, 3.650, 2.560, 70, 900, 1200, 1500, 2, 1),
(1, 1001, 13, 4.060, 2.790, 75, 900, 1200, 1500, 2, 1),
(1, 1001, 14, 4.520, 3.040, 80, 900, 1200, 1500, 2, 1),
(1, 1001, 15, 5.030, 3.310, 85, 900, 1200, 1500, 2, 1)
ON DUPLICATE KEY UPDATE
  `health_multiplier` = VALUES(`health_multiplier`),
  `damage_multiplier` = VALUES(`damage_multiplier`),
  `creature_kill_count_required` = VALUES(`creature_kill_count_required`),
  `max_affixes` = VALUES(`max_affixes`),
  `enabled` = VALUES(`enabled`);

INSERT INTO `dl_season_archive_rules`
(`season_id`, `preserve_cosmetics`, `preserve_titles`, `preserve_mounts`, `preserve_profile_flair`, `reset_currency`, `reset_power`, `archive_leaderboards`, `notes`)
VALUES
(1, 1, 1, 1, 1, 1, 1, 1, 'Season 1 preserves earned cosmetics, titles, mounts, and profile flair while resetting power progression.')
ON DUPLICATE KEY UPDATE
  `preserve_cosmetics` = VALUES(`preserve_cosmetics`),
  `preserve_titles` = VALUES(`preserve_titles`),
  `preserve_mounts` = VALUES(`preserve_mounts`),
  `preserve_profile_flair` = VALUES(`preserve_profile_flair`),
  `reset_currency` = VALUES(`reset_currency`),
  `reset_power` = VALUES(`reset_power`),
  `archive_leaderboards` = VALUES(`archive_leaderboards`),
  `notes` = VALUES(`notes`);

DELETE FROM `spell_dbc` WHERE `Id` IN (910201, 910202);
INSERT INTO `spell_dbc`
(`Id`, `Attributes`, `AttributesEx`, `CastingTimeIndex`, `ProcChance`, `BaseLevel`, `SpellLevel`, `DurationIndex`, `RangeIndex`, `Effect1`, `EffectImplicitTargetA1`, `EffectRadiusIndex1`, `EffectApplyAuraName1`, `SpellName`, `DmgMultiplier1`, `DmgMultiplier2`, `DmgMultiplier3`, `SchoolMask`)
VALUES
(910201, 0, 0, 1, 101, 60, 60, 21, 6, 6, 1, 0, 4, 'Cinderwake', 1, 1, 1, 4),
(910202, 0, 0, 1, 101, 60, 60, 21, 6, 6, 1, 0, 4, 'Molten Command', 1, 1, 1, 4);
