ALTER TABLE `dl_runs`
  MODIFY COLUMN `state` ENUM('completed','failed','abandoned','invalid') NOT NULL DEFAULT 'completed';

DROP PROCEDURE IF EXISTS `add_dl_index`;
DELIMITER //
CREATE PROCEDURE `add_dl_index`(
  IN tableName VARCHAR(64),
  IN indexName VARCHAR(64),
  IN alterSql TEXT
)
BEGIN
  IF NOT EXISTS (
    SELECT 1 FROM `information_schema`.`STATISTICS`
    WHERE `TABLE_SCHEMA` = DATABASE()
      AND `TABLE_NAME` = tableName
      AND `INDEX_NAME` = indexName
  ) THEN
    SET @ddl = alterSql;
    PREPARE stmt FROM @ddl;
    EXECUTE stmt;
    DEALLOCATE PREPARE stmt;
  END IF;
END//
DELIMITER ;

CALL `add_dl_index`(
  'dl_reward_claims',
  'uk_dl_reward_claims_run_character_reward',
  'ALTER TABLE `dl_reward_claims` ADD UNIQUE KEY `uk_dl_reward_claims_run_character_reward` (`source_run_id`, `character_guid`, `reward_key`)'
);

DROP PROCEDURE IF EXISTS `add_dl_index`;
