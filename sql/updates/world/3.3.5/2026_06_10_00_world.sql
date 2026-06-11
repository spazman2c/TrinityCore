-- RFC level-0 tuning and lieutenant presentation follow-up.

-- Core RFC trash was landing a little too high for first clears; lower the
-- level-0 baseline by roughly 20% before capstone multipliers.
UPDATE `creature_template`
SET `HealthModifier` = CASE `entry`
  WHEN 11318 THEN 2.832 -- Cindermaw Core Hound, was 3.540
  WHEN 11319 THEN 3.440 -- Ashwake Firelord, was 4.300
  WHEN 11320 THEN 2.752 -- Coreburrow Slagspawn, was 3.440
  WHEN 11321 THEN 2.936 -- Living Flame Imp, was 3.670
  WHEN 11322 THEN 3.344 -- Ashenblade Flamewaker, was 4.180
  WHEN 11323 THEN 3.280 -- Obsidian Flameguard, was 4.100
  WHEN 11324 THEN 4.496 -- Ashenblade Hierophant, was 5.620
  WHEN 43313 THEN 2.936 -- Living Flame Imp custom RFC entry, mirrors 11321
  ELSE `HealthModifier`
END,
    `VerifiedBuild` = 12340
WHERE `entry` IN (11318, 11319, 11320, 11321, 11322, 11323, 11324, 43313);

-- Move the RFC keystone orb to the player's right so it no longer overlaps
-- the entry/staging spot.
UPDATE `dl_dungeon_placements`
SET `position_x` = 0.650000,
    `position_y` = -13.900000,
    `position_z` = -18.181616,
    `orientation` = 4.728135,
    `notes` = 'Active RFC keystone object, offset to the player right of the staging point.'
WHERE `dungeon_id` = 1001
  AND `placement_role` = 'keystone';

UPDATE `gameobject`
SET `position_x` = 0.650000,
    `position_y` = -13.900000,
    `position_z` = -18.181616,
    `orientation` = 4.728135,
    `VerifiedBuild` = 12340
WHERE `guid` = 2134532
  AND `id` = 244606
  AND `map` = 389;

-- Obsidian Wardbreaker: current scale is 0.44; increase by 30%.
UPDATE `creature_template`
SET `scale` = 0.572,
    `VerifiedBuild` = 12340
WHERE `entry` = 43310;

-- Cinderlash Firelord lieutenant: a modest size and HP bump.
UPDATE `creature_template`
SET `scale` = 0.480,
    `HealthModifier` = 11.550,
    `VerifiedBuild` = 12340
WHERE `entry` = 43311;
