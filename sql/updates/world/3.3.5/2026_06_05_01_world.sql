CREATE TABLE IF NOT EXISTS `dl_capstones` (
  `capstone_id` INT UNSIGNED NOT NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `dungeon_id` INT UNSIGNED NOT NULL,
  `tier` TINYINT UNSIGNED NOT NULL,
  `item_entry` INT UNSIGNED NOT NULL,
  `display_name` VARCHAR(100) NOT NULL,
  `health_multiplier` DECIMAL(6,3) NOT NULL DEFAULT 1.000,
  `damage_multiplier` DECIMAL(6,3) NOT NULL DEFAULT 1.000,
  `creature_kill_count_required` INT UNSIGNED NOT NULL DEFAULT 60,
  `three_star_time_seconds` INT UNSIGNED NOT NULL DEFAULT 900,
  `two_star_time_seconds` INT UNSIGNED NOT NULL DEFAULT 1200,
  `one_star_time_seconds` INT UNSIGNED NOT NULL DEFAULT 1500,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`capstone_id`),
  UNIQUE KEY `uk_dl_capstones_season_dungeon_tier` (`season_id`, `dungeon_id`, `tier`),
  UNIQUE KEY `uk_dl_capstones_item_entry` (`item_entry`),
  KEY `idx_dl_capstones_dungeon_enabled` (`dungeon_id`, `enabled`)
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

CALL `add_dl_column`('custom_dungeon_runs', 'capstone_tier', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `capstone_tier` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `mode`');
CALL `add_dl_column`('custom_dungeon_runs', 'capstone_item_entry', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `capstone_item_entry` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `capstone_tier`');
CALL `add_dl_column`('custom_dungeon_runs', 'health_multiplier', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `health_multiplier` DECIMAL(6,3) NOT NULL DEFAULT 1.000 AFTER `capstone_item_entry`');
CALL `add_dl_column`('custom_dungeon_runs', 'damage_multiplier', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `damage_multiplier` DECIMAL(6,3) NOT NULL DEFAULT 1.000 AFTER `health_multiplier`');

DROP PROCEDURE IF EXISTS `add_dl_column`;

INSERT INTO `item_template`
(`entry`, `class`, `subclass`, `SoundOverrideSubclass`, `name`, `displayid`, `Quality`, `Flags`, `FlagsExtra`, `BuyCount`, `BuyPrice`, `SellPrice`, `InventoryType`, `AllowableClass`, `AllowableRace`, `ItemLevel`, `RequiredLevel`, `maxcount`, `stackable`, `bonding`, `description`, `Material`, `sheath`, `ScriptName`, `VerifiedBuild`)
VALUES
(911001, 15, 4, -1, 'Ragefire Capstone I', 7291, 3, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone I.', 0, 0, '', NULL),
(911002, 15, 4, -1, 'Ragefire Capstone II', 7291, 3, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone II.', 0, 0, '', NULL),
(911003, 15, 4, -1, 'Ragefire Capstone III', 7291, 3, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone III.', 0, 0, '', NULL),
(911004, 15, 4, -1, 'Ragefire Capstone IV', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone IV.', 0, 0, '', NULL),
(911005, 15, 4, -1, 'Ragefire Capstone V', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone V.', 0, 0, '', NULL),
(911006, 15, 4, -1, 'Ragefire Capstone VI', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone VI.', 0, 0, '', NULL),
(911007, 15, 4, -1, 'Ragefire Capstone VII', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone VII.', 0, 0, '', NULL),
(911008, 15, 4, -1, 'Ragefire Capstone VIII', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone VIII.', 0, 0, '', NULL),
(911009, 15, 4, -1, 'Ragefire Capstone IX', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone IX.', 0, 0, '', NULL),
(911010, 15, 4, -1, 'Ragefire Capstone X', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone X.', 0, 0, '', NULL)
ON DUPLICATE KEY UPDATE
  `class` = VALUES(`class`),
  `subclass` = VALUES(`subclass`),
  `SoundOverrideSubclass` = VALUES(`SoundOverrideSubclass`),
  `name` = VALUES(`name`),
  `displayid` = VALUES(`displayid`),
  `Quality` = VALUES(`Quality`),
  `Flags` = VALUES(`Flags`),
  `FlagsExtra` = VALUES(`FlagsExtra`),
  `BuyCount` = VALUES(`BuyCount`),
  `BuyPrice` = VALUES(`BuyPrice`),
  `SellPrice` = VALUES(`SellPrice`),
  `InventoryType` = VALUES(`InventoryType`),
  `AllowableClass` = VALUES(`AllowableClass`),
  `AllowableRace` = VALUES(`AllowableRace`),
  `ItemLevel` = VALUES(`ItemLevel`),
  `RequiredLevel` = VALUES(`RequiredLevel`),
  `maxcount` = VALUES(`maxcount`),
  `stackable` = VALUES(`stackable`),
  `bonding` = VALUES(`bonding`),
  `description` = VALUES(`description`),
  `Material` = VALUES(`Material`),
  `sheath` = VALUES(`sheath`),
  `ScriptName` = VALUES(`ScriptName`),
  `VerifiedBuild` = VALUES(`VerifiedBuild`);

INSERT INTO `dl_capstones`
(`capstone_id`, `season_id`, `dungeon_id`, `tier`, `item_entry`, `display_name`, `health_multiplier`, `damage_multiplier`, `creature_kill_count_required`, `three_star_time_seconds`, `two_star_time_seconds`, `one_star_time_seconds`, `enabled`)
VALUES
(100101, 1, 1001, 1, 911001, 'Ragefire Capstone I', 1.100, 1.080, 60, 900, 1200, 1500, 1),
(100102, 1, 1001, 2, 911002, 'Ragefire Capstone II', 1.220, 1.160, 60, 900, 1200, 1500, 1),
(100103, 1, 1001, 3, 911003, 'Ragefire Capstone III', 1.350, 1.250, 60, 900, 1200, 1500, 1),
(100104, 1, 1001, 4, 911004, 'Ragefire Capstone IV', 1.500, 1.350, 60, 900, 1200, 1500, 1),
(100105, 1, 1001, 5, 911005, 'Ragefire Capstone V', 1.680, 1.460, 60, 900, 1200, 1500, 1),
(100106, 1, 1001, 6, 911006, 'Ragefire Capstone VI', 1.880, 1.580, 60, 900, 1200, 1500, 1),
(100107, 1, 1001, 7, 911007, 'Ragefire Capstone VII', 2.100, 1.710, 60, 900, 1200, 1500, 1),
(100108, 1, 1001, 8, 911008, 'Ragefire Capstone VIII', 2.350, 1.850, 60, 900, 1200, 1500, 1),
(100109, 1, 1001, 9, 911009, 'Ragefire Capstone IX', 2.630, 2.000, 60, 900, 1200, 1500, 1),
(100110, 1, 1001, 10, 911010, 'Ragefire Capstone X', 2.950, 2.160, 60, 900, 1200, 1500, 1)
ON DUPLICATE KEY UPDATE
  `season_id` = VALUES(`season_id`),
  `dungeon_id` = VALUES(`dungeon_id`),
  `tier` = VALUES(`tier`),
  `item_entry` = VALUES(`item_entry`),
  `display_name` = VALUES(`display_name`),
  `health_multiplier` = VALUES(`health_multiplier`),
  `damage_multiplier` = VALUES(`damage_multiplier`),
  `creature_kill_count_required` = VALUES(`creature_kill_count_required`),
  `three_star_time_seconds` = VALUES(`three_star_time_seconds`),
  `two_star_time_seconds` = VALUES(`two_star_time_seconds`),
  `one_star_time_seconds` = VALUES(`one_star_time_seconds`),
  `enabled` = VALUES(`enabled`);
