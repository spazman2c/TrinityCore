-- Per-member run stats for the League window.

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

CALL `add_dl_column`('dl_run_members', 'damage_done', 'ALTER TABLE `dl_run_members` ADD COLUMN `damage_done` BIGINT UNSIGNED NOT NULL DEFAULT 0 AFTER `rewarded`');
CALL `add_dl_column`('dl_run_members', 'healing_done', 'ALTER TABLE `dl_run_members` ADD COLUMN `healing_done` BIGINT UNSIGNED NOT NULL DEFAULT 0 AFTER `damage_done`');
CALL `add_dl_column`('dl_run_members', 'damage_taken', 'ALTER TABLE `dl_run_members` ADD COLUMN `damage_taken` BIGINT UNSIGNED NOT NULL DEFAULT 0 AFTER `healing_done`');

DROP PROCEDURE IF EXISTS `add_dl_column`;
