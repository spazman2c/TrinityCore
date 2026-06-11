-- Phase 7: Add more Classic Dungeon League candidates.
-- These dungeons are fully described for planning/UI, but remain disabled until
-- their creature tuning and placement passes are promoted.

CREATE TABLE IF NOT EXISTS `dl_dungeon_placements` (
  `placement_id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `dungeon_id` INT UNSIGNED NOT NULL,
  `placement_role` ENUM('gate','keystone','cache','staging') NOT NULL,
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `object_entry` INT UNSIGNED NULL,
  `spawn_guid` INT UNSIGNED NULL,
  `position_x` FLOAT NOT NULL,
  `position_y` FLOAT NOT NULL,
  `position_z` FLOAT NOT NULL,
  `orientation` FLOAT NOT NULL DEFAULT 0,
  `phase_mask` INT UNSIGNED NOT NULL DEFAULT 1,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `notes` VARCHAR(255) NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`placement_id`),
  UNIQUE KEY `uk_dl_dungeon_placement_role` (`dungeon_id`, `placement_role`),
  KEY `idx_dl_dungeon_placements_enabled` (`dungeon_id`, `enabled`, `placement_role`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_dungeon_reward_tables` (
  `reward_table_id` INT UNSIGNED NOT NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `dungeon_id` INT UNSIGNED NOT NULL,
  `slug` VARCHAR(80) NOT NULL,
  `name` VARCHAR(100) NOT NULL,
  `completion_reward_key` VARCHAR(80) NOT NULL,
  `first_clear_reward_key` VARCHAR(80) NOT NULL,
  `capstone_reward_key` VARCHAR(80) NOT NULL,
  `failure_reward_key` VARCHAR(80) NOT NULL,
  `currency_key` VARCHAR(40) NOT NULL DEFAULT 'cinder_sigil',
  `completion_quantity` INT UNSIGNED NOT NULL DEFAULT 10,
  `first_clear_quantity` INT UNSIGNED NOT NULL DEFAULT 25,
  `capstone_bonus_per_tier` INT UNSIGNED NOT NULL DEFAULT 5,
  `failure_quantity` INT UNSIGNED NOT NULL DEFAULT 2,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `notes` VARCHAR(255) NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`reward_table_id`),
  UNIQUE KEY `uk_dl_dungeon_reward_table_dungeon` (`season_id`, `dungeon_id`),
  KEY `idx_dl_dungeon_reward_tables_enabled` (`season_id`, `enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_dungeon_leaderboard_config` (
  `season_id` INT UNSIGNED NOT NULL,
  `dungeon_id` INT UNSIGNED NOT NULL,
  `mode` VARCHAR(16) NOT NULL DEFAULT 'core',
  `rank_enabled` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `visible` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `score_weight` DECIMAL(6,3) NOT NULL DEFAULT 1.000,
  `time_weight` DECIMAL(6,3) NOT NULL DEFAULT 1.000,
  `death_penalty` INT UNSIGNED NOT NULL DEFAULT 250,
  `max_party_size` TINYINT UNSIGNED NOT NULL DEFAULT 5,
  `notes` VARCHAR(255) NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`season_id`, `dungeon_id`, `mode`),
  KEY `idx_dl_dungeon_leaderboard_visible` (`season_id`, `visible`, `rank_enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO `dl_dungeon_reward_tables`
(`reward_table_id`, `season_id`, `dungeon_id`, `slug`, `name`, `completion_reward_key`, `first_clear_reward_key`, `capstone_reward_key`, `failure_reward_key`,
 `currency_key`, `completion_quantity`, `first_clear_quantity`, `capstone_bonus_per_tier`, `failure_quantity`, `enabled`, `notes`)
VALUES
(5001, 1, 1001, 'rfc_core_cache', 'Ragefire Core Cache', 'rfc_completion_cache', 'rfc_first_clear_bonus', 'rfc_capstone_bonus', 'rfc_failure_practice',
 'cinder_sigil', 10, 25, 5, 2, 1, 'Active Season 1 reward table.'),
(5002, 1, 1002, 'deadmines_core_cache', 'Deadmines Core Cache', 'deadmines_completion_cache', 'deadmines_first_clear_bonus', 'deadmines_capstone_bonus', 'deadmines_failure_practice',
 'cinder_sigil', 12, 30, 6, 2, 0, 'Coming soon; reward keys reserved.'),
(5003, 1, 1003, 'shadowfang_core_cache', 'Shadowfang Core Cache', 'shadowfang_completion_cache', 'shadowfang_first_clear_bonus', 'shadowfang_capstone_bonus', 'shadowfang_failure_practice',
 'cinder_sigil', 12, 30, 6, 2, 0, 'Coming soon; reward keys reserved.'),
(5004, 1, 1004, 'wailing_caverns_core_cache', 'Wailing Caverns Core Cache', 'wailing_caverns_completion_cache', 'wailing_caverns_first_clear_bonus', 'wailing_caverns_capstone_bonus', 'wailing_caverns_failure_practice',
 'cinder_sigil', 12, 30, 6, 2, 0, 'Coming soon; reward keys reserved.')
ON DUPLICATE KEY UPDATE
  `slug` = VALUES(`slug`),
  `name` = VALUES(`name`),
  `completion_reward_key` = VALUES(`completion_reward_key`),
  `first_clear_reward_key` = VALUES(`first_clear_reward_key`),
  `capstone_reward_key` = VALUES(`capstone_reward_key`),
  `failure_reward_key` = VALUES(`failure_reward_key`),
  `currency_key` = VALUES(`currency_key`),
  `completion_quantity` = VALUES(`completion_quantity`),
  `first_clear_quantity` = VALUES(`first_clear_quantity`),
  `capstone_bonus_per_tier` = VALUES(`capstone_bonus_per_tier`),
  `failure_quantity` = VALUES(`failure_quantity`),
  `enabled` = VALUES(`enabled`),
  `notes` = VALUES(`notes`);

INSERT INTO `dl_dungeons`
(`dungeon_id`, `season_id`, `league_id`, `map_id`, `internal_name`, `display_name`, `mode`,
 `target_time_seconds`, `three_star_time_seconds`, `two_star_time_seconds`, `one_star_time_seconds`,
 `creature_kill_count_required`, `enabled`, `is_capstone`, `reward_table_id`, `notes`)
VALUES
(1002, 1, 1, 36, 'deadmines_founding_trial', 'The Deadmines: Founding Trial', 'core',
 1800, 1080, 1440, 1800, 85, 0, 0, 5002,
 'Coming soon. Boss list, force target, timer windows, placement metadata, rewards, and leaderboard config are staged but inactive.'),
(1003, 1, 1, 33, 'shadowfang_keep_founding_trial', 'Shadowfang Keep: Founding Trial', 'core',
 1800, 1080, 1440, 1800, 80, 0, 0, 5003,
 'Coming soon. Boss list, force target, timer windows, placement metadata, rewards, and leaderboard config are staged but inactive.'),
(1004, 1, 1, 43, 'wailing_caverns_founding_trial', 'Wailing Caverns: Founding Trial', 'core',
 2100, 1260, 1680, 2100, 95, 0, 0, 5004,
 'Coming soon. Boss list, force target, timer windows, placement metadata, rewards, and leaderboard config are staged but inactive.')
ON DUPLICATE KEY UPDATE
  `display_name` = VALUES(`display_name`),
  `target_time_seconds` = VALUES(`target_time_seconds`),
  `three_star_time_seconds` = VALUES(`three_star_time_seconds`),
  `two_star_time_seconds` = VALUES(`two_star_time_seconds`),
  `one_star_time_seconds` = VALUES(`one_star_time_seconds`),
  `creature_kill_count_required` = VALUES(`creature_kill_count_required`),
  `enabled` = VALUES(`enabled`),
  `reward_table_id` = VALUES(`reward_table_id`),
  `notes` = VALUES(`notes`);

UPDATE `dl_dungeons` SET `reward_table_id` = 5001 WHERE `dungeon_id` = 1001;

DELETE FROM `dl_dungeon_objectives` WHERE `dungeon_id` IN (1002, 1003, 1004);
INSERT INTO `dl_dungeon_objectives`
(`dungeon_id`, `objective_type`, `target_entry`, `required_count`, `objective_score`, `description`, `required`)
VALUES
(1002, 'trash_count', 0, 85, 8500, 'Reach 100% enemy forces in The Deadmines', 1),
(1002, 'boss_kill', 644, 1, 1000, 'Defeat Rhahk''Zor', 1),
(1002, 'boss_kill', 642, 1, 1000, 'Defeat Sneed''s Shredder', 1),
(1002, 'boss_kill', 643, 1, 1000, 'Defeat Sneed', 1),
(1002, 'boss_kill', 1763, 1, 1000, 'Defeat Gilnid', 1),
(1002, 'boss_kill', 646, 1, 1000, 'Defeat Mr. Smite', 1),
(1002, 'boss_kill', 645, 1, 1000, 'Defeat Cookie', 1),
(1002, 'boss_kill', 639, 1, 1000, 'Defeat Edwin VanCleef', 1),
(1003, 'trash_count', 0, 80, 8000, 'Reach 100% enemy forces in Shadowfang Keep', 1),
(1003, 'boss_kill', 3914, 1, 1000, 'Defeat Rethilgore', 1),
(1003, 'boss_kill', 3886, 1, 1000, 'Defeat Razorclaw the Butcher', 1),
(1003, 'boss_kill', 3887, 1, 1000, 'Defeat Baron Silverlaine', 1),
(1003, 'boss_kill', 4278, 1, 1000, 'Defeat Commander Springvale', 1),
(1003, 'boss_kill', 4279, 1, 1000, 'Defeat Odo the Blindwatcher', 1),
(1003, 'boss_kill', 4274, 1, 1000, 'Defeat Fenrus the Devourer', 1),
(1003, 'boss_kill', 3927, 1, 1000, 'Defeat Wolf Master Nandos', 1),
(1003, 'boss_kill', 4275, 1, 1000, 'Defeat Archmage Arugal', 1),
(1004, 'trash_count', 0, 95, 9500, 'Reach 100% enemy forces in Wailing Caverns', 1),
(1004, 'boss_kill', 3671, 1, 1000, 'Defeat Lady Anacondra', 1),
(1004, 'boss_kill', 3669, 1, 1000, 'Defeat Lord Cobrahn', 1),
(1004, 'boss_kill', 3653, 1, 1000, 'Defeat Kresh', 1),
(1004, 'boss_kill', 3670, 1, 1000, 'Defeat Lord Pythas', 1),
(1004, 'boss_kill', 3674, 1, 1000, 'Defeat Skum', 1),
(1004, 'boss_kill', 3673, 1, 1000, 'Defeat Lord Serpentis', 1),
(1004, 'boss_kill', 5775, 1, 1000, 'Defeat Verdan the Everliving', 1),
(1004, 'boss_kill', 3654, 1, 1000, 'Defeat Mutanus the Devourer', 1);

DELETE FROM `dl_dungeon_placements` WHERE `dungeon_id` IN (1001, 1002, 1003, 1004);
INSERT INTO `dl_dungeon_placements`
(`dungeon_id`, `placement_role`, `map_id`, `object_entry`, `spawn_guid`, `position_x`, `position_y`, `position_z`, `orientation`, `phase_mask`, `enabled`, `notes`)
VALUES
(1001, 'staging', 389, NULL, NULL, 2.144678, -16.33745, -18.181616, 4.728135, 1, 1, 'Active RFC staging point.'),
(1001, 'gate', 389, 244608, 2134531, 2.144678, -16.33745, -18.181616, 4.728135, 1, 1, 'Active RFC challenge gate collision.'),
(1001, 'keystone', 389, 244606, NULL, 2.144678, -16.33745, -18.181616, 4.728135, 1, 1, 'Active RFC keystone object.'),
(1001, 'cache', 389, 244607, NULL, 0, 0, 0, 0, 1, 1, 'Runtime cache spawns at final boss/last kill position.'),
(1002, 'staging', 36, NULL, NULL, -15.0, -385.0, 61.0, 1.57, 1, 0, 'Coming soon planned staging. Validate coordinates during Deadmines tuning pass.'),
(1002, 'gate', 36, 244608, NULL, -15.0, -385.0, 61.0, 1.57, 1, 0, 'Coming soon planned gate.'),
(1002, 'keystone', 36, 244606, NULL, -17.0, -382.0, 61.0, 1.57, 1, 0, 'Coming soon planned keystone.'),
(1002, 'cache', 36, 244607, NULL, -170.0, -575.0, 20.0, 0.0, 1, 0, 'Coming soon planned cache near final encounter.'),
(1003, 'staging', 33, NULL, NULL, -230.0, 2110.0, 76.0, 1.22, 1, 0, 'Coming soon planned staging. Validate coordinates during Shadowfang tuning pass.'),
(1003, 'gate', 33, 244608, NULL, -230.0, 2110.0, 76.0, 1.22, 1, 0, 'Coming soon planned gate.'),
(1003, 'keystone', 33, 244606, NULL, -226.0, 2106.0, 76.0, 1.22, 1, 0, 'Coming soon planned keystone.'),
(1003, 'cache', 33, 244607, NULL, -250.0, 2250.0, 102.0, 0.0, 1, 0, 'Coming soon planned cache near Arugal.'),
(1004, 'staging', 43, NULL, NULL, -163.0, 132.0, -73.0, 5.83, 1, 0, 'Coming soon planned staging. Validate coordinates during Wailing Caverns tuning pass.'),
(1004, 'gate', 43, 244608, NULL, -163.0, 132.0, -73.0, 5.83, 1, 0, 'Coming soon planned gate.'),
(1004, 'keystone', 43, 244606, NULL, -160.0, 129.0, -73.0, 5.83, 1, 0, 'Coming soon planned keystone.'),
(1004, 'cache', 43, 244607, NULL, -55.0, 275.0, -92.0, 0.0, 1, 0, 'Coming soon planned cache near Mutanus event.');

INSERT INTO `dl_dungeon_leaderboard_config`
(`season_id`, `dungeon_id`, `mode`, `rank_enabled`, `visible`, `score_weight`, `time_weight`, `death_penalty`, `max_party_size`, `notes`)
VALUES
(1, 1001, 'core', 1, 1, 1.000, 1.000, 250, 5, 'Active RFC leaderboard.'),
(1, 1002, 'core', 0, 1, 1.000, 1.000, 250, 5, 'Coming soon. Visible as planned content, not rankable yet.'),
(1, 1003, 'core', 0, 1, 1.000, 1.000, 250, 5, 'Coming soon. Visible as planned content, not rankable yet.'),
(1, 1004, 'core', 0, 1, 1.000, 1.000, 250, 5, 'Coming soon. Visible as planned content, not rankable yet.')
ON DUPLICATE KEY UPDATE
  `rank_enabled` = VALUES(`rank_enabled`),
  `visible` = VALUES(`visible`),
  `score_weight` = VALUES(`score_weight`),
  `time_weight` = VALUES(`time_weight`),
  `death_penalty` = VALUES(`death_penalty`),
  `max_party_size` = VALUES(`max_party_size`),
  `notes` = VALUES(`notes`);

UPDATE `npc_text`
SET `text0_0` = 'Season One: Founding Trials$B$BRagefire Chasm is the active opening dungeon. The Deadmines, Shadowfang Keep, and Wailing Caverns are staged as coming-soon classic dungeon candidates, but they are not open for challenge runs yet.$B$BThe goal of this season is to establish the dungeon loop: learn your role, clear classic dungeons, improve your time, earn rewards, and prepare for league advancement.'
WHERE `ID` = 910001;

UPDATE `npc_text`
SET `text0_0` = 'Your next steps:$B$B1. Make sure your class kit is equipped and your spells are trained.$B2. Speak with the Dungeon Teleporter near the hub.$B3. Run Ragefire Chasm while The Deadmines, Shadowfang Keep, and Wailing Caverns are prepared for later release.$B4. Use .dungeon ready when your group is prepared, and .dungeon status to check run progress.$B5. Return here when new league, capstone, reward, or season systems are added.'
WHERE `ID` = 910006;
