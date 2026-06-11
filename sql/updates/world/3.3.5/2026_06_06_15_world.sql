-- Clean up Season 1 ranked Tier 1 reward tooltips and attach custom ranked set IDs.
-- Values are rebuilt from the starter Tier 1 rows so this migration is safe to re-run.

UPDATE `item_template` `ranked`
JOIN `psx_tier1_ranked_gear` `gear` ON `gear`.`item_entry` = `ranked`.`entry`
JOIN `item_template` `base` ON `base`.`entry` = `gear`.`base_entry`
SET
  `ranked`.`name` = REGEXP_REPLACE(`base`.`name`, ' \\(Rank [0-9]+\\)$', ''),
  `ranked`.`description` = CONCAT('|cff00ff00+', `gear`.`gear_rank`, '|r'),
  `ranked`.`ItemLevel` = GREATEST(60, 60 + ((`gear`.`gear_rank` - 1) * 2)),
  `ranked`.`stat_value1` = CAST(ROUND(`base`.`stat_value1` * `gear`.`stat_multiplier` * 1.03) AS SIGNED),
  `ranked`.`stat_value2` = CAST(ROUND(`base`.`stat_value2` * `gear`.`stat_multiplier` * 1.03) AS SIGNED),
  `ranked`.`stat_value3` = CAST(ROUND(`base`.`stat_value3` * `gear`.`stat_multiplier` * 1.03) AS SIGNED),
  `ranked`.`stat_value4` = CAST(ROUND(`base`.`stat_value4` * `gear`.`stat_multiplier` * 1.03) AS SIGNED),
  `ranked`.`stat_value5` = CAST(ROUND(`base`.`stat_value5` * `gear`.`stat_multiplier` * 1.03) AS SIGNED),
  `ranked`.`stat_value6` = CAST(ROUND(`base`.`stat_value6` * `gear`.`stat_multiplier` * 1.03) AS SIGNED),
  `ranked`.`stat_value7` = CAST(ROUND(`base`.`stat_value7` * `gear`.`stat_multiplier` * 1.03) AS SIGNED),
  `ranked`.`stat_value8` = CAST(ROUND(`base`.`stat_value8` * `gear`.`stat_multiplier` * 1.03) AS SIGNED),
  `ranked`.`stat_value9` = CAST(ROUND(`base`.`stat_value9` * `gear`.`stat_multiplier` * 1.03) AS SIGNED),
  `ranked`.`stat_value10` = CAST(ROUND(`base`.`stat_value10` * `gear`.`stat_multiplier` * 1.03) AS SIGNED),
  `ranked`.`dmg_min1` = ROUND(`base`.`dmg_min1` * `gear`.`stat_multiplier` * 1.03, 2),
  `ranked`.`dmg_max1` = ROUND(`base`.`dmg_max1` * `gear`.`stat_multiplier` * 1.03, 2),
  `ranked`.`dmg_min2` = ROUND(`base`.`dmg_min2` * `gear`.`stat_multiplier` * 1.03, 2),
  `ranked`.`dmg_max2` = ROUND(`base`.`dmg_max2` * `gear`.`stat_multiplier` * 1.03, 2),
  `ranked`.`armor` = CAST(ROUND(`base`.`armor` * `gear`.`stat_multiplier` * 1.03) AS UNSIGNED),
  `ranked`.`holy_res` = CAST(ROUND(`base`.`holy_res` * `gear`.`stat_multiplier` * 1.03) AS UNSIGNED),
  `ranked`.`fire_res` = CAST(ROUND(`base`.`fire_res` * `gear`.`stat_multiplier` * 1.03) AS UNSIGNED),
  `ranked`.`nature_res` = CAST(ROUND(`base`.`nature_res` * `gear`.`stat_multiplier` * 1.03) AS UNSIGNED),
  `ranked`.`frost_res` = CAST(ROUND(`base`.`frost_res` * `gear`.`stat_multiplier` * 1.03) AS UNSIGNED),
  `ranked`.`shadow_res` = CAST(ROUND(`base`.`shadow_res` * `gear`.`stat_multiplier` * 1.03) AS UNSIGNED),
  `ranked`.`arcane_res` = CAST(ROUND(`base`.`arcane_res` * `gear`.`stat_multiplier` * 1.03) AS UNSIGNED),
  `ranked`.`block` = CAST(ROUND(`base`.`block` * `gear`.`stat_multiplier` * 1.03) AS UNSIGNED),
  `ranked`.`itemset` = 925000 + ((`gear`.`gear_rank` - 1) * 100) + `gear`.`class_id`,
  `ranked`.`VerifiedBuild` = 12340
WHERE `ranked`.`entry` BETWEEN 925101 AND 934198;
