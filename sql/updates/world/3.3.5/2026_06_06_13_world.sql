-- Season 1 ranked Tier 1 armor sets.
-- Rank 1 comes from key tier 0, Rank 10 comes from key tier 9+.
-- Entries:
--   Rank 1:  925101-925198
--   Rank 10: 934101-934198

DROP TABLE IF EXISTS `psx_tier1_ranked_gear`;
CREATE TABLE `psx_tier1_ranked_gear` (
  `item_entry` INT UNSIGNED NOT NULL PRIMARY KEY,
  `base_entry` INT UNSIGNED NOT NULL,
  `class_id` TINYINT UNSIGNED NOT NULL,
  `key_tier` TINYINT UNSIGNED NOT NULL,
  `gear_rank` TINYINT UNSIGNED NOT NULL,
  `set_name` VARCHAR(64) NOT NULL,
  `InventoryType` TINYINT UNSIGNED NOT NULL,
  `stat_multiplier` DECIMAL(6,3) NOT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  KEY `idx_psx_tier1_ranked_gear_class_rank` (`class_id`, `gear_rank`),
  KEY `idx_psx_tier1_ranked_gear_key_tier` (`key_tier`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

DROP TEMPORARY TABLE IF EXISTS `psx_tier1_base`;
CREATE TEMPORARY TABLE `psx_tier1_base` AS
SELECT
  `src`.*,
  REGEXP_REPLACE(`src`.`name`, ' \\(Rank [0-9]+\\)$', '') AS `base_name`,
  CASE
    WHEN `src`.`entry` BETWEEN 914101 AND 914108 THEN 8
    WHEN `src`.`entry` BETWEEN 914111 AND 914118 THEN 5
    WHEN `src`.`entry` BETWEEN 914121 AND 914128 THEN 9
    WHEN `src`.`entry` BETWEEN 914131 AND 914138 THEN 4
    WHEN `src`.`entry` BETWEEN 914141 AND 914148 THEN 11
    WHEN `src`.`entry` BETWEEN 914151 AND 914158 THEN 3
    WHEN `src`.`entry` BETWEEN 914161 AND 914168 THEN 7
    WHEN `src`.`entry` BETWEEN 914171 AND 914178 THEN 2
    WHEN `src`.`entry` BETWEEN 914181 AND 914188 THEN 1
    WHEN `src`.`entry` BETWEEN 914191 AND 914198 THEN 6
    ELSE 0
  END AS `class_id`,
  CASE
    WHEN `src`.`entry` BETWEEN 914101 AND 914108 THEN 'Emberglass Arcanum'
    WHEN `src`.`entry` BETWEEN 914111 AND 914118 THEN 'Dawnmender''s Prophecy'
    WHEN `src`.`entry` BETWEEN 914121 AND 914128 THEN 'Ashbound Felheart'
    WHEN `src`.`entry` BETWEEN 914131 AND 914138 THEN 'Nightcinder Veil'
    WHEN `src`.`entry` BETWEEN 914141 AND 914148 THEN 'Wildfire Cenarion'
    WHEN `src`.`entry` BETWEEN 914151 AND 914158 THEN 'Cinderstalker''s Pursuit'
    WHEN `src`.`entry` BETWEEN 914161 AND 914168 THEN 'Stormcinder Earthfury'
    WHEN `src`.`entry` BETWEEN 914171 AND 914178 THEN 'Oathflame Lawbringer'
    WHEN `src`.`entry` BETWEEN 914181 AND 914188 THEN 'Ironbrand Might'
    WHEN `src`.`entry` BETWEEN 914191 AND 914198 THEN 'Ebon Ashguard'
    ELSE 'Unknown'
  END AS `set_name`
FROM `item_template` `src`
WHERE `src`.`entry` BETWEEN 914101 AND 914198
  AND `src`.`InventoryType` IN (1, 3, 5, 6, 7, 8, 9, 10, 20);

DROP TEMPORARY TABLE IF EXISTS `psx_tier1_ranks`;
CREATE TEMPORARY TABLE `psx_tier1_ranks` (
  `gear_rank` TINYINT UNSIGNED NOT NULL PRIMARY KEY,
  `key_tier` TINYINT UNSIGNED NOT NULL,
  `stat_multiplier` DECIMAL(6,3) NOT NULL
) ENGINE=MEMORY;

INSERT INTO `psx_tier1_ranks` (`gear_rank`, `key_tier`, `stat_multiplier`) VALUES
(1, 0, 1.000),
(2, 1, 1.070),
(3, 2, 1.145),
(4, 3, 1.225),
(5, 4, 1.311),
(6, 5, 1.403),
(7, 6, 1.501),
(8, 7, 1.606),
(9, 8, 1.718),
(10, 9, 1.838);

DROP TEMPORARY TABLE IF EXISTS `psx_tier1_ranked_items`;
CREATE TEMPORARY TABLE `psx_tier1_ranked_items` LIKE `item_template`;

INSERT INTO `psx_tier1_ranked_items`
SELECT
  925000 + ((`rank`.`gear_rank` - 1) * 1000) + (`base`.`entry` - 914000) AS `entry`,
  `base`.`class`,
  `base`.`subclass`,
  `base`.`SoundOverrideSubclass`,
  CONCAT(`base`.`base_name`, ' (Rank ', `rank`.`gear_rank`, ')') AS `name`,
  `base`.`displayid`,
  4 AS `Quality`,
  `base`.`Flags`,
  `base`.`FlagsExtra`,
  `base`.`BuyCount`,
  0 AS `BuyPrice`,
  0 AS `SellPrice`,
  `base`.`InventoryType`,
  `base`.`AllowableClass`,
  `base`.`AllowableRace`,
  GREATEST(60, 60 + ((`rank`.`gear_rank` - 1) * 2)) AS `ItemLevel`,
  60 AS `RequiredLevel`,
  `base`.`RequiredSkill`,
  `base`.`RequiredSkillRank`,
  `base`.`requiredspell`,
  `base`.`requiredhonorrank`,
  `base`.`RequiredCityRank`,
  `base`.`RequiredReputationFaction`,
  `base`.`RequiredReputationRank`,
  `base`.`maxcount`,
  `base`.`stackable`,
  `base`.`ContainerSlots`,
  `base`.`StatsCount`,
  `base`.`stat_type1`,
  CAST(ROUND(`base`.`stat_value1` * `rank`.`stat_multiplier`) AS SIGNED) AS `stat_value1`,
  `base`.`stat_type2`,
  CAST(ROUND(`base`.`stat_value2` * `rank`.`stat_multiplier`) AS SIGNED) AS `stat_value2`,
  `base`.`stat_type3`,
  CAST(ROUND(`base`.`stat_value3` * `rank`.`stat_multiplier`) AS SIGNED) AS `stat_value3`,
  `base`.`stat_type4`,
  CAST(ROUND(`base`.`stat_value4` * `rank`.`stat_multiplier`) AS SIGNED) AS `stat_value4`,
  `base`.`stat_type5`,
  CAST(ROUND(`base`.`stat_value5` * `rank`.`stat_multiplier`) AS SIGNED) AS `stat_value5`,
  `base`.`stat_type6`,
  CAST(ROUND(`base`.`stat_value6` * `rank`.`stat_multiplier`) AS SIGNED) AS `stat_value6`,
  `base`.`stat_type7`,
  CAST(ROUND(`base`.`stat_value7` * `rank`.`stat_multiplier`) AS SIGNED) AS `stat_value7`,
  `base`.`stat_type8`,
  CAST(ROUND(`base`.`stat_value8` * `rank`.`stat_multiplier`) AS SIGNED) AS `stat_value8`,
  `base`.`stat_type9`,
  CAST(ROUND(`base`.`stat_value9` * `rank`.`stat_multiplier`) AS SIGNED) AS `stat_value9`,
  `base`.`stat_type10`,
  CAST(ROUND(`base`.`stat_value10` * `rank`.`stat_multiplier`) AS SIGNED) AS `stat_value10`,
  `base`.`ScalingStatDistribution`,
  `base`.`ScalingStatValue`,
  ROUND(`base`.`dmg_min1` * `rank`.`stat_multiplier`, 2) AS `dmg_min1`,
  ROUND(`base`.`dmg_max1` * `rank`.`stat_multiplier`, 2) AS `dmg_max1`,
  `base`.`dmg_type1`,
  ROUND(`base`.`dmg_min2` * `rank`.`stat_multiplier`, 2) AS `dmg_min2`,
  ROUND(`base`.`dmg_max2` * `rank`.`stat_multiplier`, 2) AS `dmg_max2`,
  `base`.`dmg_type2`,
  CAST(ROUND(`base`.`armor` * `rank`.`stat_multiplier`) AS UNSIGNED) AS `armor`,
  CAST(ROUND(`base`.`holy_res` * `rank`.`stat_multiplier`) AS UNSIGNED) AS `holy_res`,
  CAST(ROUND(`base`.`fire_res` * `rank`.`stat_multiplier`) AS UNSIGNED) AS `fire_res`,
  CAST(ROUND(`base`.`nature_res` * `rank`.`stat_multiplier`) AS UNSIGNED) AS `nature_res`,
  CAST(ROUND(`base`.`frost_res` * `rank`.`stat_multiplier`) AS UNSIGNED) AS `frost_res`,
  CAST(ROUND(`base`.`shadow_res` * `rank`.`stat_multiplier`) AS UNSIGNED) AS `shadow_res`,
  CAST(ROUND(`base`.`arcane_res` * `rank`.`stat_multiplier`) AS UNSIGNED) AS `arcane_res`,
  `base`.`delay`,
  `base`.`ammo_type`,
  `base`.`RangedModRange`,
  `base`.`spellid_1`,
  `base`.`spelltrigger_1`,
  `base`.`spellcharges_1`,
  `base`.`spellppmRate_1`,
  `base`.`spellcooldown_1`,
  `base`.`spellcategory_1`,
  `base`.`spellcategorycooldown_1`,
  `base`.`spellid_2`,
  `base`.`spelltrigger_2`,
  `base`.`spellcharges_2`,
  `base`.`spellppmRate_2`,
  `base`.`spellcooldown_2`,
  `base`.`spellcategory_2`,
  `base`.`spellcategorycooldown_2`,
  `base`.`spellid_3`,
  `base`.`spelltrigger_3`,
  `base`.`spellcharges_3`,
  `base`.`spellppmRate_3`,
  `base`.`spellcooldown_3`,
  `base`.`spellcategory_3`,
  `base`.`spellcategorycooldown_3`,
  `base`.`spellid_4`,
  `base`.`spelltrigger_4`,
  `base`.`spellcharges_4`,
  `base`.`spellppmRate_4`,
  `base`.`spellcooldown_4`,
  `base`.`spellcategory_4`,
  `base`.`spellcategorycooldown_4`,
  `base`.`spellid_5`,
  `base`.`spelltrigger_5`,
  `base`.`spellcharges_5`,
  `base`.`spellppmRate_5`,
  `base`.`spellcooldown_5`,
  `base`.`spellcategory_5`,
  `base`.`spellcategorycooldown_5`,
  1 AS `bonding`,
  CONCAT('Private Server X Season 1 ranked Tier 1 reward. ', `base`.`set_name`, ' - Rank ', `rank`.`gear_rank`, ' from key tier ', `rank`.`key_tier`, '.') AS `description`,
  `base`.`PageText`,
  `base`.`LanguageID`,
  `base`.`PageMaterial`,
  `base`.`startquest`,
  `base`.`lockid`,
  `base`.`Material`,
  `base`.`sheath`,
  `base`.`RandomProperty`,
  `base`.`RandomSuffix`,
  CAST(ROUND(`base`.`block` * `rank`.`stat_multiplier`) AS UNSIGNED) AS `block`,
  `base`.`itemset`,
  `base`.`MaxDurability`,
  `base`.`area`,
  `base`.`Map`,
  `base`.`BagFamily`,
  `base`.`TotemCategory`,
  `base`.`socketColor_1`,
  `base`.`socketContent_1`,
  `base`.`socketColor_2`,
  `base`.`socketContent_2`,
  `base`.`socketColor_3`,
  `base`.`socketContent_3`,
  `base`.`socketBonus`,
  `base`.`GemProperties`,
  `base`.`RequiredDisenchantSkill`,
  `base`.`ArmorDamageModifier`,
  `base`.`duration`,
  `base`.`ItemLimitCategory`,
  `base`.`HolidayId`,
  `base`.`ScriptName`,
  `base`.`DisenchantID`,
  `base`.`FoodType`,
  `base`.`minMoneyLoot`,
  `base`.`maxMoneyLoot`,
  `base`.`flagsCustom`,
  12340 AS `VerifiedBuild`
FROM `psx_tier1_base` `base`
CROSS JOIN `psx_tier1_ranks` `rank`
WHERE `base`.`class_id` <> 0;

DELETE FROM `item_template`
 WHERE `entry` BETWEEN 925101 AND 934198;

INSERT INTO `item_template`
SELECT * FROM `psx_tier1_ranked_items`;

INSERT INTO `psx_tier1_ranked_gear`
(`item_entry`, `base_entry`, `class_id`, `key_tier`, `gear_rank`, `set_name`, `InventoryType`, `stat_multiplier`)
SELECT
  925000 + ((`rank`.`gear_rank` - 1) * 1000) + (`base`.`entry` - 914000) AS `item_entry`,
  `base`.`entry`,
  `base`.`class_id`,
  `rank`.`key_tier`,
  `rank`.`gear_rank`,
  `base`.`set_name`,
  `base`.`InventoryType`,
  `rank`.`stat_multiplier`
FROM `psx_tier1_base` `base`
CROSS JOIN `psx_tier1_ranks` `rank`
WHERE `base`.`class_id` <> 0;

DROP TEMPORARY TABLE IF EXISTS `psx_tier1_ranked_items`;
DROP TEMPORARY TABLE IF EXISTS `psx_tier1_ranks`;
DROP TEMPORARY TABLE IF EXISTS `psx_tier1_base`;
