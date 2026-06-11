-- Private Server X: Tier 1 Cinderforged off-piece review set.
-- Wrath source rows provide icons/display behavior; stats are retuned for level 60.

SET @PSX_T1_OFFPIECE_VENDOR := 920301;

DROP TABLE IF EXISTS `psx_tier1_offpiece_gear`;
CREATE TABLE `psx_tier1_offpiece_gear` (
  `item_entry` INT UNSIGNED NOT NULL,
  `source_entry` INT UNSIGNED NOT NULL,
  `gear_rank` TINYINT UNSIGNED NOT NULL,
  `slot_group` VARCHAR(16) NOT NULL,
  `archetype` VARCHAR(32) NOT NULL,
  `name` VARCHAR(128) NOT NULL,
  `notes` VARCHAR(255) NULL,
  PRIMARY KEY (`item_entry`),
  KEY `idx_psx_tier1_offpiece_gear_rank` (`gear_rank`),
  KEY `idx_psx_tier1_offpiece_gear_slot` (`slot_group`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP TEMPORARY TABLE IF EXISTS `psx_t1_offpiece_plan`;
CREATE TEMPORARY TABLE `psx_t1_offpiece_plan` (
  `item_entry` INT UNSIGNED NOT NULL,
  `source_entry` INT UNSIGNED NOT NULL,
  `gear_rank` TINYINT UNSIGNED NOT NULL,
  `slot_group` VARCHAR(16) NOT NULL,
  `archetype` VARCHAR(32) NOT NULL,
  `name` VARCHAR(128) NOT NULL,
  `stat_count` TINYINT UNSIGNED NOT NULL,
  `stat_type1` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `stat_value1` SMALLINT NOT NULL DEFAULT 0,
  `stat_type2` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `stat_value2` SMALLINT NOT NULL DEFAULT 0,
  `stat_type3` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `stat_value3` SMALLINT NOT NULL DEFAULT 0,
  `stat_type4` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `stat_value4` SMALLINT NOT NULL DEFAULT 0,
  `stat_type5` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `stat_value5` SMALLINT NOT NULL DEFAULT 0,
  `notes` VARCHAR(255) NULL,
  PRIMARY KEY (`item_entry`)
);

INSERT INTO `psx_t1_offpiece_plan`
(`item_entry`, `source_entry`, `gear_rank`, `slot_group`, `archetype`, `name`, `stat_count`,
 `stat_type1`, `stat_value1`, `stat_type2`, `stat_value2`, `stat_type3`, `stat_value3`, `stat_type4`, `stat_value4`, `stat_type5`, `stat_value5`, `notes`)
VALUES
(935001, 47060, 1, 'neck', 'physical_dps', 'Ashen Vanguard Choker', 4, 38, 38, 3, 24, 7, 28, 32, 18, 0, 0, 'Inspired by Charge of the Demon Lord.'),
(935002, 45517, 1, 'neck', 'physical_precision', 'Razorflame Pendant', 4, 38, 34, 3, 22, 31, 18, 32, 16, 0, 0, 'Inspired by Pendulum of Infinity.'),
(935003, 45485, 1, 'neck', 'tank', 'Basalt Bulwark Gorget', 4, 4, 22, 7, 36, 12, 18, 13, 14, 0, 0, 'Inspired by Bronze Pendant of the Vanir.'),
(935004, 45243, 1, 'neck', 'healer', 'Lifebinder Emberchain', 5, 45, 28, 5, 24, 7, 24, 6, 12, 43, 8, 'Inspired by Sapphire Amulet of Renewal.'),
(935005, 45133, 1, 'neck', 'caster_crit', 'Pyrelight Amulet', 4, 45, 30, 5, 24, 7, 22, 32, 16, 0, 0, 'Inspired by Pendant of Fiery Havoc.'),
(935006, 45443, 1, 'neck', 'caster_haste', 'Hourglass Collar', 4, 45, 28, 5, 24, 7, 22, 36, 14, 0, 0, 'Inspired by Charm of Meticulous Timing.'),
(935011, 47070, 1, 'ring', 'physical_dps', 'Bloodslag Band', 4, 38, 38, 3, 24, 7, 26, 32, 18, 0, 0, 'Inspired by Ring of Callous Aggression.'),
(935012, 45608, 1, 'ring', 'physical_precision', 'Quarrymark Signet', 4, 38, 34, 3, 22, 31, 18, 32, 16, 0, 0, 'Inspired by Brann''s Signet Ring.'),
(935013, 45471, 1, 'ring', 'tank', 'Wardstone Seal', 4, 4, 22, 7, 34, 12, 18, 13, 14, 0, 0, 'Inspired by Fate''s Clutch.'),
(935014, 47733, 1, 'ring', 'healer', 'Dawnmender Circle', 5, 45, 28, 5, 24, 7, 22, 6, 10, 43, 8, 'Inspired by Heartmender Circle.'),
(935015, 45614, 1, 'ring', 'caster_haste', 'Starcoal Loop', 4, 45, 28, 5, 24, 7, 22, 36, 14, 0, 0, 'Inspired by Starshine Circle.'),
(935016, 48001, 1, 'ring', 'caster_crit', 'Wildspark Band', 4, 45, 30, 5, 22, 31, 14, 32, 16, 0, 0, 'Inspired by Firestorm Band.'),
(935017, 47934, 1, 'ring', 'hunter_feral', 'Fangtrail Signet', 5, 3, 24, 7, 24, 38, 28, 44, 12, 31, 12, 'Inspired by Planestalker Signet.'),
(935018, 47252, 1, 'ring', 'strength_haste', 'Ragefire Seal', 4, 4, 22, 7, 26, 32, 16, 36, 14, 0, 0, 'Inspired by Ring of the Violent Temperament.'),
(935021, 50342, 1, 'trinket', 'physical_crit', 'Skull of the First Bruiser', 2, 32, 34, 38, 40, 0, 0, 0, 0, 0, 0, 'Inspired by Whispering Fanged Skull.'),
(935022, 45518, 1, 'trinket', 'caster_crit', 'Contained Spellcore', 2, 32, 28, 45, 32, 0, 0, 0, 0, 0, 0, 'Inspired by Flare of the Heavens.'),
(935023, 45535, 1, 'trinket', 'healer', 'Renewal Stone of the Chasm', 2, 45, 30, 43, 12, 0, 0, 0, 0, 0, 0, 'Inspired by Show of Faith.'),
(935024, 45158, 1, 'trinket', 'tank_stamina', 'Ironheart of Ragefire', 2, 7, 48, 12, 16, 0, 0, 0, 0, 0, 0, 'Inspired by Heart of Iron.'),
(935025, 45931, 1, 'trinket', 'armor_pen', 'Runestone of Broken Gates', 2, 44, 28, 38, 34, 0, 0, 0, 0, 0, 0, 'Inspired by Mjolnir Runestone.'),
(935026, 50260, 1, 'trinket', 'spirit_regen', 'Evercool Cinderflake', 2, 6, 20, 43, 14, 0, 0, 0, 0, 0, 0, 'Inspired by Ephemeral Snowflake.'),
(935027, 40257, 1, 'trinket', 'tank_avoidance', 'Defender''s Basalt Code', 2, 12, 22, 13, 18, 0, 0, 0, 0, 0, 0, 'Inspired by Defender''s Code.'),
(935028, 45609, 1, 'trinket', 'physical_haste', 'Talisman of Hot Blood', 2, 36, 26, 38, 36, 0, 0, 0, 0, 0, 0, 'Inspired by Comet''s Trail.');

DELETE FROM `item_template` WHERE `entry` BETWEEN 935001 AND 935099;

DROP TEMPORARY TABLE IF EXISTS `psx_t1_offpiece_items`;
CREATE TEMPORARY TABLE `psx_t1_offpiece_items` LIKE `item_template`;

INSERT INTO `psx_t1_offpiece_items`
SELECT `src`.*
  FROM `item_template` `src`
  JOIN `psx_t1_offpiece_plan` `plan` ON `plan`.`source_entry` = `src`.`entry`;

UPDATE `psx_t1_offpiece_items` `item`
JOIN `psx_t1_offpiece_plan` `plan` ON `plan`.`source_entry` = `item`.`entry`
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
       `item`.`StatsCount` = `plan`.`stat_count`,
       `item`.`stat_type1` = `plan`.`stat_type1`,
       `item`.`stat_value1` = `plan`.`stat_value1`,
       `item`.`stat_type2` = `plan`.`stat_type2`,
       `item`.`stat_value2` = `plan`.`stat_value2`,
       `item`.`stat_type3` = `plan`.`stat_type3`,
       `item`.`stat_value3` = `plan`.`stat_value3`,
       `item`.`stat_type4` = `plan`.`stat_type4`,
       `item`.`stat_value4` = `plan`.`stat_value4`,
       `item`.`stat_type5` = `plan`.`stat_type5`,
       `item`.`stat_value5` = `plan`.`stat_value5`,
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
       `item`.`description` = '',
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

INSERT INTO `item_template`
SELECT * FROM `psx_t1_offpiece_items`;

INSERT INTO `psx_tier1_offpiece_gear`
(`item_entry`, `source_entry`, `gear_rank`, `slot_group`, `archetype`, `name`, `notes`)
SELECT `item_entry`, `source_entry`, `gear_rank`, `slot_group`, `archetype`, `name`, `notes`
  FROM `psx_t1_offpiece_plan`;

DELETE FROM `npc_vendor` WHERE `entry` = @PSX_T1_OFFPIECE_VENDOR;
DELETE FROM `creature_template` WHERE `entry` = @PSX_T1_OFFPIECE_VENDOR;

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
 @PSX_T1_OFFPIECE_VENDOR, 0, 0, 0, 0, 0,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, 'GM Tier 1 Offpiece Vault', 'Cinderforged Review', 'Buy',
 `gossip_menu_id`, 80, 80, `exp`, 35, 128, `speed_walk`, `speed_run`, 1.15, 0,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, 0,
 0, 0, 0, 0, 0, 0, `AIName`,
 `MovementType`, `HoverHeight`, 1.0, 1.0, 1.0, 1.0,
 1.0, 0, 0, 1, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, '', 'psx_gm_tier1_offpiece_vault', 12340
FROM `creature_template`
WHERE `entry` = 43285;

INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`, `VerifiedBuild`)
SELECT
  @PSX_T1_OFFPIECE_VENDOR,
  ROW_NUMBER() OVER (
    ORDER BY FIELD(`slot_group`, 'neck', 'ring', 'trinket'), `archetype`, `item_entry`
  ) AS `slot`,
  `item_entry`,
  0,
  0,
  0,
  12340
FROM `psx_tier1_offpiece_gear`
WHERE `gear_rank` = 1;

DROP TEMPORARY TABLE IF EXISTS `psx_t1_offpiece_items`;
DROP TEMPORARY TABLE IF EXISTS `psx_t1_offpiece_plan`;
