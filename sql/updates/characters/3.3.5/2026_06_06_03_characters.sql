-- Give existing characters the new fresh-start bag package in empty bag slots.

SET @PSX_STARTER_BAG := 914001;

DROP TEMPORARY TABLE IF EXISTS `psx_missing_starter_bags`;
CREATE TEMPORARY TABLE `psx_missing_starter_bags` (
  `row_id` INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
  `guid` INT UNSIGNED NOT NULL,
  `slot` TINYINT UNSIGNED NOT NULL,
  UNIQUE KEY `uk_psx_missing_starter_bags_char_slot` (`guid`, `slot`)
) ENGINE=MEMORY;

INSERT INTO `psx_missing_starter_bags` (`guid`, `slot`)
SELECT `c`.`guid`, `slots`.`slot`
  FROM `characters` `c`
  JOIN (
    SELECT 19 AS `slot`
    UNION ALL SELECT 20
    UNION ALL SELECT 21
    UNION ALL SELECT 22
  ) `slots`
  LEFT JOIN `character_inventory` `ci`
    ON `ci`.`guid` = `c`.`guid`
   AND `ci`.`bag` = 0
   AND `ci`.`slot` = `slots`.`slot`
 WHERE `ci`.`item` IS NULL;

SET @PSX_ITEM_GUID_BASE := (SELECT COALESCE(MAX(`guid`), 0) FROM `item_instance`);

INSERT INTO `item_instance`
(`guid`, `itemEntry`, `owner_guid`, `creatorGuid`, `giftCreatorGuid`, `count`, `duration`, `charges`, `flags`,
 `enchantments`, `randomPropertyId`, `durability`, `playedTime`, `text`)
SELECT @PSX_ITEM_GUID_BASE + `row_id`,
       @PSX_STARTER_BAG,
       `guid`,
       0,
       0,
       1,
       0,
       '0 0 0 0 0 ',
       1,
       '0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 ',
       0,
       0,
       0,
       ''
  FROM `psx_missing_starter_bags`;

INSERT INTO `character_inventory` (`guid`, `bag`, `slot`, `item`)
SELECT `guid`, 0, `slot`, @PSX_ITEM_GUID_BASE + `row_id`
  FROM `psx_missing_starter_bags`;

DROP TEMPORARY TABLE IF EXISTS `psx_missing_starter_bags`;
