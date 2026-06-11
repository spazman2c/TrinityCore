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
  'dl_account_currency_ledger',
  'uk_dl_currency_ledger_reward_claim',
  'ALTER TABLE `dl_account_currency_ledger` ADD UNIQUE KEY `uk_dl_currency_ledger_reward_claim` (`source_type`, `source_id`)'
);

CALL `add_dl_index`(
  'dl_reward_claims',
  'idx_dl_reward_claims_account_reward_source',
  'ALTER TABLE `dl_reward_claims` ADD KEY `idx_dl_reward_claims_account_reward_source` (`account_id`, `season_id`, `reward_key`, `status`, `source_run_id`)'
);

DROP PROCEDURE IF EXISTS `add_dl_index`;
