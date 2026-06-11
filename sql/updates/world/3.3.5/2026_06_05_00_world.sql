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

CALL `add_dl_column`('dl_dungeons', 'three_star_time_seconds', 'ALTER TABLE `dl_dungeons` ADD COLUMN `three_star_time_seconds` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `target_time_seconds`');
CALL `add_dl_column`('dl_dungeons', 'two_star_time_seconds', 'ALTER TABLE `dl_dungeons` ADD COLUMN `two_star_time_seconds` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `three_star_time_seconds`');
CALL `add_dl_column`('dl_dungeons', 'one_star_time_seconds', 'ALTER TABLE `dl_dungeons` ADD COLUMN `one_star_time_seconds` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `two_star_time_seconds`');
CALL `add_dl_column`('dl_dungeons', 'creature_kill_count_required', 'ALTER TABLE `dl_dungeons` ADD COLUMN `creature_kill_count_required` INT UNSIGNED NOT NULL DEFAULT 1 AFTER `one_star_time_seconds`');

CALL `add_dl_column`('custom_dungeon_runs', 'creature_kills', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `creature_kills` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `deaths`');
CALL `add_dl_column`('custom_dungeon_runs', 'creature_kill_target', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `creature_kill_target` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `creature_kills`');
CALL `add_dl_column`('custom_dungeon_runs', 'completion_percent', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `completion_percent` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `creature_kill_target`');
CALL `add_dl_column`('custom_dungeon_runs', 'stars', 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `stars` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `bosses_required`');

DROP PROCEDURE IF EXISTS `add_dl_column`;

UPDATE `dl_dungeons`
SET `three_star_time_seconds` = 900,
    `two_star_time_seconds` = 1200,
    `one_star_time_seconds` = 1500,
    `creature_kill_count_required` = 60,
    `target_time_seconds` = 1500,
    `notes` = 'Season 1 opening dungeon. Completion requires 100% creature progress and all bosses. Star windows: 15/20/25 minutes.'
WHERE `dungeon_id` = 1001;
