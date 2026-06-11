-- Cinder Sigil cosmetic vendor and first Season 1 mount reward.

DELETE FROM `item_template` WHERE `entry` = 13653;
INSERT INTO `item_template`
SELECT
  13653,
  `class`,
  `subclass`,
  `SoundOverrideSubclass`,
  'Reins of the Cinder Tiger',
  17607,
  4,
  `Flags`,
  `FlagsExtra`,
  `BuyCount`,
  0,
  0,
  `InventoryType`,
  `AllowableClass`,
  `AllowableRace`,
  60,
  60,
  `RequiredSkill`,
  `RequiredSkillRank`,
  `requiredspell`,
  `requiredhonorrank`,
  `RequiredCityRank`,
  `RequiredReputationFaction`,
  `RequiredReputationRank`,
  1,
  `stackable`,
  `ContainerSlots`,
  `StatsCount`,
  `stat_type1`, `stat_value1`, `stat_type2`, `stat_value2`, `stat_type3`, `stat_value3`, `stat_type4`, `stat_value4`, `stat_type5`, `stat_value5`,
  `stat_type6`, `stat_value6`, `stat_type7`, `stat_value7`, `stat_type8`, `stat_value8`, `stat_type9`, `stat_value9`, `stat_type10`, `stat_value10`,
  `ScalingStatDistribution`,
  `ScalingStatValue`,
  `dmg_min1`, `dmg_max1`, `dmg_type1`, `dmg_min2`, `dmg_max2`, `dmg_type2`,
  `armor`, `holy_res`, `fire_res`, `nature_res`, `frost_res`, `shadow_res`, `arcane_res`,
  `delay`, `ammo_type`, `RangedModRange`,
  `spellid_1`, `spelltrigger_1`, `spellcharges_1`, `spellppmRate_1`, `spellcooldown_1`, `spellcategory_1`, `spellcategorycooldown_1`,
  90001, `spelltrigger_2`, `spellcharges_2`, `spellppmRate_2`, `spellcooldown_2`, `spellcategory_2`, `spellcategorycooldown_2`,
  `spellid_3`, `spelltrigger_3`, `spellcharges_3`, `spellppmRate_3`, `spellcooldown_3`, `spellcategory_3`, `spellcategorycooldown_3`,
  `spellid_4`, `spelltrigger_4`, `spellcharges_4`, `spellppmRate_4`, `spellcooldown_4`, `spellcategory_4`, `spellcategorycooldown_4`,
  `spellid_5`, `spelltrigger_5`, `spellcharges_5`, `spellppmRate_5`, `spellcooldown_5`, `spellcategory_5`, `spellcategorycooldown_5`,
  1,
  'Teaches you how to summon the Cinder Tiger.',
  `PageText`,
  `LanguageID`,
  `PageMaterial`,
  `startquest`,
  `lockid`,
  `Material`,
  `sheath`,
  `RandomProperty`,
  `RandomSuffix`,
  `block`,
  `itemset`,
  `MaxDurability`,
  `area`,
  `Map`,
  `BagFamily`,
  `TotemCategory`,
  `socketColor_1`, `socketContent_1`, `socketColor_2`, `socketContent_2`, `socketColor_3`, `socketContent_3`,
  `socketBonus`,
  `GemProperties`,
  `RequiredDisenchantSkill`,
  `ArmorDamageModifier`,
  `duration`,
  `ItemLimitCategory`,
  `HolidayId`,
  '',
  `DisenchantID`,
  `FoodType`,
  `minMoneyLoot`,
  `maxMoneyLoot`,
  `flagsCustom`,
  12340
FROM `item_template`
WHERE `entry` = 49284;

DELETE FROM `creature` WHERE `guid` = 1022708;
DELETE FROM `creature_template` WHERE `entry` = 43288;
INSERT INTO `creature_template`
(`entry`, `modelid1`, `name`, `subname`, `gossip_menu_id`, `minlevel`, `maxlevel`, `faction`, `npcflag`,
 `speed_walk`, `speed_run`, `scale`, `BaseAttackTime`, `RangeAttackTime`, `unit_class`, `unit_flags`,
 `type`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `ExperienceModifier`,
 `RegenHealth`, `flags_extra`, `ScriptName`, `VerifiedBuild`)
VALUES
(43288, 28641, 'Cindralis the Ember Broker', 'Cinder Sigil Rewards', 0, 60, 60, 35, 1,
 1, 1.14286, 0.70, 2000, 2000, 1, 768,
 7, 1, 1, 1, 1, 1,
 1, 2, 'npc_cinder_sigil_vendor', 12340);

INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `modelid`, `equipment_id`,
 `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
 `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`,
 `dynamicflags`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(1022708, 43288, 0, 12, 12, 1, 1, 0, 0,
 -8200.200000, -153.450000, 235.702042, 2.104000, 300, 0,
 0, 1, 0, 0, 1, 768,
 0, '', NULL, 12340);

INSERT INTO `dl_reward_catalog`
(`season_id`, `reward_key`, `name`, `description`, `reward_type`, `item_entry`, `quantity`, `currency_key`, `currency_cost`, `required_league_id`, `required_rating`, `claim_limit_per_account`, `enabled`)
VALUES
(1, 'cinder_tiger', 'Reins of the Cinder Tiger', 'A cosmetic Season 1 mount purchased with Cinder Sigils.', 'mount', 13653, 1, 'cinder_sigil', 200, NULL, 0, 1, 1)
ON DUPLICATE KEY UPDATE
  `name` = VALUES(`name`),
  `description` = VALUES(`description`),
  `reward_type` = VALUES(`reward_type`),
  `item_entry` = VALUES(`item_entry`),
  `quantity` = VALUES(`quantity`),
  `currency_key` = VALUES(`currency_key`),
  `currency_cost` = VALUES(`currency_cost`),
  `claim_limit_per_account` = VALUES(`claim_limit_per_account`),
  `enabled` = VALUES(`enabled`);

DELETE FROM `dl_reward_catalog_items`
WHERE `item_entry` = 13653
  AND `reward_id` IN (SELECT `reward_id` FROM `dl_reward_catalog` WHERE `season_id` = 1 AND `reward_key` = 'cinder_tiger');

INSERT INTO `dl_reward_catalog_items` (`reward_id`, `item_entry`, `quantity`, `description`)
SELECT `reward_id`, 13653, 1, 'Primary mount item'
FROM `dl_reward_catalog`
WHERE `season_id` = 1 AND `reward_key` = 'cinder_tiger';
