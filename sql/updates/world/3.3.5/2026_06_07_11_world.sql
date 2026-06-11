-- Private Server X: keep Cinderforged as the tooltip rank label, not the item name.

DROP TEMPORARY TABLE IF EXISTS `psx_t1_offpiece_rename`;
CREATE TEMPORARY TABLE `psx_t1_offpiece_rename` (
  `item_entry` INT UNSIGNED NOT NULL,
  `name` VARCHAR(128) NOT NULL,
  PRIMARY KEY (`item_entry`)
);

INSERT INTO `psx_t1_offpiece_rename` (`item_entry`, `name`) VALUES
(935001, 'Ashen Vanguard Choker'),
(935002, 'Razorflame Pendant'),
(935003, 'Basalt Bulwark Gorget'),
(935004, 'Lifebinder Emberchain'),
(935005, 'Pyrelight Amulet'),
(935006, 'Hourglass Collar'),
(935011, 'Bloodslag Band'),
(935012, 'Quarrymark Signet'),
(935013, 'Wardstone Seal'),
(935014, 'Dawnmender Circle'),
(935015, 'Starcoal Loop'),
(935016, 'Wildspark Band'),
(935017, 'Fangtrail Signet'),
(935018, 'Ragefire Seal'),
(935021, 'Skull of the First Bruiser'),
(935022, 'Contained Spellcore'),
(935023, 'Renewal Stone of the Chasm'),
(935024, 'Ironheart of Ragefire'),
(935025, 'Runestone of Broken Gates'),
(935026, 'Evercool Cinderflake'),
(935027, 'Defender''s Basalt Code'),
(935028, 'Talisman of Hot Blood');

UPDATE `item_template` `item`
JOIN `psx_t1_offpiece_rename` `rename` ON `rename`.`item_entry` = `item`.`entry`
   SET `item`.`name` = `rename`.`name`,
       `item`.`description` = '';

UPDATE `psx_tier1_offpiece_gear` `gear`
JOIN `psx_t1_offpiece_rename` `rename` ON `rename`.`item_entry` = `gear`.`item_entry`
   SET `gear`.`name` = `rename`.`name`;

DROP TEMPORARY TABLE IF EXISTS `psx_t1_offpiece_rename`;
