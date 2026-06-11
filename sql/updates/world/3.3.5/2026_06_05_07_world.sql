-- Cinder Tiger custom mount spell and reward item.

DELETE FROM `spell_dbc` WHERE `Id` = 90001;
INSERT INTO `spell_dbc`
(`Id`, `Dispel`, `Mechanic`, `Attributes`, `AttributesEx`, `AttributesEx2`, `AttributesEx3`, `AttributesEx4`, `AttributesEx5`, `AttributesEx6`, `AttributesEx7`, `Stances`, `StancesNot`, `Targets`, `CastingTimeIndex`, `AuraInterruptFlags`, `ProcFlags`, `ProcChance`, `ProcCharges`, `MaxLevel`, `BaseLevel`, `SpellLevel`, `DurationIndex`, `RangeIndex`, `StackAmount`, `EquippedItemClass`, `EquippedItemSubClassMask`, `EquippedItemInventoryTypeMask`, `Effect1`, `Effect2`, `Effect3`, `EffectDieSides1`, `EffectDieSides2`, `EffectDieSides3`, `EffectRealPointsPerLevel1`, `EffectRealPointsPerLevel2`, `EffectRealPointsPerLevel3`, `EffectBasePoints1`, `EffectBasePoints2`, `EffectBasePoints3`, `EffectMechanic1`, `EffectMechanic2`, `EffectMechanic3`, `EffectImplicitTargetA1`, `EffectImplicitTargetA2`, `EffectImplicitTargetA3`, `EffectImplicitTargetB1`, `EffectImplicitTargetB2`, `EffectImplicitTargetB3`, `EffectRadiusIndex1`, `EffectRadiusIndex2`, `EffectRadiusIndex3`, `EffectApplyAuraName1`, `EffectApplyAuraName2`, `EffectApplyAuraName3`, `EffectAmplitude1`, `EffectAmplitude2`, `EffectAmplitude3`, `EffectMultipleValue1`, `EffectMultipleValue2`, `EffectMultipleValue3`, `EffectItemType1`, `EffectItemType2`, `EffectItemType3`, `EffectMiscValue1`, `EffectMiscValue2`, `EffectMiscValue3`, `EffectMiscValueB1`, `EffectMiscValueB2`, `EffectMiscValueB3`, `EffectTriggerSpell1`, `EffectTriggerSpell2`, `EffectTriggerSpell3`, `EffectSpellClassMaskA1`, `EffectSpellClassMaskA2`, `EffectSpellClassMaskA3`, `EffectSpellClassMaskB1`, `EffectSpellClassMaskB2`, `EffectSpellClassMaskB3`, `EffectSpellClassMaskC1`, `EffectSpellClassMaskC2`, `EffectSpellClassMaskC3`, `SpellName`, `MaxTargetLevel`, `SpellFamilyName`, `SpellFamilyFlags1`, `SpellFamilyFlags2`, `SpellFamilyFlags3`, `MaxAffectedTargets`, `DmgClass`, `PreventionType`, `DmgMultiplier1`, `DmgMultiplier2`, `DmgMultiplier3`, `AreaGroupId`, `SchoolMask`)
VALUES
(90001, 0, 21, 269844752, 0, 0, 536870912, 0, 0, 131072, 0, 0, 0, 0, 16, 0, 0, 101, 0, 0, 0, 1, 21, 1, 0, -1, 0, 0, 6, 6, 0, 0, 1, 0, 0.0, 0.0, 0.0, 0, 99, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 78, 32, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0, 0, 0, 43289, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Cinder Tiger', 0, 0, 0, 0, 0, 0, 0, 0, 1.0, 1.0, 1.0, 0, 1);

DELETE FROM `creature_template` WHERE `entry` = 43289;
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
SELECT 43289, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
       15290, `modelid2`, `modelid3`, `modelid4`, 'Cinder Tiger', `subname`, `IconName`, `gossip_menu_id`,
       `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `rank`,
       `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
       `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, 0,
       0, 0, `PetSpellDataId`, `VehicleId`, 0, 0, `AIName`,
       0, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`,
       `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
       `spell_school_immune_mask`, `flags_extra`, '', `StringId`, 12340
FROM `creature_template`
WHERE `entry` = 15104;

UPDATE `item_template`
SET `name` = 'Reins of the Cinder Tiger',
    `displayid` = 17607,
    `spellid_2` = 90001,
    `description` = 'Teaches you how to summon the Cinder Tiger.'
WHERE `entry` = 13653;

DELETE FROM `dl_reward_catalog_items`
WHERE `reward_id` IN (
  SELECT `reward_id`
  FROM `dl_reward_catalog`
  WHERE `season_id` = 1
    AND `item_entry` = 13653
    AND `reward_key` IN ('cinder_touched_spectral_tiger', 'cinder_tiger')
);

DELETE FROM `dl_reward_catalog`
WHERE `season_id` = 1
  AND `item_entry` = 13653
  AND `reward_key` IN ('cinder_touched_spectral_tiger', 'cinder_tiger');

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

INSERT INTO `dl_reward_catalog_items` (`reward_id`, `item_entry`, `quantity`, `description`)
SELECT `reward_id`, 13653, 1, 'Primary mount item'
FROM `dl_reward_catalog`
WHERE `season_id` = 1 AND `reward_key` = 'cinder_tiger';
