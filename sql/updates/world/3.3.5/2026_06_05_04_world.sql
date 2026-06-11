-- Physical item representation for Cinder Sigils.
DELETE FROM `item_template` WHERE `entry` = 13652;

INSERT INTO `item_template`
(`entry`, `class`, `subclass`, `SoundOverrideSubclass`, `name`, `displayid`, `Quality`, `Flags`, `FlagsExtra`,
 `BuyCount`, `BuyPrice`, `SellPrice`, `InventoryType`, `AllowableClass`, `AllowableRace`, `ItemLevel`, `RequiredLevel`,
 `maxcount`, `stackable`, `bonding`, `description`, `Material`, `sheath`, `ScriptName`, `VerifiedBuild`)
VALUES
(13652, 10, 0, -1, 'Cinder Sigil', 55236, 3, 134217728, 0,
 1, 0, 0, 0, 262143, 32767, 60, 60,
 0, 2147483647, 1, 'A heat-scarred sigil earned from completed Ragefire Chasm challenge caches.', -1, 0, '', 12340);
