-- Retune RFC trash health baseline. Level 60 trash should start around 10-12k
-- before capstone multipliers; bosses remain at their existing 180-280k baseline.
UPDATE `creature_template`
SET `HealthModifier` = CASE `entry`
  WHEN 11318 THEN 3.540 -- Ragefire Trogg: ~10.8k
  WHEN 11319 THEN 4.300 -- Ragefire Shaman: ~10.5k
  WHEN 11320 THEN 3.440 -- Earthborer: ~10.5k
  WHEN 11321 THEN 3.670 -- Molten Elemental: ~11.2k
  WHEN 11322 THEN 4.180 -- Searing Blade Cultist: ~10.2k
  WHEN 11323 THEN 4.100 -- Searing Blade Enforcer: ~12.5k
  WHEN 11324 THEN 5.620 -- Searing Blade Warlock: ~12.0k
  ELSE `HealthModifier`
END
WHERE `entry` IN (11318, 11319, 11320, 11321, 11322, 11323, 11324);
