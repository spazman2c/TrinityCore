CREATE TABLE IF NOT EXISTS `dl_loadouts` (
  `loadout_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `account_id` INT UNSIGNED NOT NULL,
  `character_guid` INT UNSIGNED NOT NULL,
  `class_id` TINYINT UNSIGNED NOT NULL,
  `role` ENUM('unknown','tank','healer','damage') NOT NULL DEFAULT 'unknown',
  `spec_key` VARCHAR(40) NOT NULL DEFAULT 'role_default',
  `name` VARCHAR(80) NOT NULL,
  `is_default` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `default_slot` TINYINT UNSIGNED NULL,
  `gear_template_id` BIGINT UNSIGNED NULL,
  `talent_hash` CHAR(64) NULL,
  `glyph_hash` CHAR(64) NULL,
  `gear_hash` CHAR(64) NULL,
  `snapshot_hash` CHAR(64) NULL,
  `source` VARCHAR(24) NOT NULL DEFAULT 'manual',
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`loadout_id`),
  UNIQUE KEY `uk_dl_loadouts_character_default` (`character_guid`, `default_slot`),
  UNIQUE KEY `uk_dl_loadouts_character_name` (`character_guid`, `name`),
  KEY `idx_dl_loadouts_account` (`account_id`),
  KEY `idx_dl_loadouts_character_role` (`character_guid`, `role`),
  KEY `idx_dl_loadouts_template` (`gear_template_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_gear_templates` (
  `gear_template_id` BIGINT UNSIGNED NOT NULL,
  `season_id` INT UNSIGNED NOT NULL DEFAULT 1,
  `league_id` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `class_id` TINYINT UNSIGNED NOT NULL,
  `role` ENUM('tank','healer','damage') NOT NULL,
  `spec_key` VARCHAR(40) NOT NULL DEFAULT 'role_default',
  `name` VARCHAR(80) NOT NULL,
  `description` VARCHAR(255) NULL,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`gear_template_id`),
  UNIQUE KEY `uk_dl_gear_templates_key` (`season_id`, `league_id`, `class_id`, `role`, `spec_key`),
  KEY `idx_dl_gear_templates_lookup` (`enabled`, `season_id`, `league_id`, `class_id`, `role`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_gear_template_items` (
  `gear_template_id` BIGINT UNSIGNED NOT NULL,
  `equipment_slot` TINYINT UNSIGNED NOT NULL,
  `item_entry` INT UNSIGNED NOT NULL,
  `enchant_id` INT UNSIGNED NOT NULL DEFAULT 0,
  `gem_1` INT UNSIGNED NOT NULL DEFAULT 0,
  `gem_2` INT UNSIGNED NOT NULL DEFAULT 0,
  `gem_3` INT UNSIGNED NOT NULL DEFAULT 0,
  PRIMARY KEY (`gear_template_id`, `equipment_slot`),
  KEY `idx_dl_gear_template_items_item` (`item_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_loadout_snapshots` (
  `snapshot_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `loadout_id` BIGINT UNSIGNED NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `character_guid` INT UNSIGNED NOT NULL,
  `class_id` TINYINT UNSIGNED NOT NULL,
  `role` ENUM('unknown','tank','healer','damage') NOT NULL DEFAULT 'unknown',
  `spec_key` VARCHAR(40) NOT NULL DEFAULT 'role_default',
  `gear_template_id` BIGINT UNSIGNED NULL,
  `gear_json` TEXT NULL,
  `talent_json` TEXT NULL,
  `glyph_json` TEXT NULL,
  `gear_hash` CHAR(64) NULL,
  `talent_hash` CHAR(64) NULL,
  `glyph_hash` CHAR(64) NULL,
  `snapshot_hash` CHAR(64) NOT NULL,
  `source` VARCHAR(32) NOT NULL DEFAULT 'manual',
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`snapshot_id`),
  KEY `idx_dl_loadout_snapshots_character` (`character_guid`, `created_at`),
  KEY `idx_dl_loadout_snapshots_loadout` (`loadout_id`),
  KEY `idx_dl_loadout_snapshots_hash` (`snapshot_hash`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_run_member_loadouts` (
  `run_id` BIGINT UNSIGNED NOT NULL,
  `character_guid` INT UNSIGNED NOT NULL,
  `account_id` INT UNSIGNED NOT NULL,
  `loadout_id` BIGINT UNSIGNED NULL,
  `snapshot_id` BIGINT UNSIGNED NULL,
  `role` ENUM('unknown','tank','healer','damage') NOT NULL DEFAULT 'unknown',
  `spec_key` VARCHAR(40) NOT NULL DEFAULT 'role_default',
  `gear_hash` CHAR(64) NULL,
  `talent_hash` CHAR(64) NULL,
  `glyph_hash` CHAR(64) NULL,
  `snapshot_hash` CHAR(64) NULL,
  `locked_at` DATETIME NOT NULL,
  PRIMARY KEY (`run_id`, `character_guid`),
  KEY `idx_dl_run_member_loadouts_snapshot` (`snapshot_id`),
  KEY `idx_dl_run_member_loadouts_character` (`character_guid`, `locked_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_loadout_apply_audit` (
  `apply_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `account_id` INT UNSIGNED NOT NULL,
  `character_guid` INT UNSIGNED NOT NULL,
  `loadout_id` BIGINT UNSIGNED NULL,
  `gear_template_id` BIGINT UNSIGNED NULL,
  `result` ENUM('success','partial','failed') NOT NULL,
  `reason` VARCHAR(255) NULL,
  `map_id` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `instance_id` INT UNSIGNED NOT NULL DEFAULT 0,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`apply_id`),
  KEY `idx_dl_loadout_apply_character` (`character_guid`, `created_at`),
  KEY `idx_dl_loadout_apply_template` (`gear_template_id`, `created_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_loadout_apply_audit_items` (
  `apply_id` BIGINT UNSIGNED NOT NULL,
  `equipment_slot` TINYINT UNSIGNED NOT NULL,
  `new_item_entry` INT UNSIGNED NOT NULL DEFAULT 0,
  `old_item_guid` INT UNSIGNED NOT NULL DEFAULT 0,
  `old_item_entry` INT UNSIGNED NOT NULL DEFAULT 0,
  `result` ENUM('equipped','stored','mailed','skipped','failed') NOT NULL,
  `reason` VARCHAR(255) NULL,
  PRIMARY KEY (`apply_id`, `equipment_slot`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO `dl_gear_templates`
(`gear_template_id`, `season_id`, `league_id`, `class_id`, `role`, `spec_key`, `name`, `description`, `enabled`)
VALUES
(10101, 1, 1, 1,  'tank',   'protection',      'Warrior Starter Tank',   'Starter dungeon league tank template.', 1),
(10102, 1, 1, 1,  'damage', 'arms',            'Warrior Starter DPS',    'Starter dungeon league damage template.', 1),
(10201, 1, 1, 2,  'tank',   'protection',      'Paladin Starter Tank',   'Starter dungeon league tank template.', 1),
(10202, 1, 1, 2,  'healer', 'holy',            'Paladin Starter Healer', 'Starter dungeon league healer template.', 1),
(10203, 1, 1, 2,  'damage', 'retribution',     'Paladin Starter DPS',    'Starter dungeon league damage template.', 1),
(10301, 1, 1, 3,  'damage', 'marksmanship',    'Hunter Starter DPS',     'Starter dungeon league damage template.', 1),
(10401, 1, 1, 4,  'damage', 'combat',          'Rogue Starter DPS',      'Starter dungeon league damage template.', 1),
(10501, 1, 1, 5,  'healer', 'discipline',      'Priest Starter Healer',  'Starter dungeon league healer template.', 1),
(10502, 1, 1, 5,  'damage', 'shadow',          'Priest Starter DPS',     'Starter dungeon league damage template.', 1),
(10701, 1, 1, 7,  'healer', 'restoration',     'Shaman Starter Healer',  'Starter dungeon league healer template.', 1),
(10702, 1, 1, 7,  'damage', 'elemental',       'Shaman Starter DPS',     'Starter dungeon league damage template.', 1),
(10801, 1, 1, 8,  'damage', 'fire',            'Mage Starter DPS',       'Starter dungeon league damage template.', 1),
(10901, 1, 1, 9,  'damage', 'affliction',      'Warlock Starter DPS',    'Starter dungeon league damage template.', 1),
(11101, 1, 1, 11, 'tank',   'guardian',        'Druid Starter Tank',     'Starter dungeon league tank template.', 1),
(11102, 1, 1, 11, 'healer', 'restoration',     'Druid Starter Healer',   'Starter dungeon league healer template.', 1),
(11103, 1, 1, 11, 'damage', 'balance',         'Druid Starter DPS',      'Starter dungeon league damage template.', 1)
ON DUPLICATE KEY UPDATE `name` = VALUES(`name`), `description` = VALUES(`description`), `enabled` = VALUES(`enabled`);

INSERT INTO `dl_gear_template_items` (`gear_template_id`, `equipment_slot`, `item_entry`)
VALUES
(10101, 2, 42949), (10101, 4, 48685), (10101, 15, 48716), (10101, 12, 42991), (10101, 13, 42991),
(10102, 2, 42949), (10102, 4, 48685), (10102, 15, 42943), (10102, 12, 42991), (10102, 13, 42991),
(10201, 2, 42949), (10201, 4, 48685), (10201, 15, 48716), (10201, 12, 42991), (10201, 13, 42991),
(10202, 2, 42951), (10202, 4, 48683), (10202, 15, 42948), (10202, 12, 42992), (10202, 13, 42992),
(10203, 2, 42949), (10203, 4, 48685), (10203, 15, 44092), (10203, 12, 42991), (10203, 13, 42991),
(10301, 2, 42950), (10301, 4, 48677), (10301, 15, 42945), (10301, 17, 42946), (10301, 12, 42991), (10301, 13, 42991),
(10401, 2, 42952), (10401, 4, 48689), (10401, 15, 42944), (10401, 16, 44091), (10401, 12, 42991), (10401, 13, 42991),
(10501, 2, 42985), (10501, 4, 48691), (10501, 15, 42948), (10501, 12, 42992), (10501, 13, 42992),
(10502, 2, 42985), (10502, 4, 48691), (10502, 15, 42947), (10502, 12, 42992), (10502, 13, 42992),
(10701, 2, 42951), (10701, 4, 48683), (10701, 15, 42948), (10701, 12, 42992), (10701, 13, 42992),
(10702, 2, 42951), (10702, 4, 48683), (10702, 15, 42947), (10702, 12, 42992), (10702, 13, 42992),
(10801, 2, 42985), (10801, 4, 48691), (10801, 15, 42947), (10801, 12, 42992), (10801, 13, 42992),
(10901, 2, 42985), (10901, 4, 48691), (10901, 15, 42947), (10901, 12, 42992), (10901, 13, 42992),
(11101, 2, 42984), (11101, 4, 48677), (11101, 15, 48718), (11101, 12, 42991), (11101, 13, 42991),
(11102, 2, 42984), (11102, 4, 48683), (11102, 15, 42948), (11102, 12, 42992), (11102, 13, 42992),
(11103, 2, 42984), (11103, 4, 48683), (11103, 15, 42947), (11103, 12, 42992), (11103, 13, 42992)
ON DUPLICATE KEY UPDATE `item_entry` = VALUES(`item_entry`);

INSERT INTO `dl_loadouts`
(`account_id`, `character_guid`, `class_id`, `role`, `spec_key`, `name`, `is_default`, `default_slot`, `gear_template_id`, `source`)
SELECT
  rp.`account_id`,
  rp.`character_guid`,
  rp.`class`,
  CASE WHEN rp.`role` = 'dps' THEN 'damage' WHEN rp.`role` IN ('tank','healer','damage') THEN rp.`role` ELSE 'unknown' END,
  COALESCE(gt.`spec_key`, 'role_default'),
  CONCAT(CASE WHEN rp.`role` = 'tank' THEN 'Tank' WHEN rp.`role` = 'healer' THEN 'Healer' ELSE 'DPS' END, ' Default'),
  1,
  1,
  gt.`gear_template_id`,
  'role_preference_backfill'
FROM `dl_character_role_preferences` rp
LEFT JOIN `dl_gear_templates` gt
  ON gt.`season_id` = 1
 AND gt.`league_id` = 1
 AND gt.`class_id` = rp.`class`
 AND gt.`role` = (CASE WHEN rp.`role` = 'dps' THEN 'damage' ELSE rp.`role` END) COLLATE utf8mb4_unicode_ci
 AND gt.`enabled` = 1
ON DUPLICATE KEY UPDATE
  `role` = VALUES(`role`),
  `spec_key` = VALUES(`spec_key`),
  `gear_template_id` = VALUES(`gear_template_id`),
  `is_default` = 1,
  `default_slot` = 1,
  `source` = 'role_preference_backfill';
