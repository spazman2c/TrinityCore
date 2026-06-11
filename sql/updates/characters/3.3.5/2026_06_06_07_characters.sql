-- Normalize existing Death Knight starter kits after disabling native DBC outfits.

DROP TEMPORARY TABLE IF EXISTS `psx_dk_native_starter_items`;
CREATE TEMPORARY TABLE `psx_dk_native_starter_items` (`item_entry` INT UNSIGNED NOT NULL PRIMARY KEY) ENGINE=MEMORY;

INSERT INTO `psx_dk_native_starter_items` (`item_entry`) VALUES
(34648),(34649),(34650),(34651),(34652),(34653),(34655),(34656),(34657),(34658),(34659),
(38145),(38147),(41751);

DROP TEMPORARY TABLE IF EXISTS `psx_dk_native_inventory`;
CREATE TEMPORARY TABLE `psx_dk_native_inventory` AS
SELECT `ci`.`item`
  FROM `characters` `c`
  JOIN `character_inventory` `ci` ON `ci`.`guid` = `c`.`guid`
  JOIN `item_instance` `ii` ON `ii`.`guid` = `ci`.`item`
  JOIN `psx_dk_native_starter_items` `native` ON `native`.`item_entry` = `ii`.`itemEntry`
 WHERE `c`.`class` = 6;

DELETE `ci`
  FROM `character_inventory` `ci`
  JOIN `psx_dk_native_inventory` `native` ON `native`.`item` = `ci`.`item`;

DELETE `ii`
  FROM `item_instance` `ii`
  JOIN `psx_dk_native_inventory` `native` ON `native`.`item` = `ii`.`guid`;

DROP TEMPORARY TABLE IF EXISTS `psx_dk_bag_plan`;
CREATE TEMPORARY TABLE `psx_dk_bag_plan` AS
SELECT `c`.`guid` AS `character_guid`,
       `ci`.`item`,
       ROW_NUMBER() OVER (PARTITION BY `c`.`guid` ORDER BY `ci`.`slot`, `ci`.`item`) - 1 AS `bag_index`
  FROM `characters` `c`
  JOIN `character_inventory` `ci` ON `ci`.`guid` = `c`.`guid`
  JOIN `item_instance` `ii` ON `ii`.`guid` = `ci`.`item`
 WHERE `c`.`class` = 6
   AND `ii`.`itemEntry` = 914001;

UPDATE `character_inventory` `ci`
  JOIN `psx_dk_bag_plan` `bag` ON `bag`.`item` = `ci`.`item`
   SET `ci`.`bag` = 0,
       `ci`.`slot` = 19 + `bag`.`bag_index`
 WHERE `bag`.`bag_index` < 4;

DROP TEMPORARY TABLE IF EXISTS `psx_dk_base_gear_slots`;
CREATE TEMPORARY TABLE `psx_dk_base_gear_slots` (
  `item_entry` INT UNSIGNED NOT NULL PRIMARY KEY,
  `equip_slot` TINYINT UNSIGNED NOT NULL
) ENGINE=MEMORY;

INSERT INTO `psx_dk_base_gear_slots` (`item_entry`, `equip_slot`) VALUES
(914191, 0),
(914192, 2),
(914193, 4),
(914194, 5),
(914195, 6),
(914196, 7),
(914197, 8),
(914198, 9);

UPDATE `character_inventory` `ci`
  JOIN `characters` `c` ON `c`.`guid` = `ci`.`guid`
  JOIN `item_instance` `ii` ON `ii`.`guid` = `ci`.`item`
  JOIN `psx_dk_base_gear_slots` `gear` ON `gear`.`item_entry` = `ii`.`itemEntry`
   SET `ci`.`bag` = 0,
       `ci`.`slot` = `gear`.`equip_slot`
 WHERE `c`.`class` = 6;

DROP TEMPORARY TABLE IF EXISTS `psx_dk_existing_extra_inventory`;
CREATE TEMPORARY TABLE `psx_dk_existing_extra_inventory` AS
SELECT `ci`.`item`
  FROM `characters` `c`
  JOIN `character_inventory` `ci` ON `ci`.`guid` = `c`.`guid`
  JOIN `item_instance` `ii` ON `ii`.`guid` = `ci`.`item`
 WHERE `c`.`class` = 6
   AND `ii`.`itemEntry` BETWEEN 914300 AND 914999;

DELETE `ci`
  FROM `character_inventory` `ci`
  JOIN `psx_dk_existing_extra_inventory` `extra` ON `extra`.`item` = `ci`.`item`;

DELETE `ii`
  FROM `item_instance` `ii`
  JOIN `psx_dk_existing_extra_inventory` `extra` ON `extra`.`item` = `ii`.`guid`;

DROP TEMPORARY TABLE IF EXISTS `psx_dk_extra_items`;
CREATE TEMPORARY TABLE `psx_dk_extra_items` (`item_entry` INT UNSIGNED NOT NULL PRIMARY KEY) ENGINE=MEMORY;

INSERT INTO `psx_dk_extra_items` (`item_entry`) VALUES
(914340),(914341),(914342),(914343),(914344),(914345),(914346),(914347),
(914350),(914351),(914352),(914353),(914354),(914355),(914356),(914357),
(914597),(914598),(914599),(914600),(914601),(914602),(914603),(914604),
(914606),(914607),(914608),(914609),(914610),(914611),(914612);

DROP TEMPORARY TABLE IF EXISTS `psx_dk_bags`;
CREATE TEMPORARY TABLE `psx_dk_bags` AS
SELECT `c`.`guid` AS `character_guid`,
       `ci`.`item` AS `bag_guid`,
       ROW_NUMBER() OVER (PARTITION BY `c`.`guid` ORDER BY `ci`.`slot`) - 1 AS `bag_index`
  FROM `characters` `c`
  JOIN `character_inventory` `ci` ON `ci`.`guid` = `c`.`guid`
  JOIN `item_instance` `ii` ON `ii`.`guid` = `ci`.`item`
 WHERE `c`.`class` = 6
   AND `ci`.`bag` = 0
   AND `ci`.`slot` BETWEEN 19 AND 22
   AND `ii`.`itemEntry` = 914001;

DROP TEMPORARY TABLE IF EXISTS `psx_dk_extra_plan`;
CREATE TEMPORARY TABLE `psx_dk_extra_plan` AS
SELECT ROW_NUMBER() OVER (ORDER BY `c`.`guid`, `extra`.`item_entry`) AS `row_id`,
       `c`.`guid` AS `character_guid`,
       `extra`.`item_entry`,
       ROW_NUMBER() OVER (PARTITION BY `c`.`guid` ORDER BY `extra`.`item_entry`) - 1 AS `item_index`
  FROM `characters` `c`
  JOIN `psx_dk_extra_items` `extra` ON TRUE
 WHERE `c`.`class` = 6;

SET @PSX_DK_ITEM_GUID_BASE := (SELECT COALESCE(MAX(`guid`), 0) FROM `item_instance`);

INSERT INTO `item_instance`
(`guid`, `itemEntry`, `owner_guid`, `creatorGuid`, `giftCreatorGuid`, `count`, `duration`, `charges`, `flags`,
 `enchantments`, `randomPropertyId`, `durability`, `playedTime`, `text`)
SELECT @PSX_DK_ITEM_GUID_BASE + `row_id`,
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
  FROM `psx_dk_extra_plan`
 WHERE `item_index` < 80;

INSERT INTO `character_inventory` (`guid`, `bag`, `slot`, `item`)
SELECT `plan`.`character_guid`,
       `bags`.`bag_guid`,
       MOD(`plan`.`item_index`, 20),
       @PSX_DK_ITEM_GUID_BASE + `plan`.`row_id`
  FROM `psx_dk_extra_plan` `plan`
  JOIN `psx_dk_bags` `bags`
    ON `bags`.`character_guid` = `plan`.`character_guid`
   AND `bags`.`bag_index` = FLOOR(`plan`.`item_index` / 20)
 WHERE `plan`.`item_index` < 80;

DROP TEMPORARY TABLE IF EXISTS `psx_dk_extra_plan`;
DROP TEMPORARY TABLE IF EXISTS `psx_dk_bags`;
DROP TEMPORARY TABLE IF EXISTS `psx_dk_extra_items`;
DROP TEMPORARY TABLE IF EXISTS `psx_dk_existing_extra_inventory`;
DROP TEMPORARY TABLE IF EXISTS `psx_dk_base_gear_slots`;
DROP TEMPORARY TABLE IF EXISTS `psx_dk_bag_plan`;
DROP TEMPORARY TABLE IF EXISTS `psx_dk_native_inventory`;
DROP TEMPORARY TABLE IF EXISTS `psx_dk_native_starter_items`;
