-- Keep Season 2 Deadmines staged without exposing it through public Season 1 runtime paths.
-- Definitions remain in place for development and explicit smoke testing.

UPDATE `dl_dungeons`
SET `enabled` = 0,
    `notes` = 'Season 2 staged/dev-test dungeon. Disabled for public Season 1 access until the Season 2 launch gate is opened.'
WHERE `season_id` = 2
  AND `dungeon_id` = 2002
  AND `map_id` = 36;

UPDATE `dl_dungeon_placements`
SET `enabled` = 0,
    `notes` = CASE `placement_role`
      WHEN 'staging' THEN 'Season 2 Deadmines staging retained for dev testing; disabled for public Season 1 access.'
      WHEN 'gate' THEN 'Season 2 Deadmines gate retained for dev testing; disabled for public Season 1 access.'
      WHEN 'keystone' THEN 'Season 2 Deadmines keystone retained for dev testing; disabled for public Season 1 access.'
      WHEN 'cache' THEN 'Season 2 Deadmines cache fallback retained for dev testing; disabled for public Season 1 access.'
      ELSE `notes`
    END
WHERE `dungeon_id` = 2002;

DELETE FROM `gameobject`
WHERE `guid` IN (2134910, 2134911)
  AND `id` IN (244608, 244606)
  AND `map` = 36;

UPDATE `dl_capstones`
SET `enabled` = 0
WHERE `season_id` = 2
  AND `dungeon_id` = 2002
  AND `item_entry` BETWEEN 912101 AND 912110;

UPDATE `dl_dungeon_reward_tables`
SET `enabled` = 0,
    `notes` = 'Season 2 Deadmines rewards staged but disabled for public Season 1 access.'
WHERE `season_id` = 2
  AND `dungeon_id` = 2002;

UPDATE `dl_dungeon_leaderboard_config`
SET `rank_enabled` = 0,
    `visible` = 0,
    `notes` = 'Season 2 Deadmines leaderboard staged but hidden until Season 2 opens.'
WHERE `season_id` = 2
  AND `dungeon_id` = 2002;

UPDATE `item_template`
SET `maxcount` = 1,
    `stackable` = 1
WHERE `entry` BETWEEN 912101 AND 912110;
