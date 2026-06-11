-- Add the persisted run state used by dungeon league runtime queries.
-- Character-side dl_runs already uses this same state set.

DROP PROCEDURE IF EXISTS `ensure_dl_world_run_state_column`;
DELIMITER //
CREATE PROCEDURE `ensure_dl_world_run_state_column`()
BEGIN
  DECLARE currentColumnType TEXT DEFAULT NULL;
  DECLARE currentIsNullable VARCHAR(3) DEFAULT NULL;
  DECLARE currentColumnDefault TEXT DEFAULT NULL;

  IF NOT EXISTS (
    SELECT 1 FROM `information_schema`.`COLUMNS`
    WHERE `TABLE_SCHEMA` = DATABASE()
      AND `TABLE_NAME` = 'custom_dungeon_runs'
      AND `COLUMN_NAME` = 'state'
  ) THEN
    SET @ddl = 'ALTER TABLE `custom_dungeon_runs` ADD COLUMN `state` ENUM(''completed'',''failed'',''abandoned'',''invalid'') NOT NULL DEFAULT ''completed'' AFTER `mode`';
    PREPARE stmt FROM @ddl;
    EXECUTE stmt;
    DEALLOCATE PREPARE stmt;
  ELSE
    SELECT `COLUMN_TYPE`, `IS_NULLABLE`, `COLUMN_DEFAULT`
      INTO currentColumnType, currentIsNullable, currentColumnDefault
    FROM `information_schema`.`COLUMNS`
    WHERE `TABLE_SCHEMA` = DATABASE()
      AND `TABLE_NAME` = 'custom_dungeon_runs'
      AND `COLUMN_NAME` = 'state'
    LIMIT 1;

    IF currentColumnType <> 'enum(''completed'',''failed'',''abandoned'',''invalid'')'
       OR currentIsNullable <> 'NO'
       OR currentColumnDefault <> 'completed' THEN
      SET @ddl = 'ALTER TABLE `custom_dungeon_runs` MODIFY COLUMN `state` ENUM(''completed'',''failed'',''abandoned'',''invalid'') NOT NULL DEFAULT ''completed''';
      PREPARE stmt FROM @ddl;
      EXECUTE stmt;
      DEALLOCATE PREPARE stmt;
    END IF;
  END IF;
END//
DELIMITER ;

CALL `ensure_dl_world_run_state_column`();

DROP PROCEDURE IF EXISTS `ensure_dl_world_run_state_column`;
