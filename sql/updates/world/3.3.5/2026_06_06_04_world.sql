-- Give RFC molten elementals a fresh custom entry so clients do not show stale
-- cached stock-name data as "Unknown". Do not delete existing 43313 spawns here:
-- this update may be replayed after the original 11321 spawns have already
-- been migrated.
DELETE FROM `creature_template` WHERE `entry` = 43313;

INSERT INTO `creature_template`
(`entry`, `modelid1`, `name`, `subname`, `gossip_menu_id`, `minlevel`, `maxlevel`, `faction`, `npcflag`,
 `speed_walk`, `speed_run`, `scale`, `BaseAttackTime`, `RangeAttackTime`, `unit_class`, `unit_flags`, `type`,
 `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `ExperienceModifier`, `RegenHealth`,
 `flags_extra`, `ScriptName`, `VerifiedBuild`)
SELECT 43313, `modelid1`, 'Molten Elemental', '', 0, `minlevel`, `maxlevel`, `faction`, `npcflag`,
       `speed_walk`, `speed_run`, `scale`, `BaseAttackTime`, `RangeAttackTime`, `unit_class`, `unit_flags`, `type`,
       `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `ExperienceModifier`, `RegenHealth`,
       `flags_extra`, 'npc_ns_rfc_borer_elemental', 12340
FROM `creature_template`
WHERE `entry` = 11321
LIMIT 1;

UPDATE `creature`
SET `id` = 43313
WHERE `map` = 389
  AND `id` = 11321;

REPLACE INTO `dl_dungeon_enemy_forces`
(`dungeon_id`, `creature_entry`, `force_value`, `enabled`, `notes`)
VALUES
(1001, 43313, 1, 1, 'Molten Elemental: custom RFC fire hazard entry to avoid stale client Unknown names.');
