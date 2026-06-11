-- Replace the temporary Dungeon Challenge creature workflow with a fixed RFC keystone object.
DELETE FROM `creature` WHERE `id` = 43286 AND `map` = 389;
DELETE FROM `creature_template` WHERE `entry` = 43286;

DELETE FROM `gameobject` WHERE `guid` = 2134532;
DELETE FROM `gameobject_template` WHERE `entry` = 244606;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`,
 `Data10`, `Data11`, `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`,
 `Data20`, `Data21`, `Data22`, `Data23`, `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(244606, 10, 8365, 'Dungeon Keystone', 'Interact', '', '', 1.20,
 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
 0, 0, 0, 1, 0, 0, 1, 0, 1, 0,
 0, 0, 0, 0, '', 'go_dungeon_challenge_keystone', NULL, 12340);

INSERT INTO `gameobject`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
 `position_x`, `position_y`, `position_z`, `orientation`,
 `rotation0`, `rotation1`, `rotation2`, `rotation3`,
 `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(2134532, 244606, 389, 2437, 2437, 1, 1,
 2.144678, -13.900000, -18.181616, 4.728135,
 0, 0, -0.70151787, 0.71265187,
 120, 255, 1, '', NULL, 12340);
