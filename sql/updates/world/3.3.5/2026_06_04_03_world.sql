DELETE FROM `creature_template` WHERE `entry` = 43286;
INSERT INTO `creature_template`
(`entry`, `modelid1`, `name`, `subname`, `gossip_menu_id`, `minlevel`, `maxlevel`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `BaseAttackTime`, `RangeAttackTime`, `unit_class`, `unit_flags`, `type`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `ExperienceModifier`, `RegenHealth`, `flags_extra`, `ScriptName`, `VerifiedBuild`)
VALUES
(43286, 1470, 'Dungeon Challenge', 'Private Server X', 0, 80, 80, 35, 1, 1, 1.14286, 1, 2000, 2000, 1, 768, 7, 1, 1, 1, 1, 1, 1, 2, 'npc_dungeon_challenge_controller', 0);

DELETE FROM `npc_text` WHERE `ID` = 43286;
INSERT INTO `npc_text` (`ID`, `text0_0`, `Probability0`, `VerifiedBuild`) VALUES
(43286, 'Dungeon Challenge active. Ready up to lower the fire gate and start the scored timer.', 1, 0);
