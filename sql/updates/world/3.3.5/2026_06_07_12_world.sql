-- Private Server X: Capstone I class/spec weapon review set using TBC weapon models.
-- Vendor is intentionally not spawned here; GMs can spawn entry 920302 for review.

SET @PSX_C1_WEAPON_VENDOR := 920302;

DROP TABLE IF EXISTS `psx_capstone1_weapon_gear`;
CREATE TABLE `psx_capstone1_weapon_gear` (
  `item_entry` INT UNSIGNED NOT NULL,
  `source_entry` INT UNSIGNED NOT NULL,
  `capstone_tier` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `class_id` TINYINT UNSIGNED NOT NULL,
  `class_name` VARCHAR(24) NOT NULL,
  `spec_key` VARCHAR(32) NOT NULL,
  `profile` VARCHAR(32) NOT NULL,
  `variant` TINYINT UNSIGNED NOT NULL,
  `name` VARCHAR(128) NOT NULL,
  `tooltip` VARCHAR(255) NOT NULL,
  PRIMARY KEY (`item_entry`),
  KEY `idx_psx_c1_weapon_class_spec` (`class_id`, `spec_key`),
  KEY `idx_psx_c1_weapon_source` (`source_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP TEMPORARY TABLE IF EXISTS `psx_c1_weapon_plan`;
CREATE TEMPORARY TABLE `psx_c1_weapon_plan` (
  `item_entry` INT UNSIGNED NOT NULL,
  `source_entry` INT UNSIGNED NOT NULL,
  `class_id` TINYINT UNSIGNED NOT NULL,
  `class_mask` INT NOT NULL,
  `class_name` VARCHAR(24) NOT NULL,
  `spec_key` VARCHAR(32) NOT NULL,
  `profile` VARCHAR(32) NOT NULL,
  `variant` TINYINT UNSIGNED NOT NULL,
  `name` VARCHAR(128) NOT NULL,
  `tooltip` VARCHAR(255) NOT NULL,
  PRIMARY KEY (`item_entry`)
);

INSERT INTO `psx_c1_weapon_plan`
(`item_entry`, `source_entry`, `class_id`, `class_mask`, `class_name`, `spec_key`, `profile`, `variant`, `name`, `tooltip`)
VALUES
(936001, 35015, 1, 1, 'Warrior', 'arms', 'strength_2h', 1, 'Cinderbreak Greatblade', 'Capstone I - Warrior Arms. A TBC-forged greatsword balanced for Season 1 testing.'),
(936002, 34997, 1, 1, 'Warrior', 'arms', 'strength_2h', 2, 'Ashen Decapitator', 'Capstone I - Warrior Arms. Heavy axe profile for burst and Mortal Strike testing.'),
(936003, 35101, 1, 1, 'Warrior', 'fury', 'strength_1h', 1, 'Ragewake Slicer', 'Capstone I - Warrior Fury. Main-hand blade tuned for dual-wield pressure.'),
(936004, 35110, 1, 1, 'Warrior', 'fury', 'strength_1h', 2, 'Cinderfall Waraxe', 'Capstone I - Warrior Fury. Axe variant for dual-wield rage testing.'),
(936005, 30874, 1, 1, 'Warrior', 'protection', 'tank_1h', 1, 'Bulwark Willblade', 'Capstone I - Warrior Protection. Defensive sword for shield tank trials.'),
(936006, 35071, 1, 1, 'Warrior', 'protection', 'tank_1h', 2, 'Wardstone Pummeler', 'Capstone I - Warrior Protection. Defensive mace for mitigation testing.'),

(936007, 34335, 2, 2, 'Paladin', 'holy', 'healer_1h', 1, 'Dawnfire Sanctifier', 'Capstone I - Paladin Holy. Healing hammer with a clean Sunwell silhouette.'),
(936008, 34896, 2, 2, 'Paladin', 'holy', 'healer_1h', 2, 'Naaru Ember Gavel', 'Capstone I - Paladin Holy. Alternate caster mace for healing review.'),
(936009, 30058, 2, 2, 'Paladin', 'protection', 'tank_1h', 1, 'Tideforged Aegis-Mace', 'Capstone I - Paladin Protection. Tank mace for shield-based pulls.'),
(936010, 30874, 2, 2, 'Paladin', 'protection', 'tank_1h', 2, 'Lightbound Willblade', 'Capstone I - Paladin Protection. Defensive sword variant for mitigation testing.'),
(936011, 30902, 2, 2, 'Paladin', 'retribution', 'strength_2h', 1, 'Judgement Edge', 'Capstone I - Paladin Retribution. Broad TBC blade for two-hand damage checks.'),
(936012, 32332, 2, 2, 'Paladin', 'retribution', 'strength_2h', 2, 'Torch of the Avenger', 'Capstone I - Paladin Retribution. Hammer profile for crusader-style swings.'),

(936013, 34196, 3, 4, 'Hunter', 'beast_mastery', 'hunter_ranged', 1, 'Quel''Thalas Beastbow', 'Capstone I - Hunter Beast Mastery. Golden bow tuned for pet-forward damage.'),
(936014, 35075, 3, 4, 'Hunter', 'beast_mastery', 'hunter_ranged', 2, 'Cinderbarrel Rifle', 'Capstone I - Hunter Beast Mastery. Rifle variant for ranged weapon review.'),
(936015, 32336, 3, 4, 'Hunter', 'marksmanship', 'hunter_ranged', 1, 'Betrayer''s Marksman Bow', 'Capstone I - Hunter Marksmanship. Dark bow for precision shots.'),
(936016, 34892, 3, 4, 'Hunter', 'marksmanship', 'hunter_ranged', 2, 'Relentless Strikebolt', 'Capstone I - Hunter Marksmanship. Crossbow variant for aimed-shot testing.'),
(936017, 30906, 3, 4, 'Hunter', 'survival', 'hunter_ranged', 1, 'Bristleblitz Fieldbow', 'Capstone I - Hunter Survival. Bow tuned for trap-and-shot pacing.'),
(936018, 32253, 3, 4, 'Hunter', 'survival', 'hunter_ranged', 2, 'Legionkiller Recurve', 'Capstone I - Hunter Survival. Crossbow profile for sustained pressure.'),

(936019, 34197, 4, 8, 'Rogue', 'assassination', 'agility_1h', 1, 'Exsanguinating Shiv', 'Capstone I - Rogue Assassination. Dagger tuned for poison and bleed review.'),
(936020, 35058, 4, 8, 'Rogue', 'assassination', 'agility_1h', 2, 'Cinderfang Mutilator', 'Capstone I - Rogue Assassination. Alternate dagger for mutilate testing.'),
(936021, 34214, 4, 8, 'Rogue', 'combat', 'agility_1h', 1, 'Muramasa of the Chasm', 'Capstone I - Rogue Combat. Sword profile for sustained melee testing.'),
(936022, 32946, 4, 8, 'Rogue', 'combat', 'agility_1h', 2, 'Molten Fury Claw', 'Capstone I - Rogue Combat. Fist variant for fast offhand reviews.'),
(936023, 34894, 4, 8, 'Rogue', 'subtlety', 'agility_1h', 1, 'Serrated Shadowblade', 'Capstone I - Rogue Subtlety. Dagger tuned for opener and finisher flow.'),
(936024, 34949, 4, 8, 'Rogue', 'subtlety', 'agility_1h', 2, 'Uncertain Ash Shiv', 'Capstone I - Rogue Subtlety. Fast dagger variant for control testing.'),

(936025, 34335, 5, 16, 'Priest', 'discipline', 'healer_1h', 1, 'Atonement Hammer', 'Capstone I - Priest Discipline. Healing mace for shield-and-smite review.'),
(936026, 32344, 5, 16, 'Priest', 'discipline', 'healer_staff', 2, 'Immaculate Emberstaff', 'Capstone I - Priest Discipline. Staff variant for healer loadout testing.'),
(936027, 32500, 5, 16, 'Priest', 'holy', 'healer_1h', 1, 'Karabor Life Spire', 'Capstone I - Priest Holy. Mace profile for restorative throughput.'),
(936028, 33490, 5, 16, 'Priest', 'holy', 'healer_staff', 2, 'Dark Mending Staff', 'Capstone I - Priest Holy. Staff variant with a ritual healer look.'),
(936029, 34336, 5, 16, 'Priest', 'shadow', 'caster_1h', 1, 'Sunflare Mindblade', 'Capstone I - Priest Shadow. Spellblade tuned for shadow damage review.'),
(936030, 32374, 5, 16, 'Priest', 'shadow', 'caster_staff', 2, 'Devourer''s Shadowstaff', 'Capstone I - Priest Shadow. Staff variant for caster testing.'),

(936031, 30902, 6, 32, 'Death Knight', 'blood', 'strength_2h', 1, 'Bloodtide Edge', 'Capstone I - Death Knight Blood. Two-hand blade for blood tank and damage review.'),
(936032, 34891, 6, 32, 'Death Knight', 'blood', 'strength_2h', 2, 'Harbinger''s Bloodblade', 'Capstone I - Death Knight Blood. Alternate two-hand sword profile.'),
(936033, 35110, 6, 32, 'Death Knight', 'frost', 'strength_1h', 1, 'Frostwake Waraxe', 'Capstone I - Death Knight Frost. One-hand axe for dual-wield testing.'),
(936034, 35101, 6, 32, 'Death Knight', 'frost', 'strength_1h', 2, 'Runed Quickblade', 'Capstone I - Death Knight Frost. One-hand sword variant for frost review.'),
(936035, 32348, 6, 32, 'Death Knight', 'unholy', 'strength_2h', 1, 'Soulcleaver of Embers', 'Capstone I - Death Knight Unholy. Heavy axe for disease-forward testing.'),
(936036, 34247, 6, 32, 'Death Knight', 'unholy', 'strength_2h', 2, 'Apocalyptic Cinderblade', 'Capstone I - Death Knight Unholy. Two-hand sword variant for ghoul pressure.'),

(936037, 32237, 7, 64, 'Shaman', 'elemental', 'caster_1h', 1, 'Maelstrom Emberblade', 'Capstone I - Shaman Elemental. Spellblade for lightning and lava testing.'),
(936038, 34009, 7, 64, 'Shaman', 'elemental', 'caster_1h', 2, 'Judgement Stormhammer', 'Capstone I - Shaman Elemental. Caster mace variant for elemental review.'),
(936039, 32946, 7, 64, 'Shaman', 'enhancement', 'agility_1h', 1, 'Molten Fury Mainclaw', 'Capstone I - Shaman Enhancement. Fist weapon for windfury testing.'),
(936040, 32236, 7, 64, 'Shaman', 'enhancement', 'agility_1h', 2, 'Rising Cinder Tide', 'Capstone I - Shaman Enhancement. Axe variant for dual-wield review.'),
(936041, 34199, 7, 64, 'Shaman', 'restoration', 'healer_1h', 1, 'Archon''s Rain Gavel', 'Capstone I - Shaman Restoration. Healing mace tuned for chain heal review.'),
(936042, 33468, 7, 64, 'Shaman', 'restoration', 'healer_1h', 2, 'Dark Blessing Totemmace', 'Capstone I - Shaman Restoration. Alternate healer mace for support testing.'),

(936043, 29988, 8, 128, 'Mage', 'arcane', 'caster_staff', 1, 'Nexus Key of Embers', 'Capstone I - Mage Arcane. Staff profile for mana-heavy caster testing.'),
(936044, 34336, 8, 128, 'Mage', 'arcane', 'caster_1h', 2, 'Sunflare Arcanum', 'Capstone I - Mage Arcane. Spellblade variant for arcane review.'),
(936045, 34182, 8, 128, 'Mage', 'fire', 'caster_staff', 1, 'Torrent of Wildfire', 'Capstone I - Mage Fire. Staff tuned for ignite-heavy testing.'),
(936046, 32237, 8, 128, 'Mage', 'fire', 'caster_1h', 2, 'Maelstrom Pyreblade', 'Capstone I - Mage Fire. Spellblade variant for fire review.'),
(936047, 32374, 8, 128, 'Mage', 'frost', 'caster_staff', 1, 'Devourer''s Froststaff', 'Capstone I - Mage Frost. Staff profile for control and burst review.'),
(936048, 33763, 8, 128, 'Mage', 'frost', 'caster_1h', 2, 'Glacial Spellblade', 'Capstone I - Mage Frost. One-hand caster variant for frost testing.'),

(936049, 32374, 9, 256, 'Warlock', 'affliction', 'caster_staff', 1, 'Devourer''s Malediction', 'Capstone I - Warlock Affliction. Staff tuned for dot pressure review.'),
(936050, 34336, 9, 256, 'Warlock', 'affliction', 'caster_1h', 2, 'Sunflare Hexblade', 'Capstone I - Warlock Affliction. Spellblade variant for curse testing.'),
(936051, 29988, 9, 256, 'Warlock', 'demonology', 'caster_staff', 1, 'Nexus Key of the Felguard', 'Capstone I - Warlock Demonology. Staff profile for pet-forward testing.'),
(936052, 33354, 9, 256, 'Warlock', 'demonology', 'caster_1h', 2, 'Bad Mojo Spellknife', 'Capstone I - Warlock Demonology. Hexblade variant for demon support review.'),
(936053, 34182, 9, 256, 'Warlock', 'destruction', 'caster_staff', 1, 'Torrent of Ruin', 'Capstone I - Warlock Destruction. Staff tuned for fire-and-shadow burst.'),
(936054, 34895, 9, 256, 'Warlock', 'destruction', 'caster_1h', 2, 'Scryer''s Cinderblade', 'Capstone I - Warlock Destruction. Spellblade variant for chaos testing.'),

(936055, 34182, 11, 1024, 'Druid', 'balance', 'caster_staff', 1, 'Moonwell Torrent Staff', 'Capstone I - Druid Balance. Staff tuned for lunar and solar testing.'),
(936056, 32237, 11, 1024, 'Druid', 'balance', 'caster_1h', 2, 'Maelstrom Moonblade', 'Capstone I - Druid Balance. Spellblade variant for balance review.'),
(936057, 34198, 11, 1024, 'Druid', 'feral_cat', 'feral_2h', 1, 'Stanchion of Cinderfang', 'Capstone I - Druid Feral Cat. Staff profile for agile melee testing.'),
(936058, 34898, 11, 1024, 'Druid', 'feral_cat', 'feral_2h', 2, 'Forest Lord''s Fangstaff', 'Capstone I - Druid Feral Cat. Alternate staff for claw-focused review.'),
(936059, 30883, 11, 1024, 'Druid', 'feral_bear', 'feral_tank_2h', 1, 'Pillar of Basalt Ferocity', 'Capstone I - Druid Feral Bear. Staff tuned for bear mitigation.'),
(936060, 30021, 11, 1024, 'Druid', 'feral_bear', 'feral_tank_2h', 2, 'Wildfury Bulwark Staff', 'Capstone I - Druid Feral Bear. Alternate tank staff for bear review.'),
(936061, 32344, 11, 1024, 'Druid', 'restoration', 'healer_staff', 1, 'Immaculate Lifebloom Staff', 'Capstone I - Druid Restoration. Staff tuned for hot-based healing.'),
(936062, 34199, 11, 1024, 'Druid', 'restoration', 'healer_1h', 2, 'Archon''s Lifewarden Gavel', 'Capstone I - Druid Restoration. Healing mace variant for support testing.');

DELETE FROM `item_template` WHERE `entry` BETWEEN 936001 AND 936099;

DROP TEMPORARY TABLE IF EXISTS `psx_c1_weapon_items`;
CREATE TEMPORARY TABLE `psx_c1_weapon_items` LIKE `item_template`;
ALTER TABLE `psx_c1_weapon_items` DROP PRIMARY KEY;
ALTER TABLE `psx_c1_weapon_items` ADD COLUMN `plan_item_entry` INT UNSIGNED NOT NULL DEFAULT 0;

INSERT INTO `psx_c1_weapon_items`
SELECT `src`.*, `plan`.`item_entry`
  FROM `item_template` `src`
  JOIN `psx_c1_weapon_plan` `plan` ON `plan`.`source_entry` = `src`.`entry`;

UPDATE `psx_c1_weapon_items` `item`
JOIN `psx_c1_weapon_plan` `plan` ON `plan`.`item_entry` = `item`.`plan_item_entry`
   SET `item`.`entry` = `plan`.`item_entry`,
       `item`.`name` = `plan`.`name`,
       `item`.`Quality` = 4,
       `item`.`Flags` = (`item`.`Flags` & ~8),
       `item`.`BuyPrice` = 0,
       `item`.`SellPrice` = 0,
       `item`.`AllowableClass` = -1,
       `item`.`AllowableRace` = -1,
       `item`.`ItemLevel` = 66,
       `item`.`RequiredLevel` = 60,
       `item`.`RequiredSkill` = 0,
       `item`.`RequiredSkillRank` = 0,
       `item`.`requiredspell` = 0,
       `item`.`requiredhonorrank` = 0,
       `item`.`RequiredCityRank` = 0,
       `item`.`RequiredReputationFaction` = 0,
       `item`.`RequiredReputationRank` = 0,
       `item`.`maxcount` = 0,
       `item`.`stackable` = 1,
       `item`.`dmg_min1` = IF(`item`.`dmg_min1` > 0, ROUND(`item`.`dmg_min1` * 0.38, 2), 0),
       `item`.`dmg_max1` = IF(`item`.`dmg_max1` > 0, ROUND(`item`.`dmg_max1` * 0.38, 2), 0),
       `item`.`dmg_min2` = 0,
       `item`.`dmg_max2` = 0,
       `item`.`dmg_type2` = 0,
       `item`.`StatsCount` = 4,
       `item`.`stat_type1` = CASE
         WHEN `plan`.`profile` IN ('strength_2h', 'strength_1h') THEN 4
         WHEN `plan`.`profile` IN ('agility_1h', 'hunter_ranged', 'feral_2h', 'feral_tank_2h') THEN 3
         WHEN `plan`.`profile` IN ('caster_1h', 'caster_staff', 'healer_1h', 'healer_staff') THEN 45
         ELSE 7 END,
       `item`.`stat_value1` = CASE
         WHEN `plan`.`profile` = 'strength_2h' THEN 30
         WHEN `plan`.`profile` = 'strength_1h' THEN 20
         WHEN `plan`.`profile` = 'agility_1h' THEN 22
         WHEN `plan`.`profile` = 'hunter_ranged' THEN 24
         WHEN `plan`.`profile` = 'feral_2h' THEN 30
         WHEN `plan`.`profile` = 'feral_tank_2h' THEN 24
         WHEN `plan`.`profile` IN ('caster_1h', 'healer_1h') THEN 30
         WHEN `plan`.`profile` IN ('caster_staff', 'healer_staff') THEN 42
         ELSE 20 END,
       `item`.`stat_type2` = 7,
       `item`.`stat_value2` = CASE
         WHEN `plan`.`profile` IN ('strength_2h', 'feral_2h', 'feral_tank_2h', 'caster_staff', 'healer_staff') THEN 28
         WHEN `plan`.`profile` IN ('tank_1h') THEN 30
         ELSE 20 END,
       `item`.`stat_type3` = CASE
         WHEN `plan`.`profile` = 'tank_1h' THEN 12
         WHEN `plan`.`profile` IN ('strength_2h', 'strength_1h', 'agility_1h', 'hunter_ranged') THEN 32
         WHEN `plan`.`profile` IN ('feral_2h', 'feral_tank_2h') THEN 38
         WHEN `plan`.`profile` IN ('healer_1h', 'healer_staff') THEN 5
         ELSE 5 END,
       `item`.`stat_value3` = CASE
         WHEN `plan`.`profile` = 'tank_1h' THEN 16
         WHEN `plan`.`profile` IN ('strength_2h', 'feral_2h', 'feral_tank_2h') THEN 18
         WHEN `plan`.`profile` IN ('strength_1h', 'agility_1h', 'hunter_ranged') THEN 14
         WHEN `plan`.`profile` IN ('healer_1h', 'caster_1h') THEN 22
         WHEN `plan`.`profile` IN ('healer_staff', 'caster_staff') THEN 32
         ELSE 14 END,
       `item`.`stat_type4` = CASE
         WHEN `plan`.`profile` = 'tank_1h' THEN 13
         WHEN `plan`.`profile` IN ('strength_2h', 'strength_1h', 'agility_1h', 'hunter_ranged', 'feral_2h') THEN 31
         WHEN `plan`.`profile` = 'feral_tank_2h' THEN 13
         WHEN `plan`.`profile` IN ('healer_1h', 'healer_staff') THEN 43
         ELSE 32 END,
       `item`.`stat_value4` = CASE
         WHEN `plan`.`profile` = 'tank_1h' THEN 12
         WHEN `plan`.`profile` = 'strength_2h' THEN 16
         WHEN `plan`.`profile` IN ('strength_1h', 'agility_1h', 'hunter_ranged') THEN 12
         WHEN `plan`.`profile` = 'feral_2h' THEN 16
         WHEN `plan`.`profile` = 'feral_tank_2h' THEN 14
         WHEN `plan`.`profile` IN ('healer_1h', 'healer_staff') THEN 8
         ELSE 16 END,
       `item`.`stat_type5` = 0,
       `item`.`stat_value5` = 0,
       `item`.`stat_type6` = 0,
       `item`.`stat_value6` = 0,
       `item`.`stat_type7` = 0,
       `item`.`stat_value7` = 0,
       `item`.`stat_type8` = 0,
       `item`.`stat_value8` = 0,
       `item`.`stat_type9` = 0,
       `item`.`stat_value9` = 0,
       `item`.`stat_type10` = 0,
       `item`.`stat_value10` = 0,
       `item`.`ScalingStatDistribution` = 0,
       `item`.`ScalingStatValue` = 0,
       `item`.`spellid_1` = 0,
       `item`.`spelltrigger_1` = 0,
       `item`.`spellcharges_1` = 0,
       `item`.`spellppmRate_1` = 0,
       `item`.`spellcooldown_1` = -1,
       `item`.`spellcategory_1` = 0,
       `item`.`spellcategorycooldown_1` = -1,
       `item`.`spellid_2` = 0,
       `item`.`spelltrigger_2` = 0,
       `item`.`spellcharges_2` = 0,
       `item`.`spellppmRate_2` = 0,
       `item`.`spellcooldown_2` = -1,
       `item`.`spellcategory_2` = 0,
       `item`.`spellcategorycooldown_2` = -1,
       `item`.`spellid_3` = 0,
       `item`.`spelltrigger_3` = 0,
       `item`.`spellcharges_3` = 0,
       `item`.`spellppmRate_3` = 0,
       `item`.`spellcooldown_3` = -1,
       `item`.`spellcategory_3` = 0,
       `item`.`spellcategorycooldown_3` = -1,
       `item`.`spellid_4` = 0,
       `item`.`spelltrigger_4` = 0,
       `item`.`spellcharges_4` = 0,
       `item`.`spellppmRate_4` = 0,
       `item`.`spellcooldown_4` = -1,
       `item`.`spellcategory_4` = 0,
       `item`.`spellcategorycooldown_4` = -1,
       `item`.`spellid_5` = 0,
       `item`.`spelltrigger_5` = 0,
       `item`.`spellcharges_5` = 0,
       `item`.`spellppmRate_5` = 0,
       `item`.`spellcooldown_5` = -1,
       `item`.`spellcategory_5` = 0,
       `item`.`spellcategorycooldown_5` = -1,
       `item`.`bonding` = 1,
       `item`.`description` = CONCAT('Cinderforge +1 - ', `plan`.`class_name`, ' ', REPLACE(`plan`.`spec_key`, '_', ' '), '. Capstone 1 TBC weapon review.'),
       `item`.`PageText` = 0,
       `item`.`LanguageID` = 0,
       `item`.`PageMaterial` = 0,
       `item`.`startquest` = 0,
       `item`.`lockid` = 0,
       `item`.`RandomProperty` = 0,
       `item`.`RandomSuffix` = 0,
       `item`.`itemset` = 0,
       `item`.`socketColor_1` = 0,
       `item`.`socketContent_1` = 0,
       `item`.`socketColor_2` = 0,
       `item`.`socketContent_2` = 0,
       `item`.`socketColor_3` = 0,
       `item`.`socketContent_3` = 0,
       `item`.`socketBonus` = 0,
       `item`.`GemProperties` = 0,
       `item`.`duration` = 0,
       `item`.`ItemLimitCategory` = 0,
       `item`.`HolidayId` = 0,
       `item`.`ScriptName` = '',
       `item`.`DisenchantID` = 0,
       `item`.`VerifiedBuild` = 12340;

ALTER TABLE `psx_c1_weapon_items` DROP COLUMN `plan_item_entry`;
ALTER TABLE `psx_c1_weapon_items` ADD PRIMARY KEY (`entry`);

INSERT INTO `item_template`
SELECT * FROM `psx_c1_weapon_items`;

INSERT INTO `psx_capstone1_weapon_gear`
(`item_entry`, `source_entry`, `capstone_tier`, `class_id`, `class_name`, `spec_key`, `profile`, `variant`, `name`, `tooltip`)
SELECT `item_entry`, `source_entry`, 1, `class_id`, `class_name`, `spec_key`, `profile`, `variant`, `name`,
       CONCAT('Cinderforge +1 - ', `class_name`, ' ', REPLACE(`spec_key`, '_', ' '), '. Capstone 1 TBC weapon review.')
  FROM `psx_c1_weapon_plan`;

DELETE FROM `npc_vendor` WHERE `entry` = @PSX_C1_WEAPON_VENDOR;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 23 AND `SourceGroup` = @PSX_C1_WEAPON_VENDOR;
DELETE FROM `creature_template` WHERE `entry` = @PSX_C1_WEAPON_VENDOR;

INSERT INTO `creature_template`
(`entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, `name`, `subname`, `IconName`, `gossip_menu_id`,
 `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `rank`,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`,
 `pickpocketloot`, `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`,
 `MovementType`, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT
 @PSX_C1_WEAPON_VENDOR, 0, 0, 0, 0, 0,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, 'GM Capstone I Weapon Forge', 'TBC Model Review', 'Buy',
 `gossip_menu_id`, 80, 80, `exp`, 35, 128, `speed_walk`, `speed_run`, 1.15, 0,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, 0,
 0, 0, 0, 0, 0, 0, `AIName`,
 `MovementType`, `HoverHeight`, 1.0, 1.0, 1.0, 1.0,
 1.0, 0, 0, 1, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, '', 'psx_gm_capstone1_weapon_forge', 12340
FROM `creature_template`
WHERE `entry` = 43285;

INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`, `VerifiedBuild`)
SELECT
  @PSX_C1_WEAPON_VENDOR,
  ROW_NUMBER() OVER (ORDER BY `class_id`, `spec_key`, `variant`) AS `slot`,
  `item_entry`,
  0,
  0,
  0,
  12340
FROM `psx_capstone1_weapon_gear`
WHERE `capstone_tier` = 1;

INSERT INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`,
 `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`,
 `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`)
SELECT
  23,
  @PSX_C1_WEAPON_VENDOR,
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
  CONCAT('GM-only Capstone I weapon vendor item ', `item_entry`)
FROM `psx_capstone1_weapon_gear`
WHERE `capstone_tier` = 1;

DROP TEMPORARY TABLE IF EXISTS `psx_c1_weapon_items`;
DROP TEMPORARY TABLE IF EXISTS `psx_c1_weapon_plan`;
