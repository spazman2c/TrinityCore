-- Fresh character starts: no starter gear, only four custom 20-slot bags.

SET @PSX_STARTER_BAG := 914001;

DROP TEMPORARY TABLE IF EXISTS `psx_old_starter_itemids`;
CREATE TEMPORARY TABLE `psx_old_starter_itemids` (
  `itemid` INT UNSIGNED NOT NULL PRIMARY KEY
) ENGINE=MEMORY;
INSERT INTO `psx_old_starter_itemids` (`itemid`)
SELECT DISTINCT `itemid`
  FROM `playercreateinfo_item`
 WHERE `amount` > 0
   AND `itemid` <> @PSX_STARTER_BAG;

DROP TEMPORARY TABLE IF EXISTS `psx_old_starter_item_guids`;
CREATE TEMPORARY TABLE `psx_old_starter_item_guids` (
  `guid` INT UNSIGNED NOT NULL PRIMARY KEY
) ENGINE=MEMORY;
INSERT INTO `psx_old_starter_item_guids` (`guid`)
SELECT DISTINCT `ii`.`guid`
  FROM `characters`.`item_instance` `ii`
  JOIN `characters`.`character_inventory` `ci` ON `ci`.`item` = `ii`.`guid`
  JOIN `psx_old_starter_itemids` `starter` ON `starter`.`itemid` = `ii`.`itemEntry`;

DELETE `ci`
  FROM `characters`.`character_inventory` `ci`
  JOIN `psx_old_starter_item_guids` `starter` ON `starter`.`guid` = `ci`.`item`;

DELETE `ii`
  FROM `characters`.`item_instance` `ii`
  JOIN `psx_old_starter_item_guids` `starter` ON `starter`.`guid` = `ii`.`guid`;

DELETE FROM `playercreateinfo_item`
 WHERE `amount` > 0
   AND `itemid` <> @PSX_STARTER_BAG;

INSERT INTO `item_template`
(`entry`, `class`, `subclass`, `SoundOverrideSubclass`, `name`, `displayid`, `Quality`, `Flags`, `FlagsExtra`,
 `BuyCount`, `BuyPrice`, `SellPrice`, `InventoryType`, `AllowableClass`, `AllowableRace`, `ItemLevel`, `RequiredLevel`,
 `maxcount`, `stackable`, `ContainerSlots`, `bonding`, `description`, `Material`, `BagFamily`, `sheath`, `ScriptName`, `VerifiedBuild`)
VALUES
(@PSX_STARTER_BAG, 1, 0, -1, 'Emberweave Field Pack', 39463, 3, 0, 0,
 1, 0, 0, 18, -1, -1, 1, 0,
 0, 1, 20, 1, 'A sturdy Private Server X field pack issued to fresh adventurers.', 8, 0, 0, '', 12340)
ON DUPLICATE KEY UPDATE
  `class` = VALUES(`class`),
  `subclass` = VALUES(`subclass`),
  `SoundOverrideSubclass` = VALUES(`SoundOverrideSubclass`),
  `name` = VALUES(`name`),
  `displayid` = VALUES(`displayid`),
  `Quality` = VALUES(`Quality`),
  `Flags` = VALUES(`Flags`),
  `FlagsExtra` = VALUES(`FlagsExtra`),
  `BuyCount` = VALUES(`BuyCount`),
  `BuyPrice` = VALUES(`BuyPrice`),
  `SellPrice` = VALUES(`SellPrice`),
  `InventoryType` = VALUES(`InventoryType`),
  `AllowableClass` = VALUES(`AllowableClass`),
  `AllowableRace` = VALUES(`AllowableRace`),
  `ItemLevel` = VALUES(`ItemLevel`),
  `RequiredLevel` = VALUES(`RequiredLevel`),
  `maxcount` = VALUES(`maxcount`),
  `stackable` = VALUES(`stackable`),
  `ContainerSlots` = VALUES(`ContainerSlots`),
  `bonding` = VALUES(`bonding`),
  `description` = VALUES(`description`),
  `Material` = VALUES(`Material`),
  `BagFamily` = VALUES(`BagFamily`),
  `sheath` = VALUES(`sheath`),
  `ScriptName` = VALUES(`ScriptName`),
  `VerifiedBuild` = VALUES(`VerifiedBuild`);

INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`)
VALUES (0, 0, @PSX_STARTER_BAG, 4)
ON DUPLICATE KEY UPDATE
  `amount` = VALUES(`amount`);

UPDATE `npc_text`
   SET `text0_0` = REPLACE(`text0_0`, 'trained class spells and starter raid gear', 'trained class spells, empty equipment slots, and starter bags')
 WHERE `ID` = 910001;

UPDATE `npc_text`
   SET `text0_0` = REPLACE(`text0_0`, 'Make sure your class kit is equipped and your spells are trained.', 'Choose a role, use the loadout tools when you are ready to gear, and make sure your spells are trained.')
 WHERE `ID` = 910006;

DROP TEMPORARY TABLE IF EXISTS `psx_old_starter_item_guids`;
DROP TEMPORARY TABLE IF EXISTS `psx_old_starter_itemids`;
