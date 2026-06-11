DELETE FROM `item_template` WHERE `entry` BETWEEN 911001 AND 911010;

INSERT INTO `item_template`
(`entry`, `class`, `subclass`, `SoundOverrideSubclass`, `name`, `displayid`, `Quality`, `Flags`, `FlagsExtra`, `BuyCount`, `BuyPrice`, `SellPrice`, `InventoryType`, `AllowableClass`, `AllowableRace`, `ItemLevel`, `RequiredLevel`, `maxcount`, `stackable`, `bonding`, `description`, `Material`, `sheath`, `ScriptName`, `VerifiedBuild`)
VALUES
(13642, 15, 0, -1, 'Ragefire Capstone I', 9632, 3, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone I.', 1, 0, '', NULL),
(13643, 15, 0, -1, 'Ragefire Capstone II', 9632, 3, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone II.', 1, 0, '', NULL),
(13644, 15, 0, -1, 'Ragefire Capstone III', 9632, 3, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone III.', 1, 0, '', NULL),
(13645, 15, 0, -1, 'Ragefire Capstone IV', 9632, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone IV.', 1, 0, '', NULL),
(13646, 15, 0, -1, 'Ragefire Capstone V', 9632, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone V.', 1, 0, '', NULL),
(13647, 15, 0, -1, 'Ragefire Capstone VI', 9632, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone VI.', 1, 0, '', NULL),
(13648, 15, 0, -1, 'Ragefire Capstone VII', 9632, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone VII.', 1, 0, '', NULL),
(13649, 15, 0, -1, 'Ragefire Capstone VIII', 9632, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone VIII.', 1, 0, '', NULL),
(13650, 15, 0, -1, 'Ragefire Capstone IX', 9632, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone IX.', 1, 0, '', NULL),
(13651, 15, 0, -1, 'Ragefire Capstone X', 9632, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower Ragefire Chasm to Capstone X.', 1, 0, '', NULL)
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
  `bonding` = VALUES(`bonding`),
  `description` = VALUES(`description`),
  `Material` = VALUES(`Material`),
  `sheath` = VALUES(`sheath`),
  `ScriptName` = VALUES(`ScriptName`),
  `VerifiedBuild` = VALUES(`VerifiedBuild`);

UPDATE `dl_capstones`
SET `item_entry` = 13642 + (`tier` - 1)
WHERE `season_id` = 1
  AND `dungeon_id` = 1001
  AND `tier` BETWEEN 1 AND 10;
