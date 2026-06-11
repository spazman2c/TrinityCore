CREATE TABLE IF NOT EXISTS `dl_currency_types` (
  `currency_key` VARCHAR(40) NOT NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `display_name` VARCHAR(80) NOT NULL,
  `description` VARCHAR(255) NULL,
  `account_wide` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `reset_each_season` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `weekly_cap` INT UNSIGNED NULL,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`currency_key`, `season_id`),
  KEY `idx_dl_currency_types_season_enabled` (`season_id`, `enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_reward_catalog` (
  `reward_id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `season_id` INT UNSIGNED NOT NULL,
  `reward_key` VARCHAR(60) NOT NULL,
  `name` VARCHAR(100) NOT NULL,
  `description` VARCHAR(255) NULL,
  `reward_type` ENUM('item','currency','title','spell','mount','cosmetic','bundle') NOT NULL DEFAULT 'item',
  `item_entry` INT UNSIGNED NULL,
  `spell_id` INT UNSIGNED NULL,
  `title_id` INT UNSIGNED NULL,
  `quantity` INT UNSIGNED NOT NULL DEFAULT 1,
  `currency_key` VARCHAR(40) NULL,
  `currency_cost` INT UNSIGNED NOT NULL DEFAULT 0,
  `required_league_id` TINYINT UNSIGNED NULL,
  `required_dungeon_id` INT UNSIGNED NULL,
  `required_rating` INT UNSIGNED NOT NULL DEFAULT 0,
  `claim_limit_per_account` INT UNSIGNED NULL,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`reward_id`),
  UNIQUE KEY `uk_dl_reward_catalog_season_key` (`season_id`, `reward_key`),
  KEY `idx_dl_reward_catalog_season_enabled` (`season_id`, `enabled`),
  KEY `idx_dl_reward_catalog_currency` (`season_id`, `currency_key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_reward_catalog_items` (
  `reward_item_id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `reward_id` INT UNSIGNED NOT NULL,
  `item_entry` INT UNSIGNED NOT NULL,
  `quantity` INT UNSIGNED NOT NULL DEFAULT 1,
  `description` VARCHAR(160) NULL,
  PRIMARY KEY (`reward_item_id`),
  UNIQUE KEY `uk_dl_reward_catalog_items_entry` (`reward_id`, `item_entry`),
  KEY `idx_dl_reward_catalog_items_reward` (`reward_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

REPLACE INTO `dl_currency_types`
(`currency_key`, `season_id`, `display_name`, `description`, `account_wide`, `reset_each_season`, `weekly_cap`, `enabled`)
VALUES
('founding_mark', 1, 'Founding Marks', 'Season 1 account currency earned from dungeon clears and spent on seasonal rewards.', 1, 1, NULL, 1);
