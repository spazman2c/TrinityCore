-- Private Server X Season 1 RFC: Oggleflint encounter hardening.
-- Keeps the live creature template pointed at the C++ cave-collapse encounter
-- and refreshes text used by the tuned mechanics.

UPDATE `creature_template`
   SET `AIName` = '',
       `ScriptName` = 'boss_ns_rfc_oggleflint',
       `modelid1` = 6530,
       `modelid2` = 0,
       `modelid3` = 0,
       `modelid4` = 0,
       `scale` = 2.0,
       `VerifiedBuild` = 12340
 WHERE `entry` = 11517;

UPDATE `creature`
   SET `modelid` = 0
 WHERE `id` = 11517;

DELETE FROM `creature_text` WHERE `CreatureID` = 11517;
INSERT INTO `creature_text`
(`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`)
VALUES
(11517, 0, 0, 'You hear that? The stone itself wants you buried!', 14, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint aggro'),
(11517, 1, 0, 'The roof breaks before I do!', 14, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint 70'),
(11517, 2, 0, 'Face me, then fall!', 14, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint 40'),
(11517, 3, 0, 'Every trogg in the chasm, to me!', 14, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint 20'),
(11517, 4, 0, 'Oggleflint raises his mace. Move from the frontal smash!', 41, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint Stonebreaker Combo'),
(11517, 5, 0, 'Loose stone falls from above. Keep moving!', 41, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint Falling Rubble'),
(11517, 6, 0, 'Troggs swarm the backline. Burn them down!', 41, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint Trogg Warcall');
