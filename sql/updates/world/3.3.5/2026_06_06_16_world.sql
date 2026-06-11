-- Private Server X starting proficiency pass.
-- Mages should not start with or train travel portal/teleport spells.
-- Level-60 characters should start with their valid class weapon and armor proficiencies.

DELETE FROM `playercreateinfo_spell_custom`
 WHERE (`classmask` & 128) <> 0
   AND `Spell` IN (
       3561, 3562, 3563, 3565, 3566, 3567,
       10059, 11416, 11417, 11418, 11419, 11420,
       32266, 32267, 32271, 32272,
       33690, 33691, 35715, 35717,
       49358, 49359, 49360, 49361,
       53140, 53142
   );

DELETE FROM `trainer_spell`
 WHERE `SpellId` IN (
       3561, 3562, 3563, 3565, 3566, 3567,
       10059, 11416, 11417, 11418, 11419, 11420,
       32266, 32267, 32271, 32272,
       33690, 33691, 35715, 35717,
       49358, 49359, 49360, 49361,
       53140, 53142
   );

DROP TEMPORARY TABLE IF EXISTS `psx_class_start_skills`;
CREATE TEMPORARY TABLE `psx_class_start_skills` (
  `classMask` INT UNSIGNED NOT NULL,
  `skill` SMALLINT UNSIGNED NOT NULL,
  `rank` SMALLINT UNSIGNED NOT NULL DEFAULT 4,
  `comment` VARCHAR(255) NOT NULL,
  PRIMARY KEY (`classMask`, `skill`)
) ENGINE=MEMORY;

INSERT INTO `psx_class_start_skills` (`classMask`, `skill`, `rank`, `comment`) VALUES
-- Warrior
(1, 43, 4, 'Private Server X level 60 start: Warrior Swords'),
(1, 44, 4, 'Private Server X level 60 start: Warrior Axes'),
(1, 45, 4, 'Private Server X level 60 start: Warrior Bows'),
(1, 46, 4, 'Private Server X level 60 start: Warrior Guns'),
(1, 54, 4, 'Private Server X level 60 start: Warrior Maces'),
(1, 55, 4, 'Private Server X level 60 start: Warrior Two-Handed Swords'),
(1, 118, 4, 'Private Server X level 60 start: Warrior Dual Wield'),
(1, 136, 4, 'Private Server X level 60 start: Warrior Staves'),
(1, 160, 4, 'Private Server X level 60 start: Warrior Two-Handed Maces'),
(1, 172, 4, 'Private Server X level 60 start: Warrior Two-Handed Axes'),
(1, 173, 4, 'Private Server X level 60 start: Warrior Daggers'),
(1, 176, 4, 'Private Server X level 60 start: Warrior Thrown'),
(1, 226, 4, 'Private Server X level 60 start: Warrior Crossbows'),
(1, 229, 4, 'Private Server X level 60 start: Warrior Polearms'),
(1, 293, 4, 'Private Server X level 60 start: Warrior Plate Mail'),
(1, 413, 4, 'Private Server X level 60 start: Warrior Mail'),
(1, 414, 4, 'Private Server X level 60 start: Warrior Leather'),
(1, 415, 4, 'Private Server X level 60 start: Warrior Cloth'),
(1, 433, 4, 'Private Server X level 60 start: Warrior Shield'),
(1, 473, 4, 'Private Server X level 60 start: Warrior Fist Weapons'),
-- Paladin
(2, 43, 4, 'Private Server X level 60 start: Paladin Swords'),
(2, 44, 4, 'Private Server X level 60 start: Paladin Axes'),
(2, 54, 4, 'Private Server X level 60 start: Paladin Maces'),
(2, 55, 4, 'Private Server X level 60 start: Paladin Two-Handed Swords'),
(2, 160, 4, 'Private Server X level 60 start: Paladin Two-Handed Maces'),
(2, 293, 4, 'Private Server X level 60 start: Paladin Plate Mail'),
(2, 413, 4, 'Private Server X level 60 start: Paladin Mail'),
(2, 414, 4, 'Private Server X level 60 start: Paladin Leather'),
(2, 415, 4, 'Private Server X level 60 start: Paladin Cloth'),
(2, 433, 4, 'Private Server X level 60 start: Paladin Shield'),
-- Hunter
(4, 43, 4, 'Private Server X level 60 start: Hunter Swords'),
(4, 44, 4, 'Private Server X level 60 start: Hunter Axes'),
(4, 45, 4, 'Private Server X level 60 start: Hunter Bows'),
(4, 46, 4, 'Private Server X level 60 start: Hunter Guns'),
(4, 55, 4, 'Private Server X level 60 start: Hunter Two-Handed Swords'),
(4, 118, 4, 'Private Server X level 60 start: Hunter Dual Wield'),
(4, 136, 4, 'Private Server X level 60 start: Hunter Staves'),
(4, 172, 4, 'Private Server X level 60 start: Hunter Two-Handed Axes'),
(4, 173, 4, 'Private Server X level 60 start: Hunter Daggers'),
(4, 226, 4, 'Private Server X level 60 start: Hunter Crossbows'),
(4, 229, 4, 'Private Server X level 60 start: Hunter Polearms'),
(4, 413, 4, 'Private Server X level 60 start: Hunter Mail'),
(4, 414, 4, 'Private Server X level 60 start: Hunter Leather'),
(4, 415, 4, 'Private Server X level 60 start: Hunter Cloth'),
(4, 473, 4, 'Private Server X level 60 start: Hunter Fist Weapons'),
-- Rogue
(8, 43, 4, 'Private Server X level 60 start: Rogue Swords'),
(8, 44, 4, 'Private Server X level 60 start: Rogue Axes'),
(8, 45, 4, 'Private Server X level 60 start: Rogue Bows'),
(8, 46, 4, 'Private Server X level 60 start: Rogue Guns'),
(8, 54, 4, 'Private Server X level 60 start: Rogue Maces'),
(8, 118, 4, 'Private Server X level 60 start: Rogue Dual Wield'),
(8, 173, 4, 'Private Server X level 60 start: Rogue Daggers'),
(8, 176, 4, 'Private Server X level 60 start: Rogue Thrown'),
(8, 226, 4, 'Private Server X level 60 start: Rogue Crossbows'),
(8, 414, 4, 'Private Server X level 60 start: Rogue Leather'),
(8, 415, 4, 'Private Server X level 60 start: Rogue Cloth'),
(8, 473, 4, 'Private Server X level 60 start: Rogue Fist Weapons'),
-- Priest
(16, 54, 4, 'Private Server X level 60 start: Priest Maces'),
(16, 136, 4, 'Private Server X level 60 start: Priest Staves'),
(16, 173, 4, 'Private Server X level 60 start: Priest Daggers'),
(16, 228, 4, 'Private Server X level 60 start: Priest Wands'),
(16, 415, 4, 'Private Server X level 60 start: Priest Cloth'),
-- Death Knight
(32, 43, 4, 'Private Server X level 60 start: Death Knight Swords'),
(32, 44, 4, 'Private Server X level 60 start: Death Knight Axes'),
(32, 54, 4, 'Private Server X level 60 start: Death Knight Maces'),
(32, 55, 4, 'Private Server X level 60 start: Death Knight Two-Handed Swords'),
(32, 118, 4, 'Private Server X level 60 start: Death Knight Dual Wield'),
(32, 160, 4, 'Private Server X level 60 start: Death Knight Two-Handed Maces'),
(32, 172, 4, 'Private Server X level 60 start: Death Knight Two-Handed Axes'),
(32, 229, 4, 'Private Server X level 60 start: Death Knight Polearms'),
(32, 293, 4, 'Private Server X level 60 start: Death Knight Plate Mail'),
(32, 413, 4, 'Private Server X level 60 start: Death Knight Mail'),
(32, 414, 4, 'Private Server X level 60 start: Death Knight Leather'),
(32, 415, 4, 'Private Server X level 60 start: Death Knight Cloth'),
-- Shaman
(64, 44, 4, 'Private Server X level 60 start: Shaman Axes'),
(64, 54, 4, 'Private Server X level 60 start: Shaman Maces'),
(64, 118, 4, 'Private Server X level 60 start: Shaman Dual Wield'),
(64, 136, 4, 'Private Server X level 60 start: Shaman Staves'),
(64, 160, 4, 'Private Server X level 60 start: Shaman Two-Handed Maces'),
(64, 173, 4, 'Private Server X level 60 start: Shaman Daggers'),
(64, 413, 4, 'Private Server X level 60 start: Shaman Mail'),
(64, 414, 4, 'Private Server X level 60 start: Shaman Leather'),
(64, 415, 4, 'Private Server X level 60 start: Shaman Cloth'),
(64, 433, 4, 'Private Server X level 60 start: Shaman Shield'),
(64, 473, 4, 'Private Server X level 60 start: Shaman Fist Weapons'),
-- Mage
(128, 43, 4, 'Private Server X level 60 start: Mage Swords'),
(128, 136, 4, 'Private Server X level 60 start: Mage Staves'),
(128, 173, 4, 'Private Server X level 60 start: Mage Daggers'),
(128, 228, 4, 'Private Server X level 60 start: Mage Wands'),
(128, 415, 4, 'Private Server X level 60 start: Mage Cloth'),
-- Warlock
(256, 43, 4, 'Private Server X level 60 start: Warlock Swords'),
(256, 136, 4, 'Private Server X level 60 start: Warlock Staves'),
(256, 173, 4, 'Private Server X level 60 start: Warlock Daggers'),
(256, 228, 4, 'Private Server X level 60 start: Warlock Wands'),
(256, 415, 4, 'Private Server X level 60 start: Warlock Cloth'),
-- Druid
(1024, 54, 4, 'Private Server X level 60 start: Druid Maces'),
(1024, 136, 4, 'Private Server X level 60 start: Druid Staves'),
(1024, 160, 4, 'Private Server X level 60 start: Druid Two-Handed Maces'),
(1024, 173, 4, 'Private Server X level 60 start: Druid Daggers'),
(1024, 229, 4, 'Private Server X level 60 start: Druid Polearms'),
(1024, 414, 4, 'Private Server X level 60 start: Druid Leather'),
(1024, 415, 4, 'Private Server X level 60 start: Druid Cloth'),
(1024, 473, 4, 'Private Server X level 60 start: Druid Fist Weapons');

INSERT INTO `playercreateinfo_skills` (`raceMask`, `classMask`, `skill`, `rank`, `comment`)
SELECT 0, `classMask`, `skill`, `rank`, `comment`
  FROM `psx_class_start_skills`
ON DUPLICATE KEY UPDATE
  `rank` = VALUES(`rank`),
  `comment` = VALUES(`comment`);

DROP TEMPORARY TABLE IF EXISTS `psx_class_start_skills`;
