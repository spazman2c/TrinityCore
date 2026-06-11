-- RFC core-run rules: no base timer/forces gate, no static firegate, no trash loot.

UPDATE `dl_dungeons`
SET `creature_kill_count_required` = 0
WHERE `dungeon_id` = 1001;

UPDATE `dl_capstones`
SET `creature_kill_count_required` = 120
WHERE `season_id` = 1
  AND `dungeon_id` = 1001
  AND `tier` BETWEEN 1 AND 10;

UPDATE `creature_template`
SET `lootid` = 0,
    `pickpocketloot` = 0,
    `skinloot` = 0,
    `mingold` = 0,
    `maxgold` = 0
WHERE `entry` IN (11318, 11319, 11320, 11321, 11322, 11323, 11324, 43310, 43311, 43312, 43313);

DELETE FROM `creature_loot_template`
WHERE `Entry` IN (11318, 11319, 11320, 11321, 11322, 11323, 11324, 43310, 43311, 43312, 43313);

DELETE FROM `pickpocketing_loot_template`
WHERE `Entry` IN (11318, 11319, 11320, 11321, 11322, 11323, 11324, 43310, 43311, 43312, 43313);

DELETE FROM `skinning_loot_template`
WHERE `Entry` IN (11318, 11319, 11320, 11321, 11322, 11323, 11324, 43310, 43311, 43312, 43313);

DELETE FROM `gameobject`
WHERE `guid` = 2134531
  AND `id` = 186859
  AND `map` = 389;
