-- Private Server X: expand Cinderforge TBC weapons into a clean +1 through +10 progression.
-- The older 936001-936062 review items are kept for compatibility, but the real
-- weapon ladder uses 945001-954062 so it no longer overlaps the off-piece rank range.

SET @PSX_WEAPON_VENDOR := 920302;

DROP TEMPORARY TABLE IF EXISTS `psx_weapon_ranks`;
CREATE TEMPORARY TABLE `psx_weapon_ranks` (
  `rank` TINYINT UNSIGNED NOT NULL PRIMARY KEY,
  `multiplier` DECIMAL(6,3) NOT NULL
);

INSERT INTO `psx_weapon_ranks` (`rank`, `multiplier`) VALUES
(1, 1.000),
(2, 1.120),
(3, 1.240),
(4, 1.360),
(5, 1.480),
(6, 1.600),
(7, 1.720),
(8, 1.840),
(9, 1.960),
(10, 2.080);

DELETE FROM `item_template` WHERE `entry` BETWEEN 945001 AND 954099;
DELETE FROM `psx_capstone1_weapon_gear` WHERE `item_entry` BETWEEN 945001 AND 954099;

DROP TEMPORARY TABLE IF EXISTS `psx_ranked_weapon_items`;
CREATE TEMPORARY TABLE `psx_ranked_weapon_items` LIKE `item_template`;
ALTER TABLE `psx_ranked_weapon_items` DROP PRIMARY KEY;
ALTER TABLE `psx_ranked_weapon_items`
  ADD COLUMN `new_entry` INT UNSIGNED NOT NULL DEFAULT 0,
  ADD COLUMN `weapon_rank` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  ADD COLUMN `rank_multiplier` DECIMAL(6,3) NOT NULL DEFAULT 1.000;

INSERT INTO `psx_ranked_weapon_items`
SELECT `base`.*,
       945000 + ((`rank`.`rank` - 1) * 1000) + (`base`.`entry` - 936000) AS `new_entry`,
       `rank`.`rank`,
       `rank`.`multiplier`
  FROM `item_template` `base`
  JOIN `psx_capstone1_weapon_gear` `weapon` ON `weapon`.`item_entry` = `base`.`entry`
  JOIN `psx_weapon_ranks` `rank`
 WHERE `base`.`entry` BETWEEN 936001 AND 936062
   AND `weapon`.`capstone_tier` = 1;

UPDATE `psx_ranked_weapon_items` `item`
JOIN `psx_capstone1_weapon_gear` `weapon` ON `weapon`.`item_entry` = 936000 + (`item`.`new_entry` % 1000)
   SET `item`.`entry` = `item`.`new_entry`,
       `item`.`Quality` = 4,
       `item`.`ItemLevel` = 65 + `item`.`weapon_rank`,
       `item`.`RequiredLevel` = 60,
       `item`.`AllowableClass` = -1,
       `item`.`AllowableRace` = -1,
       `item`.`dmg_min1` = IF(`item`.`dmg_min1` > 0, ROUND(`item`.`dmg_min1` * `item`.`rank_multiplier`, 2), 0),
       `item`.`dmg_max1` = IF(`item`.`dmg_max1` > 0, ROUND(`item`.`dmg_max1` * `item`.`rank_multiplier`, 2), 0),
       `item`.`stat_value1` = IF(`item`.`stat_type1` <> 0, GREATEST(1, ROUND(`item`.`stat_value1` * `item`.`rank_multiplier`)), 0),
       `item`.`stat_value2` = IF(`item`.`stat_type2` <> 0, GREATEST(1, ROUND(`item`.`stat_value2` * `item`.`rank_multiplier`)), 0),
       `item`.`stat_value3` = IF(`item`.`stat_type3` <> 0, GREATEST(1, ROUND(`item`.`stat_value3` * `item`.`rank_multiplier`)), 0),
       `item`.`stat_value4` = IF(`item`.`stat_type4` <> 0, GREATEST(1, ROUND(`item`.`stat_value4` * `item`.`rank_multiplier`)), 0),
       `item`.`description` = CONCAT(
          'Cinderforge +', `item`.`weapon_rank`, ' - ',
          `weapon`.`class_name`, ' ', REPLACE(`weapon`.`spec_key`, '_', ' '),
          '. Capstone ', `item`.`weapon_rank`, ' TBC weapon.'
       ),
       `item`.`VerifiedBuild` = 12340;

ALTER TABLE `psx_ranked_weapon_items`
  DROP COLUMN `new_entry`,
  DROP COLUMN `weapon_rank`,
  DROP COLUMN `rank_multiplier`;
ALTER TABLE `psx_ranked_weapon_items` ADD PRIMARY KEY (`entry`);

INSERT INTO `item_template`
SELECT * FROM `psx_ranked_weapon_items`;

INSERT INTO `psx_capstone1_weapon_gear`
(`item_entry`, `source_entry`, `capstone_tier`, `class_id`, `class_name`, `spec_key`, `profile`, `variant`, `name`, `tooltip`)
SELECT
  945000 + ((`rank`.`rank` - 1) * 1000) + (`base`.`item_entry` - 936000),
  `base`.`source_entry`,
  `rank`.`rank`,
  `base`.`class_id`,
  `base`.`class_name`,
  `base`.`spec_key`,
  `base`.`profile`,
  `base`.`variant`,
  `base`.`name`,
  CONCAT(
    'Cinderforge +', `rank`.`rank`, ' - ',
    `base`.`class_name`, ' ', REPLACE(`base`.`spec_key`, '_', ' '),
    '. Capstone ', `rank`.`rank`, ' TBC weapon.'
  )
FROM `psx_capstone1_weapon_gear` `base`
JOIN `psx_weapon_ranks` `rank`
WHERE `base`.`item_entry` BETWEEN 936001 AND 936062
  AND `base`.`capstone_tier` = 1;

UPDATE `psx_capstone1_weapon_gear`
   SET `tooltip` = CONCAT('Cinderforge +1 - ', `class_name`, ' ', REPLACE(`spec_key`, '_', ' '), '. Capstone 1 TBC weapon.')
 WHERE `item_entry` BETWEEN 936001 AND 936062
   AND `capstone_tier` = 1;

UPDATE `item_template` `item`
JOIN `psx_capstone1_weapon_gear` `weapon` ON `weapon`.`item_entry` = `item`.`entry`
   SET `item`.`description` = `weapon`.`tooltip`,
       `item`.`Quality` = 4,
       `item`.`AllowableClass` = -1,
       `item`.`VerifiedBuild` = 12340
 WHERE `item`.`entry` BETWEEN 936001 AND 936062;

DELETE FROM `npc_vendor` WHERE `entry` = @PSX_WEAPON_VENDOR;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 23 AND `SourceGroup` = @PSX_WEAPON_VENDOR;

INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`, `VerifiedBuild`)
SELECT
  @PSX_WEAPON_VENDOR,
  ROW_NUMBER() OVER (ORDER BY `capstone_tier`, `class_id`, `spec_key`, `variant`) AS `slot`,
  `item_entry`,
  0,
  0,
  0,
  12340
FROM `psx_capstone1_weapon_gear`
WHERE `item_entry` BETWEEN 945001 AND 954099;

INSERT INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
 `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`,
 `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT
  23,
  @PSX_WEAPON_VENDOR,
  `item_entry`,
  0,
  0,
  50,
  0,
  1,
  0,
  0,
  '',
  0,
  0,
  0,
  '',
  CONCAT('GM-only Cinderforge weapon item ', `item_entry`)
FROM `psx_capstone1_weapon_gear`
WHERE `item_entry` BETWEEN 945001 AND 954099;

DROP TEMPORARY TABLE IF EXISTS `psx_ranked_weapon_items`;
DROP TEMPORARY TABLE IF EXISTS `psx_weapon_ranks`;
