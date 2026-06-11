CREATE TABLE IF NOT EXISTS `dl_character_role_preferences` (
  `character_guid` INT UNSIGNED NOT NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `class` TINYINT UNSIGNED NOT NULL,
  `role` VARCHAR(16) NOT NULL,
  `source` VARCHAR(24) NOT NULL DEFAULT 'manual',
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`character_guid`),
  KEY `idx_dl_character_role_preferences_account` (`account_id`),
  KEY `idx_dl_character_role_preferences_role` (`role`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
