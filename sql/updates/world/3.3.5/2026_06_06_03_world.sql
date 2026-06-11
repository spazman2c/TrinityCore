-- Season 1 RFC enhancement pass: named lieutenant minibosses for route pacing.
DELETE FROM `creature` WHERE `map` = 389 AND `id` IN (43310, 43311, 43312);
DELETE FROM `creature_template` WHERE `entry` IN (43310, 43311, 43312);

INSERT INTO `creature_template`
(`entry`, `modelid1`, `name`, `subname`, `gossip_menu_id`, `minlevel`, `maxlevel`, `faction`, `npcflag`,
 `speed_walk`, `speed_run`, `scale`, `BaseAttackTime`, `RangeAttackTime`, `unit_class`, `unit_flags`, `type`,
 `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `ExperienceModifier`, `RegenHealth`,
 `flags_extra`, `ScriptName`, `VerifiedBuild`)
SELECT 43310, `modelid1`, 'Stonejaw Breaker', 'Ragefire Lieutenant', 0, 62, 62, 14, 0,
       `speed_walk`, `speed_run`, 1.25, 2000, 2000, 1, `unit_flags`, `type`,
       10.0, 1.0, 1.2, 1.8, 1.0, 1, `flags_extra`, 'npc_ns_rfc_stonejaw_breaker', 12340
FROM `creature_template` WHERE `entry` = 11318 LIMIT 1;

INSERT INTO `creature_template`
(`entry`, `modelid1`, `name`, `subname`, `gossip_menu_id`, `minlevel`, `maxlevel`, `faction`, `npcflag`,
 `speed_walk`, `speed_run`, `scale`, `BaseAttackTime`, `RangeAttackTime`, `unit_class`, `unit_flags`, `type`,
 `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `ExperienceModifier`, `RegenHealth`,
 `flags_extra`, `ScriptName`, `VerifiedBuild`)
SELECT 43311, `modelid1`, 'Emberlash Pyromancer', 'Ragefire Lieutenant', 0, 62, 62, 14, 0,
       `speed_walk`, `speed_run`, 1.10, 2000, 2000, 2, `unit_flags`, `type`,
       8.0, 8.0, 1.0, 1.55, 1.0, 1, `flags_extra`, 'npc_ns_rfc_emberlash_pyromancer', 12340
FROM `creature_template` WHERE `entry` = 11319 LIMIT 1;

INSERT INTO `creature_template`
(`entry`, `modelid1`, `name`, `subname`, `gossip_menu_id`, `minlevel`, `maxlevel`, `faction`, `npcflag`,
 `speed_walk`, `speed_run`, `scale`, `BaseAttackTime`, `RangeAttackTime`, `unit_class`, `unit_flags`, `type`,
 `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `ExperienceModifier`, `RegenHealth`,
 `flags_extra`, `ScriptName`, `VerifiedBuild`)
SELECT 43312, `modelid1`, 'Searing Blade Riftcaller', 'Ragefire Lieutenant', 0, 62, 62, 14, 0,
       `speed_walk`, `speed_run`, 1.10, 2000, 2000, 2, `unit_flags`, `type`,
       8.5, 10.0, 1.0, 1.6, 1.0, 1, `flags_extra`, 'npc_ns_rfc_riftcaller', 12340
FROM `creature_template` WHERE `entry` = 11324 LIMIT 1;

INSERT INTO `creature`
(`id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `modelid`, `equipment_id`,
 `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
 `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`,
 `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 43310, 389, 2437, 2437, 1, 1, 0, 0,
       `position_x` - 8.0, `position_y` + 5.0, `position_z`, `orientation`, 300, 0,
       0, 1, 0, 0, 0, 0, 0, '', NULL, 12340
FROM `creature` WHERE `map` = 389 AND `id` = 11517 LIMIT 1;

INSERT INTO `creature`
(`id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `modelid`, `equipment_id`,
 `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
 `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`,
 `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 43311, 389, 2437, 2437, 1, 1, 0, 0,
       `position_x` - 10.0, `position_y` - 4.0, `position_z`, `orientation`, 300, 0,
       0, 1, 0, 0, 0, 0, 0, '', NULL, 12340
FROM `creature` WHERE `map` = 389 AND `id` = 11520 LIMIT 1;

INSERT INTO `creature`
(`id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `modelid`, `equipment_id`,
 `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
 `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`,
 `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 43312, 389, 2437, 2437, 1, 1, 0, 0,
       `position_x` - 8.0, `position_y` + 4.0, `position_z`, `orientation`, 300, 0,
       0, 1, 0, 0, 0, 0, 0, '', NULL, 12340
FROM `creature` WHERE `map` = 389 AND `id` = 11518 LIMIT 1;

REPLACE INTO `dl_dungeon_enemy_forces`
(`dungeon_id`, `creature_entry`, `force_value`, `enabled`, `notes`)
VALUES
(1001, 43310, 5, 1, 'Stonejaw Breaker lieutenant: tank knockback and trogg reinforcement check.'),
(1001, 43311, 5, 1, 'Emberlash Pyromancer lieutenant: fire movement and molten add check.'),
(1001, 43312, 5, 1, 'Searing Blade Riftcaller lieutenant: interrupt and add-control check.');
