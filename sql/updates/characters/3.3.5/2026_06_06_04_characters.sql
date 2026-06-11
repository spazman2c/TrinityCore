-- Existing character fresh wipe: leave only the issued starter bags.

SET @PSX_STARTER_BAG := 914001;

DROP TEMPORARY TABLE IF EXISTS `psx_keep_fresh_start_items`;
CREATE TEMPORARY TABLE `psx_keep_fresh_start_items` (
  `item` INT UNSIGNED NOT NULL PRIMARY KEY
) ENGINE=MEMORY;

INSERT INTO `psx_keep_fresh_start_items` (`item`)
SELECT `ci`.`item`
  FROM `character_inventory` `ci`
  JOIN `item_instance` `ii` ON `ii`.`guid` = `ci`.`item`
 WHERE `ci`.`bag` = 0
   AND `ci`.`slot` BETWEEN 19 AND 22
   AND `ii`.`itemEntry` = @PSX_STARTER_BAG;

DROP TEMPORARY TABLE IF EXISTS `psx_remove_fresh_start_items`;
CREATE TEMPORARY TABLE `psx_remove_fresh_start_items` (
  `item` INT UNSIGNED NOT NULL PRIMARY KEY
) ENGINE=MEMORY;

INSERT INTO `psx_remove_fresh_start_items` (`item`)
SELECT `ci`.`item`
  FROM `character_inventory` `ci`
  LEFT JOIN `psx_keep_fresh_start_items` `keep` ON `keep`.`item` = `ci`.`item`
 WHERE `keep`.`item` IS NULL;

DELETE `ci`
  FROM `character_inventory` `ci`
  JOIN `psx_remove_fresh_start_items` `wipe` ON `wipe`.`item` = `ci`.`item`;

DELETE `ii`
  FROM `item_instance` `ii`
  JOIN `psx_remove_fresh_start_items` `wipe` ON `wipe`.`item` = `ii`.`guid`;

DROP TEMPORARY TABLE IF EXISTS `psx_remove_fresh_start_items`;
DROP TEMPORARY TABLE IF EXISTS `psx_keep_fresh_start_items`;
