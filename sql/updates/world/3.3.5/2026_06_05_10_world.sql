-- Capstone keys are progression items, not stackable loot.
UPDATE `item_template`
SET
  `maxcount` = 1,
  `stackable` = 1,
  `bonding` = 1
WHERE `entry` IN (
  SELECT `item_entry`
  FROM `dl_capstones`
  WHERE `season_id` = 1
    AND `dungeon_id` = 1001
    AND `tier` BETWEEN 1 AND 10
);
