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

CALL `add_dl_column`('dl_runs', 'creature_kills', 'ALTER TABLE `dl_runs` ADD COLUMN `creature_kills` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `deaths`');
CALL `add_dl_column`('dl_runs', 'creature_kill_target', 'ALTER TABLE `dl_runs` ADD COLUMN `creature_kill_target` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `creature_kills`');
CALL `add_dl_column`('dl_runs', 'completion_percent', 'ALTER TABLE `dl_runs` ADD COLUMN `completion_percent` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `creature_kill_target`');
CALL `add_dl_column`('dl_runs', 'stars', 'ALTER TABLE `dl_runs` ADD COLUMN `stars` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `bosses_required`');

DROP PROCEDURE IF EXISTS `add_dl_column`;
