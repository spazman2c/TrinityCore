-- GM-only inspection vendor for all Season 1 ranked Tier 1 reward armor.

SET @PSX_TIER1_GM_VENDOR := 920300;

DELETE FROM `npc_vendor` WHERE `entry` = @PSX_TIER1_GM_VENDOR;
DELETE FROM `creature_template` WHERE `entry` = @PSX_TIER1_GM_VENDOR;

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
 @PSX_TIER1_GM_VENDOR, 0, 0, 0, 0, 0,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, 'GM Tier 1 Armory', 'Ranked Tier 1 Inspection', 'Buy',
 `gossip_menu_id`, 80, 80, `exp`, 35, 128, `speed_walk`, `speed_run`, 1.15, 0,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, 0,
 0, 0, 0, 0, 0, 0, `AIName`,
 `MovementType`, `HoverHeight`, 1.0, 1.0, 1.0, 1.0,
 1.0, 0, 0, 1, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, '', 'psx_gm_tier1_armory', 12340
FROM `creature_template`
WHERE `entry` = 43285;

INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`, `VerifiedBuild`)
SELECT
  @PSX_TIER1_GM_VENDOR,
  ROW_NUMBER() OVER (
    ORDER BY `gear_rank`, `class_id`, `InventoryType`, `item_entry`
  ) AS `slot`,
  `item_entry`,
  0,
  0,
  0,
  12340
FROM `psx_tier1_ranked_gear`;
