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

CALL `add_dl_column`('dl_runs', 'capstone_tier', 'ALTER TABLE `dl_runs` ADD COLUMN `capstone_tier` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `mode`');
CALL `add_dl_column`('dl_runs', 'capstone_item_entry', 'ALTER TABLE `dl_runs` ADD COLUMN `capstone_item_entry` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `capstone_tier`');
CALL `add_dl_column`('dl_runs', 'health_multiplier', 'ALTER TABLE `dl_runs` ADD COLUMN `health_multiplier` DECIMAL(6,3) NOT NULL DEFAULT 1.000 AFTER `capstone_item_entry`');
CALL `add_dl_column`('dl_runs', 'damage_multiplier', 'ALTER TABLE `dl_runs` ADD COLUMN `damage_multiplier` DECIMAL(6,3) NOT NULL DEFAULT 1.000 AFTER `health_multiplier`');

DROP PROCEDURE IF EXISTS `add_dl_column`;
