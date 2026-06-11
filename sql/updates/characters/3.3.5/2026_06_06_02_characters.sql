-- Server stability foundation: canonical run backfill, active run heartbeats,
-- and operational tables for safer recovery/admin workflows.

ALTER TABLE `dl_runs`
  MODIFY COLUMN `state` ENUM('active','completed','failed','abandoned','invalid','crashed','stale') NOT NULL DEFAULT 'completed';

ALTER TABLE `dl_leaderboard_entries`
  MODIFY COLUMN `state` ENUM('completed','failed','abandoned','invalid','crashed','stale') NOT NULL DEFAULT 'completed';

CREATE TABLE IF NOT EXISTS `dl_active_runs` (
  `run_id` BIGINT UNSIGNED NOT NULL,
  `season_id` INT UNSIGNED NOT NULL,
  `league_id` TINYINT UNSIGNED NOT NULL,
  `dungeon_id` INT UNSIGNED NOT NULL,
  `map_id` SMALLINT UNSIGNED NOT NULL,
  `instance_id` INT UNSIGNED NOT NULL,
  `mode` VARCHAR(16) NOT NULL DEFAULT 'core',
  `state` ENUM('countdown','in_progress','completed','failed','abandoned','invalid','crashed','stale') NOT NULL DEFAULT 'in_progress',
  `capstone_tier` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `capstone_item_entry` INT UNSIGNED NOT NULL DEFAULT 0,
  `capstone_owner_guid` INT UNSIGNED NOT NULL DEFAULT 0,
  `started_at` DATETIME NOT NULL,
  `last_heartbeat_at` DATETIME NOT NULL,
  `last_checkpoint_at` DATETIME NOT NULL,
  `creature_kills` INT UNSIGNED NOT NULL DEFAULT 0,
  `creature_kill_target` INT UNSIGNED NOT NULL DEFAULT 0,
  `completion_percent` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `bosses_killed` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `bosses_required` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
  `deaths` INT UNSIGNED NOT NULL DEFAULT 0,
  `is_valid` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `invalid_reason` VARCHAR(255) NULL,
  `roster_json` TEXT NULL,
  `checkpoint_json` TEXT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`run_id`),
  UNIQUE KEY `uk_dl_active_runs_map_instance` (`map_id`, `instance_id`),
  KEY `idx_dl_active_runs_state_heartbeat` (`state`, `last_heartbeat_at`),
  KEY `idx_dl_active_runs_dungeon` (`season_id`, `dungeon_id`, `state`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS `dl_run_admin_deletes` (
  `delete_id` BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  `run_id` BIGINT UNSIGNED NOT NULL,
  `admin_account_id` INT UNSIGNED NOT NULL,
  `admin_username` VARCHAR(64) NOT NULL DEFAULT '',
  `reason` VARCHAR(255) NOT NULL DEFAULT 'admin_delete',
  `snapshot_json` MEDIUMTEXT NULL,
  `deleted_at` DATETIME NOT NULL,
  PRIMARY KEY (`delete_id`),
  KEY `idx_dl_run_admin_deletes_run` (`run_id`),
  KEY `idx_dl_run_admin_deletes_admin` (`admin_account_id`, `deleted_at`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP PROCEDURE IF EXISTS `add_dl_index_if_missing`;
DELIMITER //
CREATE PROCEDURE `add_dl_index_if_missing`(
  IN `p_table` VARCHAR(64),
  IN `p_index` VARCHAR(64),
  IN `p_ddl` TEXT
)
BEGIN
  IF NOT EXISTS (
    SELECT 1
      FROM `information_schema`.`STATISTICS`
     WHERE `TABLE_SCHEMA` = DATABASE()
       AND `TABLE_NAME` = `p_table`
       AND `INDEX_NAME` = `p_index`
  ) THEN
    SET @ddl = `p_ddl`;
    PREPARE stmt FROM @ddl;
    EXECUTE stmt;
    DEALLOCATE PREPARE stmt;
  END IF;
END//
DELIMITER ;

CALL `add_dl_index_if_missing`('dl_run_events', 'idx_dl_run_events_run_time',
  'ALTER TABLE `dl_run_events` ADD KEY `idx_dl_run_events_run_time` (`run_id`, `created_at`)');
CALL `add_dl_index_if_missing`('dl_reward_claims', 'idx_dl_reward_claims_source_status',
  'ALTER TABLE `dl_reward_claims` ADD KEY `idx_dl_reward_claims_source_status` (`source_run_id`, `status`)');
CALL `add_dl_index_if_missing`('dl_pending_capstone_refunds', 'idx_dl_pending_capstone_refunds_status_created',
  'ALTER TABLE `dl_pending_capstone_refunds` ADD KEY `idx_dl_pending_capstone_refunds_status_created` (`status`, `created_at`)');

DROP PROCEDURE IF EXISTS `add_dl_index_if_missing`;

INSERT INTO `dl_runs`
(`legacy_run_id`, `season_id`, `league_id`, `dungeon_id`, `map_id`, `instance_id`, `mode`, `capstone_tier`, `capstone_item_entry`,
 `health_multiplier`, `damage_multiplier`, `state`, `started_at`, `completed_at`, `duration_seconds`, `time_limit_seconds`, `deaths`,
 `creature_kills`, `creature_kill_target`, `completion_percent`, `bosses_killed`, `bosses_required`, `stars`, `score`, `is_valid`,
 `invalid_reason`, `affixes`)
SELECT
  w.`id`, w.`season_id`, w.`league_id`, w.`dungeon_id`, w.`map_id`, w.`instance_id`, w.`mode`,
  COALESCE(w.`capstone_tier`, 0), COALESCE(w.`capstone_item_entry`, 0), COALESCE(w.`health_multiplier`, 1.000),
  COALESCE(w.`damage_multiplier`, 1.000), w.`state`, w.`started_at`, w.`completed_at`, w.`duration_seconds`, w.`time_limit_seconds`,
  COALESCE(w.`deaths`, 0), COALESCE(w.`creature_kills`, 0), COALESCE(w.`creature_kill_target`, 0), COALESCE(w.`completion_percent`, 0),
  COALESCE(w.`bosses_killed`, 0), COALESCE(w.`bosses_required`, 0), COALESCE(w.`stars`, 0), COALESCE(w.`score`, 0), COALESCE(w.`is_valid`, 0),
  w.`invalid_reason`, w.`affixes`
FROM `world`.`custom_dungeon_runs` w
LEFT JOIN `dl_runs` r ON r.`legacy_run_id` = w.`id`
WHERE r.`run_id` IS NULL;

INSERT INTO `dl_run_members`
(`run_id`, `character_guid`, `account_id`, `class`, `role`, `joined_at`, `completed`, `rewarded`)
SELECT
  r.`run_id`,
  CAST(TRIM(j.`guid`) AS UNSIGNED),
  COALESCE(c.`account`, 0),
  COALESCE(c.`class`, 0),
  'unknown',
  r.`started_at`,
  r.`state` = 'completed',
  0
FROM `dl_runs` r
JOIN `world`.`custom_dungeon_runs` w ON w.`id` = r.`legacy_run_id`
JOIN JSON_TABLE(
  CONCAT('["', REPLACE(REPLACE(COALESCE(w.`participants`, ''), ' ', ''), ',', '","'), '"]'),
  '$[*]' COLUMNS (`guid` VARCHAR(20) PATH '$')
) j
LEFT JOIN `characters` c ON c.`guid` = CAST(TRIM(j.`guid`) AS UNSIGNED)
WHERE r.`legacy_run_id` IS NOT NULL
  AND TRIM(j.`guid`) REGEXP '^[0-9]+$'
ON DUPLICATE KEY UPDATE
  `account_id` = VALUES(`account_id`),
  `class` = VALUES(`class`);

INSERT INTO `dl_leaderboard_entries`
(`run_id`, `season_id`, `league_id`, `dungeon_id`, `map_id`, `instance_id`, `mode`, `state`, `score`, `duration_seconds`,
 `time_limit_seconds`, `deaths`, `creature_kills`, `creature_kill_target`, `completion_percent`, `bosses_killed`, `bosses_required`,
 `stars`, `capstone_tier`, `capstone_item_entry`, `affixes`, `party_size`, `party_composition`, `party_display`, `party_accounts_json`,
 `party_characters_json`, `party_names_json`, `party_roles_json`, `party_classes_json`, `party_specs_json`, `is_valid`, `invalid_reason`,
 `started_at`, `completed_at`)
SELECT
  r.`run_id`, r.`season_id`, r.`league_id`, r.`dungeon_id`, r.`map_id`, r.`instance_id`, r.`mode`, r.`state`, r.`score`,
  r.`duration_seconds`, r.`time_limit_seconds`, r.`deaths`, r.`creature_kills`, r.`creature_kill_target`, r.`completion_percent`,
  r.`bosses_killed`, r.`bosses_required`, r.`stars`, r.`capstone_tier`, r.`capstone_item_entry`, r.`affixes`,
  COUNT(m.`character_guid`),
  CONCAT('Tank ', COALESCE(SUM(m.`role` = 'tank'), 0), '/1, Healer ', COALESCE(SUM(m.`role` = 'healer'), 0), '/1, DPS ', COALESCE(SUM(m.`role` = 'damage'), 0), '/3'),
  COALESCE(GROUP_CONCAT(c.`name` ORDER BY c.`name` SEPARATOR ', '), ''),
  CONCAT('[', COALESCE(GROUP_CONCAT(m.`account_id` ORDER BY m.`character_guid` SEPARATOR ','), ''), ']'),
  CONCAT('[', COALESCE(GROUP_CONCAT(m.`character_guid` ORDER BY m.`character_guid` SEPARATOR ','), ''), ']'),
  CONCAT('[', COALESCE(GROUP_CONCAT(JSON_QUOTE(COALESCE(c.`name`, 'Unknown')) ORDER BY m.`character_guid` SEPARATOR ','), ''), ']'),
  CONCAT('[', COALESCE(GROUP_CONCAT(JSON_QUOTE(m.`role`) ORDER BY m.`character_guid` SEPARATOR ','), ''), ']'),
  CONCAT('[', COALESCE(GROUP_CONCAT(m.`class` ORDER BY m.`character_guid` SEPARATOR ','), ''), ']'),
  '[]',
  r.`is_valid`, r.`invalid_reason`, r.`started_at`, r.`completed_at`
FROM `dl_runs` r
LEFT JOIN `dl_run_members` m ON m.`run_id` = r.`run_id`
LEFT JOIN `characters` c ON c.`guid` = m.`character_guid`
WHERE r.`legacy_run_id` IS NOT NULL
GROUP BY r.`run_id`
ON DUPLICATE KEY UPDATE
  `state` = VALUES(`state`),
  `score` = VALUES(`score`),
  `is_valid` = VALUES(`is_valid`),
  `invalid_reason` = VALUES(`invalid_reason`),
  `party_size` = VALUES(`party_size`),
  `party_display` = VALUES(`party_display`);
