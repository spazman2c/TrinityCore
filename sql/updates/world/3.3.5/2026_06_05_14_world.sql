-- Retune RFC capstone health/damage around the level-60 dungeon baseline.
-- The dungeon templates are already scaled for level 60, so capstones should
-- add pressure without turning early tiers into long trash grinds.

UPDATE `dl_capstones`
SET
  `health_multiplier` = CASE `tier`
    WHEN 1 THEN 1.000
    WHEN 2 THEN 1.040
    WHEN 3 THEN 1.090
    WHEN 4 THEN 1.150
    WHEN 5 THEN 1.220
    WHEN 6 THEN 1.300
    WHEN 7 THEN 1.390
    WHEN 8 THEN 1.490
    WHEN 9 THEN 1.600
    WHEN 10 THEN 1.720
  END,
  `damage_multiplier` = CASE `tier`
    WHEN 1 THEN 1.000
    WHEN 2 THEN 1.035
    WHEN 3 THEN 1.075
    WHEN 4 THEN 1.120
    WHEN 5 THEN 1.170
    WHEN 6 THEN 1.225
    WHEN 7 THEN 1.285
    WHEN 8 THEN 1.350
    WHEN 9 THEN 1.420
    WHEN 10 THEN 1.500
  END
WHERE `season_id` = 1
  AND `dungeon_id` = 1001
  AND `tier` BETWEEN 1 AND 10;

UPDATE `dl_endless_scaling`
SET
  `health_multiplier` = CASE `tier`
    WHEN 11 THEN 1.850
    WHEN 12 THEN 1.990
    WHEN 13 THEN 2.140
    WHEN 14 THEN 2.300
    WHEN 15 THEN 2.480
  END,
  `damage_multiplier` = CASE `tier`
    WHEN 11 THEN 1.585
    WHEN 12 THEN 1.675
    WHEN 13 THEN 1.770
    WHEN 14 THEN 1.870
    WHEN 15 THEN 1.975
  END
WHERE `season_id` = 1
  AND `dungeon_id` = 1001
  AND `tier` BETWEEN 11 AND 15;
