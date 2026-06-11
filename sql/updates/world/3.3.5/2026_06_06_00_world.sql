-- Private Server X first-run Training Hall.
-- Centered at map 1, Durotar: X 2161.190430 Y -5219.129395 Z 251.284897 O 2.302065.

DELETE FROM `creature` WHERE `guid` BETWEEN 1022800 AND 1022811;
DELETE FROM `creature_template` WHERE `entry` BETWEEN 43290 AND 43295;
DELETE FROM `npc_text` WHERE `ID` = 910010;

INSERT INTO `npc_text` (`ID`, `text0_0`, `Probability0`, `VerifiedBuild`) VALUES
(910010, 'Welcome to the Training Hall, $n.$B$BThis is your first-session checklist: choose a role, try the role station, open Dungeon Finder, queue for your first group, and clear Ragefire Chasm.$B$BThe realm remembers your role per character, so once you set it here the rest of the dungeon platform can use it.', 1, 12340);

INSERT INTO `creature_template`
(`entry`, `modelid1`, `name`, `subname`, `gossip_menu_id`, `minlevel`, `maxlevel`, `faction`, `npcflag`,
 `speed_walk`, `speed_run`, `scale`, `BaseAttackTime`, `RangeAttackTime`, `unit_class`, `unit_flags`,
 `type`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `ExperienceModifier`,
 `RegenHealth`, `flags_extra`, `ScriptName`, `VerifiedBuild`)
VALUES
(43290, 12672, 'Training Hall Guide', 'First-Run Onboarding', 0, 60, 60, 35, 1,
 1, 1.14286, 1.00, 2000, 2000, 1, 768,
 7, 1, 1, 1, 1, 1,
 1, 2, 'npc_training_hall_guide', 12340),
(43291, 1470, 'Queue Steward', 'Dungeon Finder', 0, 60, 60, 35, 1,
 1, 1.14286, 1.00, 2000, 2000, 1, 768,
 7, 1, 1, 1, 1, 1,
 1, 2, 'npc_training_hall_guide', 12340),
(43292, 28641, 'Shieldbearer Dummy', 'Tank Check', 0, 60, 60, 14, 0,
 1, 1.14286, 1.15, 2000, 2000, 1, 0,
 7, 40, 1, 1, 0.15, 1,
 0, 0, 'npc_training_hall_dummy', 12340),
(43293, 28641, 'Casting Dummy', 'Interrupt Check', 0, 60, 60, 14, 0,
 1, 1.14286, 1.05, 2000, 2000, 2, 0,
 7, 32, 8, 1, 0.20, 1,
 0, 0, 'npc_training_hall_dummy', 12340),
(43294, 1470, 'Wounded Trainee', 'Healer Check', 0, 60, 60, 35, 1,
 1, 1.14286, 0.90, 2000, 2000, 1, 768,
 7, 12, 1, 1, 1, 1,
 0, 2, 'npc_training_hall_healer_patient', 12340),
(43295, 1470, 'Hall Attendant', 'Private Server X', 0, 60, 60, 35, 0,
 1, 1.14286, 0.85, 2000, 2000, 1, 768,
 7, 1, 1, 1, 1, 1,
 1, 2, '', 12340);

INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `modelid`, `equipment_id`,
 `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
 `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`,
 `dynamicflags`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(1022800, 43290, 1, 14, 14, 1, 1, 0, 0,
 2161.190430, -5219.129395, 251.284897, 2.302065, 300, 0,
 0, 1, 0, 0, 1, 768,
 0, '', NULL, 12340),
(1022801, 43291, 1, 14, 14, 1, 1, 0, 0,
 2164.900000, -5222.350000, 251.410000, 2.460000, 300, 0,
 0, 1, 0, 0, 1, 768,
 0, '', NULL, 12340),
(1022802, 43292, 1, 14, 14, 1, 1, 0, 0,
 2153.950000, -5216.750000, 251.310000, 5.420000, 300, 0,
 0, 1, 0, 0, 0, 0,
 0, '', NULL, 12340),
(1022803, 43292, 1, 14, 14, 1, 1, 0, 0,
 2151.600000, -5219.600000, 251.360000, 5.610000, 300, 0,
 0, 1, 0, 0, 0, 0,
 0, '', NULL, 12340),
(1022804, 43293, 1, 14, 14, 1, 1, 0, 0,
 2168.050000, -5214.300000, 251.380000, 3.720000, 300, 0,
 0, 1, 0, 0, 0, 0,
 0, '', NULL, 12340),
(1022805, 43293, 1, 14, 14, 1, 1, 0, 0,
 2170.100000, -5217.050000, 251.420000, 3.900000, 300, 0,
 0, 1, 0, 0, 0, 0,
 0, '', NULL, 12340),
(1022806, 43294, 1, 14, 14, 1, 1, 0, 0,
 2158.550000, -5225.800000, 251.520000, 1.980000, 300, 0,
 0, 1, 0, 0, 1, 768,
 0, '', NULL, 12340),
(1022807, 43294, 1, 14, 14, 1, 1, 0, 0,
 2161.000000, -5227.250000, 251.580000, 2.210000, 300, 0,
 0, 1, 0, 0, 1, 768,
 0, '', NULL, 12340),
(1022808, 43295, 1, 14, 14, 1, 1, 0, 0,
 2156.750000, -5212.600000, 251.170000, 5.050000, 300, 0,
 0, 1, 0, 0, 0, 768,
 0, '', NULL, 12340),
(1022809, 43295, 1, 14, 14, 1, 1, 0, 0,
 2167.650000, -5226.000000, 251.620000, 2.810000, 300, 0,
 0, 1, 0, 0, 0, 768,
 0, '', NULL, 12340),
(1022810, 43295, 1, 14, 14, 1, 1, 0, 0,
 2150.700000, -5223.400000, 251.500000, 0.720000, 300, 0,
 0, 1, 0, 0, 0, 768,
 0, '', NULL, 12340),
(1022811, 43295, 1, 14, 14, 1, 1, 0, 0,
 2171.800000, -5211.500000, 251.240000, 3.940000, 300, 0,
 0, 1, 0, 0, 0, 768,
 0, '', NULL, 12340);
