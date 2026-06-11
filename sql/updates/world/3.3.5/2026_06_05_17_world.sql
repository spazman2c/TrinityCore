-- Fair-play invalidation rules for Dungeon League runs.
-- Add spell IDs or item entries here when a buff/item should make an active run
-- ineligible for leaderboards. Runtime also invalidates GM mode, party changes,
-- late joins, abnormal movement, and suspicious addon movement commands.

CREATE TABLE IF NOT EXISTS `dl_forbidden_auras` (
  `spell_id` INT UNSIGNED NOT NULL,
  `reason` VARCHAR(255) NULL,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  PRIMARY KEY (`spell_id`),
  KEY `idx_dl_forbidden_auras_enabled` (`enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_forbidden_items` (
  `item_entry` INT UNSIGNED NOT NULL,
  `reason` VARCHAR(255) NULL,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  PRIMARY KEY (`item_entry`),
  KEY `idx_dl_forbidden_items_enabled` (`enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
