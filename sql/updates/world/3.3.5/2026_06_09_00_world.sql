-- RFC tuning pass: enemy forces, presentation, lieutenants, and start gate spacing.

UPDATE `dl_dungeons`
SET `creature_kill_count_required` = 120
WHERE `dungeon_id` = 1001;

UPDATE `dl_capstones`
SET `creature_kill_count_required` = 120
WHERE `season_id` = 1
  AND `dungeon_id` = 1001
  AND `tier` BETWEEN 1 AND 10;

UPDATE `creature_template`
SET `scale` = 0.34,
    `speed_walk` = 0.85,
    `speed_run` = 1.0
WHERE `entry` = 11318;

UPDATE `creature`
SET `MovementType` = 0,
    `wander_distance` = 0
WHERE `map` = 389
  AND `id` = 11318;

UPDATE `creature_template`
SET `subname` = 'Molten Core Warden',
    `scale` = 1.0
WHERE `entry` = 11517;

UPDATE `creature_template`
SET `scale` = 1.0
WHERE `entry` = 11520;

UPDATE `creature_template`
SET `subname` = 'Molten Vanguard',
    `scale` = 0.44,
    `HealthModifier` = 12.5
WHERE `entry` = 43310;

UPDATE `creature_template`
SET `subname` = 'Lava Lieutenant',
    `HealthModifier` = 10.5
WHERE `entry` = 43311;

UPDATE `creature_template`
SET `subname` = 'Ember Riftbinder',
    `scale` = 0.66,
    `HealthModifier` = 10.5
WHERE `entry` = 43312;

UPDATE `dl_dungeon_placements`
SET `position_y` = -20.0,
    `notes` = 'Active RFC challenge fire gate collision, moved forward for staging room.'
WHERE `dungeon_id` = 1001
  AND `placement_role` = 'gate'
  AND `spawn_guid` = 2134531;

UPDATE `gameobject`
SET `position_y` = -20.0
WHERE `guid` = 2134531
  AND `id` = 186859
  AND `map` = 389;
