-- Normalize league scores and ratings from valid leaderboard rows.
-- Previous progress writes used raw run score as rating, producing six-figure
-- ratings that bypassed the 900/1400/1800 league thresholds.

DROP TEMPORARY TABLE IF EXISTS `tmp_psx_normalized_league_scores`;
CREATE TEMPORARY TABLE `tmp_psx_normalized_league_scores` AS
SELECT
  `e`.`run_id`,
  `e`.`season_id`,
  `e`.`league_id`,
  `e`.`dungeon_id`,
  `e`.`mode`,
  `e`.`is_valid`,
  `e`.`archived`,
  COALESCE(`m`.`account_id`, 0) AS `account_id`,
  COALESCE(`m`.`character_guid`, 0) AS `character_guid`,
  `e`.`capstone_tier`,
  `e`.`score` AS `old_score`,
  CAST(GREATEST(0, ROUND(
    (
      (
        (LEAST(COALESCE(`e`.`stars`, 0), 3) * 25000) +
        (COALESCE(`e`.`capstone_tier`, 0) * 5000) +
        (LEAST(COALESCE(`e`.`completion_percent`, 0), 100) * 100) +
        ((CASE
          WHEN COALESCE(`e`.`bosses_required`, 0) > 0 THEN LEAST(COALESCE(`e`.`bosses_killed`, 0), `e`.`bosses_required`)
          ELSE COALESCE(`e`.`bosses_killed`, 0)
        END) * 1000) -
        (COALESCE(`e`.`deaths`, 0) * CASE
          WHEN COALESCE(`cfg`.`death_penalty`, 0) >= 1000 THEN `cfg`.`death_penalty`
          ELSE 2500
        END)
      ) * CASE
        WHEN COALESCE(`cfg`.`score_weight`, 0) BETWEEN 0.001 AND 0.100 THEN `cfg`.`score_weight`
        ELSE 0.012
      END
    ) +
    (
      (GREATEST(
        CASE
          WHEN `e`.`season_id` = 1 AND `e`.`dungeon_id` = 1001 THEN 1800
          ELSE COALESCE(NULLIF(`e`.`time_limit_seconds`, 0), 1800)
        END,
        COALESCE(`e`.`duration_seconds`, 0)
      ) - COALESCE(`e`.`duration_seconds`, 0)) *
      15 *
      CASE
        WHEN COALESCE(`cfg`.`time_weight`, 0) BETWEEN 0.001 AND 0.100 THEN `cfg`.`time_weight`
        ELSE 0.010
      END
    )
  )) AS UNSIGNED) AS `normalized_score`,
  `e`.`completed_at`
FROM `dl_leaderboard_entries` `e`
LEFT JOIN `dl_run_members` `m` ON `m`.`run_id` = `e`.`run_id`
LEFT JOIN `world`.`dl_dungeon_leaderboard_config` `cfg`
  ON `cfg`.`season_id` = `e`.`season_id`
 AND `cfg`.`dungeon_id` = `e`.`dungeon_id`
 AND `cfg`.`mode` = `e`.`mode`
WHERE `e`.`state` = 'completed'
  AND COALESCE(`e`.`stars`, 0) > 0;

ALTER TABLE `tmp_psx_normalized_league_scores`
  ADD KEY `idx_tmp_psx_scores_run` (`run_id`),
  ADD KEY `idx_tmp_psx_scores_character` (`season_id`, `character_guid`),
  ADD KEY `idx_tmp_psx_scores_account_league` (`account_id`, `season_id`, `league_id`),
  ADD KEY `idx_tmp_psx_scores_account_season` (`account_id`, `season_id`);

DROP TEMPORARY TABLE IF EXISTS `tmp_psx_normalized_run_scores`;
CREATE TEMPORARY TABLE `tmp_psx_normalized_run_scores` AS
SELECT
  `run_id`,
  MAX(`normalized_score`) AS `normalized_score`
FROM `tmp_psx_normalized_league_scores`
GROUP BY `run_id`;

ALTER TABLE `tmp_psx_normalized_run_scores`
  ADD PRIMARY KEY (`run_id`);

UPDATE `dl_leaderboard_entries` `e`
JOIN `tmp_psx_normalized_run_scores` `s` ON `s`.`run_id` = `e`.`run_id`
   SET `e`.`score` = `s`.`normalized_score`;

UPDATE `dl_runs` `r`
JOIN `tmp_psx_normalized_run_scores` `s` ON `s`.`run_id` = `r`.`run_id`
   SET `r`.`score` = `s`.`normalized_score`
 WHERE `r`.`state` = 'completed';

UPDATE `dl_player_season_progress`
   SET `rating` = 0,
       `best_score` = 0,
       `runs_completed` = 0,
       `last_run_at` = NULL;

INSERT INTO `dl_player_season_progress`
(`season_id`, `character_guid`, `account_id`, `league_id`, `rating`, `best_score`, `runs_completed`, `last_run_at`)
SELECT
  `season_id`,
  `character_guid`,
  MAX(`account_id`),
  MAX(`league_id`),
  MAX(`normalized_score`),
  MAX(`normalized_score`),
  COUNT(DISTINCT `run_id`),
  MAX(`completed_at`)
FROM `tmp_psx_normalized_league_scores`
WHERE `account_id` > 0
  AND `character_guid` > 0
  AND `is_valid` = 1
  AND `archived` = 0
GROUP BY `season_id`, `character_guid`
ON DUPLICATE KEY UPDATE
  `account_id` = VALUES(`account_id`),
  `league_id` = VALUES(`league_id`),
  `rating` = VALUES(`rating`),
  `best_score` = VALUES(`best_score`),
  `runs_completed` = VALUES(`runs_completed`),
  `last_run_at` = VALUES(`last_run_at`);

UPDATE `dl_account_league_progress`
   SET `rating` = 0,
       `best_score` = 0,
       `core_clears` = 0,
       `capstone_clears` = 0,
       `highest_capstone_tier` = 0,
       `runs_completed` = 0,
       `last_run_at` = NULL;

INSERT INTO `dl_account_league_progress`
(`account_id`, `season_id`, `league_id`, `core_clears`, `capstone_clears`, `highest_capstone_tier`, `rating`, `best_score`, `runs_completed`, `unlocked_at`, `last_run_at`)
SELECT
  `account_id`,
  `season_id`,
  `league_id`,
  COUNT(DISTINCT CASE WHEN `capstone_tier` = 0 THEN `run_id` END),
  COUNT(DISTINCT CASE WHEN `capstone_tier` > 0 THEN `run_id` END),
  MAX(`capstone_tier`),
  MAX(`normalized_score`),
  MAX(`normalized_score`),
  COUNT(DISTINCT `run_id`),
  MIN(`completed_at`),
  MAX(`completed_at`)
FROM `tmp_psx_normalized_league_scores`
WHERE `account_id` > 0
  AND `is_valid` = 1
  AND `archived` = 0
GROUP BY `account_id`, `season_id`, `league_id`
ON DUPLICATE KEY UPDATE
  `core_clears` = VALUES(`core_clears`),
  `capstone_clears` = VALUES(`capstone_clears`),
  `highest_capstone_tier` = VALUES(`highest_capstone_tier`),
  `rating` = VALUES(`rating`),
  `best_score` = VALUES(`best_score`),
  `runs_completed` = VALUES(`runs_completed`),
  `unlocked_at` = COALESCE(`unlocked_at`, VALUES(`unlocked_at`)),
  `last_run_at` = VALUES(`last_run_at`);

UPDATE `dl_account_season_progress`
   SET `rating` = 0,
       `best_score` = 0,
       `core_clears` = 0,
       `capstone_clears` = 0,
       `highest_capstone_tier` = 0,
       `last_run_at` = NULL,
       `last_progress_at` = NULL;

INSERT INTO `dl_account_season_progress`
(`account_id`, `season_id`, `current_league_id`, `highest_league_id`, `rating`, `best_score`, `core_clears`, `capstone_clears`, `highest_capstone_tier`, `last_run_at`, `last_progress_at`)
SELECT
  `account_id`,
  `season_id`,
  GREATEST(1, MAX(`league_id`)),
  GREATEST(1, MAX(`league_id`)),
  MAX(`normalized_score`),
  MAX(`normalized_score`),
  COUNT(DISTINCT CASE WHEN `capstone_tier` = 0 THEN `run_id` END),
  COUNT(DISTINCT CASE WHEN `capstone_tier` > 0 THEN `run_id` END),
  MAX(`capstone_tier`),
  MAX(`completed_at`),
  MAX(`completed_at`)
FROM `tmp_psx_normalized_league_scores`
WHERE `account_id` > 0
  AND `is_valid` = 1
  AND `archived` = 0
GROUP BY `account_id`, `season_id`
ON DUPLICATE KEY UPDATE
  `current_league_id` = GREATEST(`current_league_id`, VALUES(`current_league_id`)),
  `highest_league_id` = GREATEST(`highest_league_id`, VALUES(`highest_league_id`)),
  `rating` = VALUES(`rating`),
  `best_score` = VALUES(`best_score`),
  `core_clears` = VALUES(`core_clears`),
  `capstone_clears` = VALUES(`capstone_clears`),
  `highest_capstone_tier` = VALUES(`highest_capstone_tier`),
  `last_run_at` = VALUES(`last_run_at`),
  `last_progress_at` = VALUES(`last_progress_at`);

DROP TEMPORARY TABLE IF EXISTS `tmp_psx_normalized_run_scores`;
DROP TEMPORARY TABLE IF EXISTS `tmp_psx_normalized_league_scores`;
