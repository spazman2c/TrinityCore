CREATE TABLE IF NOT EXISTS `dl_account_currency` (
  `account_id` INT UNSIGNED NOT NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `currency_key` VARCHAR(40) NOT NULL,
  `balance` BIGINT NOT NULL DEFAULT 0,
  `total_earned` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `total_spent` BIGINT UNSIGNED NOT NULL DEFAULT 0,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`account_id`, `season_id`, `currency_key`),
  KEY `idx_dl_account_currency_season_currency` (`season_id`, `currency_key`),
  KEY `idx_dl_account_currency_balance` (`season_id`, `currency_key`, `balance`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_account_currency_ledger` (
  `ledger_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `account_id` INT UNSIGNED NOT NULL,
  `character_guid` INT UNSIGNED NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `currency_key` VARCHAR(40) NOT NULL,
  `delta_amount` BIGINT NOT NULL,
  `balance_after` BIGINT NOT NULL,
  `source_type` ENUM('run_complete','reward_claim','admin_grant','admin_remove','season_adjustment','script') NOT NULL,
  `source_id` BIGINT UNSIGNED NULL,
  `reason` VARCHAR(255) NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`ledger_id`),
  KEY `idx_dl_account_currency_ledger_account` (`account_id`, `season_id`, `currency_key`, `created_at`),
  KEY `idx_dl_account_currency_ledger_character` (`character_guid`, `created_at`),
  KEY `idx_dl_account_currency_ledger_source` (`source_type`, `source_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_reward_claims` (
  `claim_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `claim_guid` CHAR(36) NOT NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `character_guid` INT UNSIGNED NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `reward_id` INT UNSIGNED NULL,
  `reward_key` VARCHAR(60) NOT NULL,
  `reward_type` ENUM('item','currency','title','spell','mount','cosmetic','bundle') NOT NULL DEFAULT 'item',
  `currency_key` VARCHAR(40) NULL,
  `currency_cost` INT UNSIGNED NOT NULL DEFAULT 0,
  `source_run_id` BIGINT UNSIGNED NULL,
  `status` ENUM('pending','claimed','delivered','failed','revoked') NOT NULL DEFAULT 'pending',
  `failure_reason` VARCHAR(255) NULL,
  `claimed_at` DATETIME NULL,
  `delivered_at` DATETIME NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`claim_id`),
  UNIQUE KEY `uk_dl_reward_claims_guid` (`claim_guid`),
  KEY `idx_dl_reward_claims_account_status` (`account_id`, `season_id`, `status`),
  KEY `idx_dl_reward_claims_character` (`character_guid`, `created_at`),
  KEY `idx_dl_reward_claims_reward` (`season_id`, `reward_key`),
  KEY `idx_dl_reward_claims_source_run` (`source_run_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_reward_claim_items` (
  `claim_item_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `claim_id` BIGINT UNSIGNED NOT NULL,
  `item_entry` INT UNSIGNED NOT NULL,
  `quantity` INT UNSIGNED NOT NULL DEFAULT 1,
  `mail_id` INT UNSIGNED NULL,
  `delivered` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `delivered_at` DATETIME NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`claim_item_id`),
  KEY `idx_dl_reward_claim_items_claim` (`claim_id`),
  KEY `idx_dl_reward_claim_items_item` (`item_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
