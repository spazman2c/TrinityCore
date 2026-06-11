-- Private Server X travel portals for Starting Zone, Training Hall, and RFC.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 2134651 AND 2134654;
DELETE FROM `gameobject_template` WHERE `entry` IN (244609, 244610, 244611);

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`,
 `Data10`, `Data11`, `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`,
 `Data20`, `Data21`, `Data22`, `Data23`, `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(244609, 10, 1327, 'Portal to Starting Zone', 'Interact', '', '', 2.00,
 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
 0, 0, 0, 1, 0, 0, 1, 0, 1, 0,
 0, 0, 0, 0, '', 'go_private_server_x_travel_portal', 'psx_portal_starting_zone', 12340),
(244610, 10, 1327, 'Portal to Training Hall', 'Interact', '', '', 2.00,
 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
 0, 0, 0, 1, 0, 0, 1, 0, 1, 0,
 0, 0, 0, 0, '', 'go_private_server_x_travel_portal', 'psx_portal_training_hall', 12340),
(244611, 10, 1327, 'Portal to Ragefire Chasm', 'Interact', '', '', 2.00,
 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
 0, 0, 0, 1, 0, 0, 1, 0, 1, 0,
 0, 0, 0, 0, '', 'go_private_server_x_travel_portal', 'psx_portal_rfc', 12340);

INSERT INTO `gameobject`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
 `position_x`, `position_y`, `position_z`, `orientation`,
 `rotation0`, `rotation1`, `rotation2`, `rotation3`,
 `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
-- Starting zone travel hub.
(2134651, 244610, 0, 12, 12, 1, 1,
 -8228.600000, -128.900000, 235.710000, 5.250000,
 0, 0, 0.493920, -0.869507,
 120, 255, 1, '', 'psx_portal_training_hall_start_hub', 12340),
(2134652, 244611, 0, 12, 12, 1, 1,
 -8219.900000, -129.250000, 235.705000, 4.520000,
 0, 0, 0.771753, -0.635923,
 120, 255, 1, '', 'psx_portal_rfc_start_hub', 12340),
-- Return portal in the live Training Hall.
(2134653, 244609, 1, 14, 14, 1, 1,
 2173.350000, -5232.600000, 251.285000, 2.400000,
 0, 0, 0.932039, 0.362358,
 120, 255, 1, '', 'psx_portal_start_training_hall', 12340),
-- Return portal outside RFC.
(2134654, 244609, 1, 14, 14, 1, 1,
 1808.500000, -4405.250000, -18.040000, 2.010000,
 0, 0, 0.844162, 0.536088,
 120, 255, 1, '', 'psx_portal_start_rfc', 12340);
