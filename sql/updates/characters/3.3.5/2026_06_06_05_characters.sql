-- Equip existing characters with their class starter set while preserving starter bags.

DROP TEMPORARY TABLE IF EXISTS `psx_starter_gear_map`;
CREATE TEMPORARY TABLE `psx_starter_gear_map` (
  `class_id` TINYINT UNSIGNED NOT NULL,
  `item_entry` INT UNSIGNED NOT NULL,
  `equip_slot` TINYINT UNSIGNED NOT NULL,
  PRIMARY KEY (`class_id`, `equip_slot`)
) ENGINE=MEMORY;

INSERT INTO `psx_starter_gear_map` (`class_id`, `item_entry`, `equip_slot`) VALUES
(8, 914101, 0),
(8, 914102, 2),
(8, 914103, 5),
(8, 914104, 6),
(8, 914105, 7),
(8, 914106, 8),
(8, 914107, 9),
(8, 914108, 4),
(5, 914111, 0),
(5, 914112, 2),
(5, 914113, 5),
(5, 914114, 6),
(5, 914115, 7),
(5, 914116, 8),
(5, 914117, 9),
(5, 914118, 4),
(9, 914121, 0),
(9, 914122, 2),
(9, 914123, 5),
(9, 914124, 6),
(9, 914125, 7),
(9, 914126, 8),
(9, 914127, 9),
(9, 914128, 4),
(4, 914131, 0),
(4, 914132, 2),
(4, 914133, 4),
(4, 914134, 5),
(4, 914135, 6),
(4, 914136, 7),
(4, 914137, 8),
(4, 914138, 9),
(11, 914141, 0),
(11, 914142, 2),
(11, 914143, 5),
(11, 914144, 6),
(11, 914145, 7),
(11, 914146, 8),
(11, 914147, 9),
(11, 914148, 4),
(3, 914151, 0),
(3, 914152, 2),
(3, 914153, 4),
(3, 914154, 5),
(3, 914155, 6),
(3, 914156, 7),
(3, 914157, 8),
(3, 914158, 9),
(7, 914161, 0),
(7, 914162, 2),
(7, 914163, 5),
(7, 914164, 6),
(7, 914165, 7),
(7, 914166, 8),
(7, 914167, 9),
(7, 914168, 4),
(2, 914171, 0),
(2, 914172, 2),
(2, 914173, 4),
(2, 914174, 5),
(2, 914175, 6),
(2, 914176, 7),
(2, 914177, 8),
(2, 914178, 9),
(1, 914181, 0),
(1, 914182, 2),
(1, 914183, 4),
(1, 914184, 5),
(1, 914185, 6),
(1, 914186, 7),
(1, 914187, 8),
(1, 914188, 9),
(6, 914191, 0),
(6, 914192, 2),
(6, 914193, 4),
(6, 914194, 5),
(6, 914195, 6),
(6, 914196, 7),
(6, 914197, 8),
(6, 914198, 9);

DROP TEMPORARY TABLE IF EXISTS `psx_remove_non_bag_inventory`;
CREATE TEMPORARY TABLE `psx_remove_non_bag_inventory` (`item` INT UNSIGNED NOT NULL PRIMARY KEY) ENGINE=MEMORY;

INSERT INTO `psx_remove_non_bag_inventory` (`item`)
SELECT `ci`.`item`
  FROM `character_inventory` `ci`
  LEFT JOIN `item_instance` `ii` ON `ii`.`guid` = `ci`.`item`
 WHERE NOT (`ci`.`bag` = 0 AND `ci`.`slot` BETWEEN 19 AND 22 AND `ii`.`itemEntry` = 914001);

DELETE `ci`
  FROM `character_inventory` `ci`
  JOIN `psx_remove_non_bag_inventory` `wipe` ON `wipe`.`item` = `ci`.`item`;

DELETE `ii`
  FROM `item_instance` `ii`
  JOIN `psx_remove_non_bag_inventory` `wipe` ON `wipe`.`item` = `ii`.`guid`;

DROP TEMPORARY TABLE IF EXISTS `psx_character_starter_gear_plan`;
CREATE TEMPORARY TABLE `psx_character_starter_gear_plan` (
  `row_id` INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
  `character_guid` INT UNSIGNED NOT NULL,
  `item_entry` INT UNSIGNED NOT NULL,
  `equip_slot` TINYINT UNSIGNED NOT NULL,
  UNIQUE KEY `uk_psx_character_starter_gear_plan_char_slot` (`character_guid`, `equip_slot`)
) ENGINE=MEMORY;

INSERT INTO `psx_character_starter_gear_plan` (`character_guid`, `item_entry`, `equip_slot`)
SELECT `c`.`guid`, `gear`.`item_entry`, `gear`.`equip_slot`
  FROM `characters` `c`
  JOIN `psx_starter_gear_map` `gear` ON `gear`.`class_id` = `c`.`class`;

SET @PSX_ITEM_GUID_BASE := (SELECT COALESCE(MAX(`guid`), 0) FROM `item_instance`);

INSERT INTO `item_instance`
(`guid`, `itemEntry`, `owner_guid`, `creatorGuid`, `giftCreatorGuid`, `count`, `duration`, `charges`, `flags`,
 `enchantments`, `randomPropertyId`, `durability`, `playedTime`, `text`)
SELECT @PSX_ITEM_GUID_BASE + `row_id`,
       `item_entry`,
       `character_guid`,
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
  FROM `psx_character_starter_gear_plan`;

INSERT INTO `character_inventory` (`guid`, `bag`, `slot`, `item`)
SELECT `character_guid`, 0, `equip_slot`, @PSX_ITEM_GUID_BASE + `row_id`
  FROM `psx_character_starter_gear_plan`;

DROP TEMPORARY TABLE IF EXISTS `psx_character_starter_gear_plan`;
DROP TEMPORARY TABLE IF EXISTS `psx_remove_non_bag_inventory`;
DROP TEMPORARY TABLE IF EXISTS `psx_starter_gear_map`;
