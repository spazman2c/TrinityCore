-- Phase 3: formal Season 1 league ladder and data-driven unlock rules.

INSERT INTO `dl_leagues`
(`league_id`, `season_id`, `slug`, `name`, `rank_order`, `min_rating`, `base_hp_multiplier`, `base_damage_multiplier`, `max_affixes`, `capstone_dungeon_id`)
VALUES
(1, 1, 'recruit', 'Recruit', 1, 0, 1.000, 1.000, 0, 1001),
(2, 1, 'adept', 'Adept', 2, 900, 1.350, 1.200, 1, 1001),
(3, 1, 'warden', 'Warden', 3, 1400, 1.850, 1.450, 2, 1001),
(4, 1, 'ascendant', 'Ascendant', 4, 1800, 2.500, 1.800, 3, 1001)
ON DUPLICATE KEY UPDATE
  `season_id` = VALUES(`season_id`),
  `slug` = VALUES(`slug`),
  `name` = VALUES(`name`),
  `rank_order` = VALUES(`rank_order`),
  `min_rating` = VALUES(`min_rating`),
  `base_hp_multiplier` = VALUES(`base_hp_multiplier`),
  `base_damage_multiplier` = VALUES(`base_damage_multiplier`),
  `max_affixes` = VALUES(`max_affixes`),
  `capstone_dungeon_id` = VALUES(`capstone_dungeon_id`);

CREATE TABLE IF NOT EXISTS `dl_league_unlock_rules` (
  `rule_id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `season_id` INT UNSIGNED NOT NULL,
  `from_league_id` TINYINT UNSIGNED NOT NULL,
  `to_league_id` TINYINT UNSIGNED NOT NULL,
  `required_core_clears` INT UNSIGNED NOT NULL DEFAULT 0,
  `required_distinct_dungeons` INT UNSIGNED NOT NULL DEFAULT 0,
  `required_rating` INT UNSIGNED NOT NULL DEFAULT 0,
  `required_capstone_dungeon_id` INT UNSIGNED NULL,
  `required_capstone_tier` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `require_timed_clear` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `max_deaths` INT UNSIGNED NULL,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`rule_id`),
  UNIQUE KEY `uk_dl_league_unlock_rules` (`season_id`, `from_league_id`, `to_league_id`),
  KEY `idx_dl_league_unlock_rules_from` (`season_id`, `from_league_id`, `enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO `dl_league_unlock_rules`
(`season_id`, `from_league_id`, `to_league_id`, `required_core_clears`, `required_distinct_dungeons`, `required_rating`, `required_capstone_dungeon_id`, `required_capstone_tier`, `require_timed_clear`, `max_deaths`, `enabled`)
VALUES
(1, 1, 2, 5, 1, 0, 1001, 3, 0, NULL, 1),
(1, 2, 3, 8, 1, 900, 1001, 6, 1, NULL, 1),
(1, 3, 4, 10, 1, 1400, 1001, 9, 1, 3, 1)
ON DUPLICATE KEY UPDATE
  `required_core_clears` = VALUES(`required_core_clears`),
  `required_distinct_dungeons` = VALUES(`required_distinct_dungeons`),
  `required_rating` = VALUES(`required_rating`),
  `required_capstone_dungeon_id` = VALUES(`required_capstone_dungeon_id`),
  `required_capstone_tier` = VALUES(`required_capstone_tier`),
  `require_timed_clear` = VALUES(`require_timed_clear`),
  `max_deaths` = VALUES(`max_deaths`),
  `enabled` = VALUES(`enabled`);
