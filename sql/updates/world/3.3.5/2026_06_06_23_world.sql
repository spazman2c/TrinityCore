-- Private Server X Season 1 RFC: Taragaman Flame Ward room gate.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 2134900 AND 2134905;
DELETE FROM `gameobject_template` WHERE `entry` = 244720;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244720, 10, `displayId`, 'Taragaman Flame Ward', 'Interact', 'Disable', `unk1`, 0.85,
 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
 '', 'go_ns_rfc_taragaman_flame_ward', 'psx_rfc_taragaman_flame_ward', 12340
FROM `gameobject_template` WHERE `entry` = 244715;

INSERT INTO `gameobject`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
 `position_x`, `position_y`, `position_z`, `orientation`,
 `rotation0`, `rotation1`, `rotation2`, `rotation3`,
 `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(2134900, 244720, 389, 2437, 2437, 1, 1, -270.20,  96.10, -24.90, 4.25, 0, 0, SIN(4.25 / 2), COS(4.25 / 2), 300, 255, 1, '', 'psx_rfc_taragaman_ward_1', 12340),
(2134901, 244720, 389, 2437, 2437, 1, 1, -205.60, 100.40, -25.20, 5.10, 0, 0, SIN(5.10 / 2), COS(5.10 / 2), 300, 255, 1, '', 'psx_rfc_taragaman_ward_2', 12340),
(2134902, 244720, 389, 2437, 2437, 1, 1, -280.40, 148.10, -25.25, 3.05, 0, 0, SIN(3.05 / 2), COS(3.05 / 2), 300, 255, 1, '', 'psx_rfc_taragaman_ward_3', 12340),
(2134903, 244720, 389, 2437, 2437, 1, 1, -199.00, 155.30, -25.10, 0.65, 0, 0, SIN(0.65 / 2), COS(0.65 / 2), 300, 255, 1, '', 'psx_rfc_taragaman_ward_4', 12340),
(2134904, 244720, 389, 2437, 2437, 1, 1, -263.80, 112.10, -24.90, 3.85, 0, 0, SIN(3.85 / 2), COS(3.85 / 2), 300, 255, 1, '', 'psx_rfc_taragaman_ward_5', 12340),
(2134905, 244720, 389, 2437, 2437, 1, 1, -254.70, 146.10, -18.75, 4.28, 0, 0, SIN(4.28 / 2), COS(4.28 / 2), 300, 255, 1, '', 'psx_rfc_taragaman_ward_6', 12340);
