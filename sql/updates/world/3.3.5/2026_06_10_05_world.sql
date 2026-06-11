-- Private Server X: Training Hall capstone damage dummy lane.
-- Adds ten RFC key-level dummies backed by the live dl_capstones multipliers.

UPDATE `npc_text`
   SET `text0_0` = 'Welcome to the Training Hall, $n.$B$BStart with the Advisor and Guide, then save a role with the Queue Steward. Try the role station, use the Capstone Trial dummy lane for +1 through +10 damage checks, open Dungeon Finder, queue for your first group, and clear Ragefire Chasm.$B$BThe realm remembers your role per character, so once you set it here the rest of the dungeon platform can use it.',
       `VerifiedBuild` = 12340
 WHERE `ID` = 910010;

DELETE FROM `creature`
 WHERE `guid` BETWEEN 1022910 AND 1022919
    OR `id` BETWEEN 43296 AND 43305;

DELETE FROM `creature_template`
 WHERE `entry` BETWEEN 43296 AND 43305;

INSERT INTO `creature_template`
(`entry`, `modelid1`, `modelid2`, `modelid3`, `modelid4`, `name`, `subname`, `IconName`, `gossip_menu_id`,
 `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `rank`,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`, `pickpocketloot`,
 `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`, `MovementType`,
 `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `ExperienceModifier`,
 `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`, `spell_school_immune_mask`,
 `flags_extra`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(43296, 3019, 0, 0, 0, 'Capstone Trial Dummy +1',  'RFC Key +1 / HP x1.000',  '', 0, 60, 60, 0, 14, 0, 1, 1.14286, 0.86, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1, 300, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 'npc_training_hall_key_dummy', '', 12340),
(43297, 3019, 0, 0, 0, 'Capstone Trial Dummy +2',  'RFC Key +2 / HP x1.040',  '', 0, 60, 60, 0, 14, 0, 1, 1.14286, 0.91, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1, 312, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 'npc_training_hall_key_dummy', '', 12340),
(43298, 3019, 0, 0, 0, 'Capstone Trial Dummy +3',  'RFC Key +3 / HP x1.090',  '', 0, 60, 60, 0, 14, 0, 1, 1.14286, 0.96, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1, 327, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 'npc_training_hall_key_dummy', '', 12340),
(43299, 3019, 0, 0, 0, 'Capstone Trial Dummy +4',  'RFC Key +4 / HP x1.150',  '', 0, 60, 60, 0, 14, 0, 1, 1.14286, 1.01, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1, 345, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 'npc_training_hall_key_dummy', '', 12340),
(43300, 3019, 0, 0, 0, 'Capstone Trial Dummy +5',  'RFC Key +5 / HP x1.220',  '', 0, 60, 60, 0, 14, 0, 1, 1.14286, 1.06, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1, 366, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 'npc_training_hall_key_dummy', '', 12340),
(43301, 3019, 0, 0, 0, 'Capstone Trial Dummy +6',  'RFC Key +6 / HP x1.300',  '', 0, 60, 60, 0, 14, 0, 1, 1.14286, 1.11, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1, 390, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 'npc_training_hall_key_dummy', '', 12340),
(43302, 3019, 0, 0, 0, 'Capstone Trial Dummy +7',  'RFC Key +7 / HP x1.390',  '', 0, 60, 60, 0, 14, 0, 1, 1.14286, 1.16, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1, 417, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 'npc_training_hall_key_dummy', '', 12340),
(43303, 3019, 0, 0, 0, 'Capstone Trial Dummy +8',  'RFC Key +8 / HP x1.490',  '', 0, 60, 60, 0, 14, 0, 1, 1.14286, 1.21, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1, 447, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 'npc_training_hall_key_dummy', '', 12340),
(43304, 3019, 0, 0, 0, 'Capstone Trial Dummy +9',  'RFC Key +9 / HP x1.600',  '', 0, 60, 60, 0, 14, 0, 1, 1.14286, 1.26, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1, 480, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 'npc_training_hall_key_dummy', '', 12340),
(43305, 3019, 0, 0, 0, 'Capstone Trial Dummy +10', 'RFC Key +10 / HP x1.720', '', 0, 60, 60, 0, 14, 0, 1, 1.14286, 1.31, 0, 0, 2000, 2000, 1, 1, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, '', 0, 1, 516, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 'npc_training_hall_key_dummy', '', 12340);

INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `modelid`, `equipment_id`,
 `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
 `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`,
 `dynamicflags`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(1022910, 43296, 1, 14, 14, 1, 1, 0, 0, 2182.000000, -5232.000000, 251.285000, 3.820000, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(1022911, 43297, 1, 14, 14, 1, 1, 0, 0, 2186.250000, -5234.050000, 251.285000, 3.820000, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(1022912, 43298, 1, 14, 14, 1, 1, 0, 0, 2190.500000, -5236.100000, 251.285000, 3.820000, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(1022913, 43299, 1, 14, 14, 1, 1, 0, 0, 2194.750000, -5238.150000, 251.285000, 3.820000, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(1022914, 43300, 1, 14, 14, 1, 1, 0, 0, 2199.000000, -5240.200000, 251.285000, 3.820000, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(1022915, 43301, 1, 14, 14, 1, 1, 0, 0, 2183.200000, -5247.650000, 251.285000, 3.820000, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(1022916, 43302, 1, 14, 14, 1, 1, 0, 0, 2187.450000, -5249.700000, 251.285000, 3.820000, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(1022917, 43303, 1, 14, 14, 1, 1, 0, 0, 2191.700000, -5251.750000, 251.285000, 3.820000, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(1022918, 43304, 1, 14, 14, 1, 1, 0, 0, 2195.950000, -5253.800000, 251.285000, 3.820000, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(1022919, 43305, 1, 14, 14, 1, 1, 0, 0, 2200.200000, -5255.850000, 251.285000, 3.820000, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340);
