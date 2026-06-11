-- Private Server X Season 1 RFC: correct Taragaman ward lock to four anchors.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 2134900 AND 2134905;

UPDATE `creature_template`
SET `scale` = 2.0,
    `unit_flags` = `unit_flags` | 33620738
WHERE `entry` = 11520;

UPDATE `gameobject_template`
SET `name` = 'Taragaman Flame Ward',
    `IconName` = 'Interact',
    `castBarCaption` = 'Disable',
    `size` = 0.85,
    `ScriptName` = 'go_ns_rfc_taragaman_flame_ward'
WHERE `entry` = 244720;

INSERT INTO `gameobject`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
 `position_x`, `position_y`, `position_z`, `orientation`,
 `rotation0`, `rotation1`, `rotation2`, `rotation3`,
 `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(2134900, 244720, 389, 2437, 2437, 1, 1, -297.817566, 146.825577, -24.978935, 0.101703, 0, 0, SIN(0.101703 / 2), COS(0.101703 / 2), 300, 255, 1, '', 'psx_rfc_taragaman_ward_1', 12340),
(2134901, 244720, 389, 2437, 2437, 1, 1, -266.225220,  96.702690, -25.017607, 1.201256, 0, 0, SIN(1.201256 / 2), COS(1.201256 / 2), 300, 255, 1, '', 'psx_rfc_taragaman_ward_2', 12340),
(2134902, 244720, 389, 2437, 2437, 1, 1, -205.600000, 100.400000, -25.200000, 5.100000, 0, 0, SIN(5.100000 / 2), COS(5.100000 / 2), 300, 255, 1, '', 'psx_rfc_taragaman_ward_3', 12340),
(2134903, 244720, 389, 2437, 2437, 1, 1, -199.000000, 155.300000, -25.100000, 0.650000, 0, 0, SIN(0.650000 / 2), COS(0.650000 / 2), 300, 255, 1, '', 'psx_rfc_taragaman_ward_4', 12340);
