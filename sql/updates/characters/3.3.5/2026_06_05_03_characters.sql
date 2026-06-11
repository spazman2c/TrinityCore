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

CALL `add_dl_column`('dl_reward_claims', 'currency_amount', 'ALTER TABLE `dl_reward_claims` ADD COLUMN `currency_amount` INT UNSIGNED NOT NULL DEFAULT 0 AFTER `currency_key`');
CALL `add_dl_column`('dl_reward_claims', 'source_type', 'ALTER TABLE `dl_reward_claims` ADD COLUMN `source_type` VARCHAR(40) NOT NULL DEFAULT ''run'' AFTER `source_run_id`');
CALL `add_dl_column`('dl_reward_claims', 'source_key', 'ALTER TABLE `dl_reward_claims` ADD COLUMN `source_key` VARCHAR(120) NULL AFTER `source_type`');
CALL `add_dl_column`('dl_reward_claim_items', 'delivery_method', 'ALTER TABLE `dl_reward_claim_items` ADD COLUMN `delivery_method` ENUM(''none'',''bag'',''mail'',''failed'') NOT NULL DEFAULT ''none'' AFTER `quantity`');

DROP PROCEDURE IF EXISTS `add_dl_column`;

UPDATE `dl_reward_claims`
SET `source_type` = 'legacy_run',
    `source_key` = CONCAT('legacy-run:', COALESCE(`source_run_id`, 0), ':', `reward_key`, ':', COALESCE(`character_guid`, 0))
WHERE `source_key` IS NULL;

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
  'uk_dl_reward_claims_account_source',
  'ALTER TABLE `dl_reward_claims` ADD UNIQUE KEY `uk_dl_reward_claims_account_source` (`account_id`, `season_id`, `reward_key`, `source_key`)'
);

CALL `add_dl_index`(
  'dl_account_currency_ledger',
  'uk_dl_currency_ledger_reward_claim',
  'ALTER TABLE `dl_account_currency_ledger` ADD UNIQUE KEY `uk_dl_currency_ledger_reward_claim` (`source_type`, `source_id`)'
);

CALL `add_dl_index`(
  'dl_reward_claim_items',
  'uk_dl_reward_claim_items_claim_entry',
  'ALTER TABLE `dl_reward_claim_items` ADD UNIQUE KEY `uk_dl_reward_claim_items_claim_entry` (`claim_id`, `item_entry`)'
);

CALL `add_dl_index`(
  'dl_reward_claims',
  'idx_dl_reward_claims_account_reward_source',
  'ALTER TABLE `dl_reward_claims` ADD KEY `idx_dl_reward_claims_account_reward_source` (`account_id`, `season_id`, `reward_key`, `status`, `source_run_id`)'
);

DROP PROCEDURE IF EXISTS `add_dl_index`;
