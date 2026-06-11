-- RFC communication, capstone route tuning, and molten spawn restoration.

DELETE FROM `creature` WHERE `map` = 389 AND `id` = 43313;
INSERT INTO `creature`
(`id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `modelid`, `equipment_id`,
 `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
 `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`,
 `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(43313, 389, 2437, 2437, 1, 1, 0, 0, -36.4604, -42.0863, -21.773, 0, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(43313, 389, 2437, 2437, 1, 1, 0, 0, -94.604, 54.1892, -17.9829, 0, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(43313, 389, 2437, 2437, 1, 1, 0, 0, -111.344, 52.0495, -18.6906, 0, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(43313, 389, 2437, 2437, 1, 1, 0, 0, -252.09, 7.15975, -50.0273, 0, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(43313, 389, 2437, 2437, 1, 1, 0, 0, -208.558, 55.8574, -13.9447, 0, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(43313, 389, 2437, 2437, 1, 1, 0, 0, -124.161, 63.9612, -21.2143, 0, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(43313, 389, 2437, 2437, 1, 1, 0, 0, -176.654, 75.2942, -21.8957, 0, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(43313, 389, 2437, 2437, 1, 1, 0, 0, -198.621, 60.1696, -13.8611, 0, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(43313, 389, 2437, 2437, 1, 1, 0, 0, -144.941, 79.1501, -20.9783, 0, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(43313, 389, 2437, 2437, 1, 1, 0, 0, -278.198, 18.2246, -49.3821, 0, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(43313, 389, 2437, 2437, 1, 1, 0, 0, -302.194, 18.9868, -46.9241, 0, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(43313, 389, 2437, 2437, 1, 1, 0, 0, -132.714, 90.1284, -20.8777, 0, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340),
(43313, 389, 2437, 2437, 1, 1, 0, 0, -230.875, 64.4422, -14.2265, 0, 300, 0, 0, 1, 0, 0, 0, 0, 0, '', NULL, 12340);

DELETE FROM `creature_text` WHERE `CreatureID` IN (11517, 11518, 11519, 11520, 43310, 43311, 43312);
INSERT INTO `creature_text`
(`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`)
VALUES
(11517, 0, 0, 'You hear that? The stone itself wants you buried!', 14, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint aggro'),
(11517, 1, 0, 'The roof breaks before I do!', 14, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint 70'),
(11517, 2, 0, 'Face me, then fall!', 14, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint 40'),
(11517, 3, 0, 'Every trogg in the chasm, to me!', 14, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint 20'),
(11517, 4, 0, 'Oggleflint raises his mace. Move from the frontal smash!', 41, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint frontal'),
(11517, 5, 0, 'Loose stone falls from above. Keep moving!', 41, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint rocks'),
(11517, 6, 0, 'Troggs swarm the backline. Burn them down!', 41, 0, 100, 0, 0, 0, 0, 3, 'Oggleflint adds'),

(11520, 0, 0, 'The chasm hungers, and I feed it heroes.', 14, 0, 100, 0, 0, 0, 0, 3, 'Taragaman aggro'),
(11520, 1, 0, 'Run. The fire has your scent.', 14, 0, 100, 0, 0, 0, 0, 3, 'Taragaman 70'),
(11520, 2, 0, 'Stand together, or burn alone!', 14, 0, 100, 0, 0, 0, 0, 3, 'Taragaman 40'),
(11520, 3, 0, 'Everything burns now!', 14, 0, 100, 0, 0, 0, 0, 3, 'Taragaman 20'),
(11520, 4, 0, 'An expanding fire ring erupts. Move out!', 41, 0, 100, 0, 0, 0, 0, 3, 'Taragaman ring'),
(11520, 5, 0, 'Molten heat gathers on the group. Soak together!', 41, 0, 100, 0, 0, 0, 0, 3, 'Taragaman soak'),
(11520, 6, 0, 'Fel flame rolls across the platform!', 41, 0, 100, 0, 0, 0, 0, 3, 'Taragaman waves'),

(11518, 0, 0, 'The Searing Blade writes your names in shadow.', 14, 0, 100, 0, 0, 0, 0, 3, 'Jergosh aggro'),
(11518, 1, 0, 'The ritual anchors are set.', 14, 0, 100, 0, 0, 0, 0, 3, 'Jergosh 70'),
(11518, 2, 0, 'Chains for the reckless. Spread!', 14, 0, 100, 0, 0, 0, 0, 3, 'Jergosh 40'),
(11518, 3, 0, 'The breach opens. Servants, through!', 14, 0, 100, 0, 0, 0, 0, 3, 'Jergosh 20'),
(11518, 4, 0, 'Shadow chains bind two players. Spread!', 41, 0, 100, 0, 0, 0, 0, 3, 'Jergosh chains'),
(11518, 5, 0, 'A ritual begins. Interrupt or kill the servants!', 41, 0, 100, 0, 0, 0, 0, 3, 'Jergosh ritual'),
(11518, 6, 0, 'A void breach opens beneath Jergosh!', 41, 0, 100, 0, 0, 0, 0, 3, 'Jergosh breach'),

(11519, 0, 0, 'Breathe deep. The poison works faster that way.', 14, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan aggro'),
(11519, 1, 0, 'Venom will choose for me.', 14, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan 70'),
(11519, 2, 0, 'Smoke hides the blade.', 14, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan 40'),
(11519, 3, 0, 'Every shadow has my knife.', 14, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan 20'),
(11519, 4, 0, 'Venom blooms. Cleanse or spread!', 41, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan venom'),
(11519, 5, 0, 'Bazzalan vanishes into smoke. Watch your back!', 41, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan vanish'),
(11519, 6, 0, 'False blades rush from the dark. Kill the decoys!', 41, 0, 100, 0, 0, 0, 0, 3, 'Bazzalan decoys'),

(43310, 0, 0, 'Stonejaw holds this tunnel!', 14, 0, 100, 0, 0, 0, 0, 0, 'Stonejaw aggro'),
(43310, 2, 0, 'Stonejaw hardens his stance. Watch the cleave!', 41, 0, 100, 0, 0, 0, 0, 0, 'Stonejaw 40'),
(43310, 3, 0, 'Stonejaw starts a cave-in. Adds incoming!', 41, 0, 100, 0, 0, 0, 0, 0, 'Stonejaw 20'),
(43310, 4, 0, 'Stonejaw raises both fists for a tank knockback!', 41, 0, 100, 0, 0, 0, 0, 0, 'Stonejaw knockback'),
(43310, 5, 0, 'Trogg reinforcements rush the tunnel!', 41, 0, 100, 0, 0, 0, 0, 0, 'Stonejaw adds'),

(43311, 0, 0, 'The lava answers me.', 14, 0, 100, 0, 0, 0, 0, 0, 'Emberlash aggro'),
(43311, 3, 0, 'The lava is loose!', 41, 0, 100, 0, 0, 0, 0, 0, 'Emberlash 20'),
(43311, 4, 0, 'A fire ring expands. Move out!', 41, 0, 100, 0, 0, 0, 0, 0, 'Emberlash ring'),
(43311, 5, 0, 'Molten guards climb from the chasm!', 41, 0, 100, 0, 0, 0, 0, 0, 'Emberlash adds'),

(43312, 0, 0, 'The rift opens for the worthy.', 14, 0, 100, 0, 0, 0, 0, 0, 'Riftcaller aggro'),
(43312, 3, 0, 'The breach tears wide!', 41, 0, 100, 0, 0, 0, 0, 0, 'Riftcaller 20'),
(43312, 4, 0, 'Shadow chains mark a player. Spread!', 41, 0, 100, 0, 0, 0, 0, 0, 'Riftcaller chains'),
(43312, 5, 0, 'Searing Blade servants answer the rift!', 41, 0, 100, 0, 0, 0, 0, 0, 'Riftcaller adds');

UPDATE `dl_dungeons`
SET `creature_kill_count_required` = 145,
    `notes` = 'Season 1 opening dungeon reworked as a level 60 five-player mini-raid. Completion requires 145 weighted enemy forces and all four bosses. Star windows: 18/24/30 minutes.'
WHERE `dungeon_id` = 1001;

UPDATE `dl_capstones`
SET `creature_kill_count_required` = 145
WHERE `season_id` = 1
  AND `dungeon_id` = 1001
  AND `tier` BETWEEN 1 AND 10;
