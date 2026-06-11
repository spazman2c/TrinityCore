--
-- Private Server X starting-zone wall fix.
-- 180322 remains the GM-visible Ghost Gate. This entry is an invisible,
-- non-interactive collision layer cloned onto the same placements so normal
-- players collide client-side without server-side rubber-banding.
--

DELETE FROM `gameobject` WHERE `id` = 244608;
DELETE FROM `gameobject_template` WHERE `entry` = 244608;

INSERT INTO `gameobject_template` (
    `entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
    `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`,
    `Data8`, `Data9`, `Data10`, `Data11`, `Data12`, `Data13`, `Data14`, `Data15`,
    `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
    `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`
)
SELECT
    244608, `type`, `displayId`, 'Private Server X Invisible Wall Collision',
    `IconName`, `castBarCaption`, `unk1`, 2,
    `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`,
    `Data8`, `Data9`, `Data10`, `Data11`, `Data12`, `Data13`, `Data14`, `Data15`,
    `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
    `AIName`, '', 'psx_invisible_wall_collision', `VerifiedBuild`
FROM `gameobject_template`
WHERE `entry` = 194323;

INSERT INTO `gameobject` (
    `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
    `position_x`, `position_y`, `position_z`, `orientation`,
    `rotation0`, `rotation1`, `rotation2`, `rotation3`,
    `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`
)
SELECT
    244608, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
    `position_x`, `position_y`, `position_z`, `orientation`,
    `rotation0`, `rotation1`, `rotation2`, `rotation3`,
    `spawntimesecs`, `animprogress`, `state`, '', 'psx_invisible_wall_collision', `VerifiedBuild`
FROM `gameobject`
WHERE `id` = 180322;
