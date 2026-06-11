DELETE FROM `gameobject_overrides` WHERE `spawnId` IN (2134531, 2134556);
DELETE FROM `gameobject` WHERE `guid` = 2134531;

INSERT INTO `gameobject`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`,
 `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(2134531, 186859, 389, 2437, 2437, 1, 1, -0.204035, -16.312000, -18.097700, 5.391380,
 0, 0, -0.43127245, 0.90222174, 300, 255, 1, '', NULL, 0);

REPLACE INTO `gameobject_overrides` (`spawnId`, `faction`, `flags`) VALUES
(2134531, 0, 16);
