-- Private Server X Season 1 RFC visual overhaul.
-- This pass adds a toggleable cosmetic dressing layer only: no combat objects,
-- no doors, and no collision-dependent geometry.

CREATE TABLE IF NOT EXISTS `dl_dungeon_visual_sets` (
  `set_key` varchar(64) NOT NULL,
  `dungeon_id` int unsigned NOT NULL,
  `map_id` smallint unsigned NOT NULL,
  `name` varchar(120) NOT NULL,
  `enabled` tinyint unsigned NOT NULL DEFAULT 1,
  `notes` varchar(255) NULL,
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`set_key`),
  KEY `idx_dl_dungeon_visual_sets_dungeon` (`dungeon_id`, `enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `dl_dungeon_visual_placements` (
  `set_key` varchar(64) NOT NULL,
  `spawn_guid` int unsigned NOT NULL,
  `object_entry` int unsigned NOT NULL,
  `scene` varchar(64) NOT NULL,
  `visual_role` varchar(64) NOT NULL,
  `position_x` float NOT NULL,
  `position_y` float NOT NULL,
  `position_z` float NOT NULL,
  `orientation` float NOT NULL DEFAULT 0,
  `phase_mask` int unsigned NOT NULL DEFAULT 1,
  `enabled` tinyint unsigned NOT NULL DEFAULT 1,
  `notes` varchar(255) NULL,
  `created_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `updated_at` timestamp NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  PRIMARY KEY (`set_key`, `spawn_guid`),
  KEY `idx_dl_dungeon_visual_placements_spawn` (`spawn_guid`),
  CONSTRAINT `fk_dl_dungeon_visual_placements_set`
    FOREIGN KEY (`set_key`) REFERENCES `dl_dungeon_visual_sets` (`set_key`)
    ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

REPLACE INTO `dl_dungeon_visual_sets`
(`set_key`, `dungeon_id`, `map_id`, `name`, `enabled`, `notes`)
VALUES
('rfc_s1_visual_overhaul', 1001, 389, 'RFC Season 1 Visual Overhaul', 1,
 'Toggleable cosmetic dressing layer: lava fissures, ritual circles, smoke, banners, boss staging, and warning markers.');

DELETE FROM `gameobject` WHERE `StringId` LIKE 'psx_rfc_visual_%';
DELETE FROM `dl_dungeon_visual_placements` WHERE `set_key` = 'rfc_s1_visual_overhaul';
DELETE FROM `gameobject_template` WHERE `entry` BETWEEN 244700 AND 244719;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244700, `type`, `displayId`, 'PSX Lava Fissure', `IconName`, `castBarCaption`, `unk1`, 1.20,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_lava_fissure', 12340
FROM `gameobject_template` WHERE `entry` = 19409;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244701, `type`, `displayId`, 'PSX Lava Altar', `IconName`, `castBarCaption`, `unk1`, 0.95,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_lava_altar', 12340
FROM `gameobject_template` WHERE `entry` = 19405;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244702, `type`, `displayId`, 'PSX Lava Smoke Vent', `IconName`, `castBarCaption`, `unk1`, 1.35,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_lava_smoke', 12340
FROM `gameobject_template` WHERE `entry` = 19411;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244703, `type`, `displayId`, 'PSX Black Smoke Column', `IconName`, `castBarCaption`, `unk1`, 1.40,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_black_smoke', 12340
FROM `gameobject_template` WHERE `entry` = 965;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244704, `type`, `displayId`, 'PSX Big Flame Jet', `IconName`, `castBarCaption`, `unk1`, 0.85,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_big_flame', 12340
FROM `gameobject_template` WHERE `entry` = 1607;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244705, `type`, `displayId`, 'PSX Small Flame Jet', `IconName`, `castBarCaption`, `unk1`, 0.55,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_small_flame', 12340
FROM `gameobject_template` WHERE `entry` = 1603;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244706, `type`, `displayId`, 'PSX Ritual Circle', `IconName`, `castBarCaption`, `unk1`, 1.35,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_ritual_circle', 12340
FROM `gameobject_template` WHERE `entry` = 37097;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244707, `type`, `displayId`, 'PSX Trial Circle', `IconName`, `castBarCaption`, `unk1`, 1.75,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_trial_circle', 12340
FROM `gameobject_template` WHERE `entry` = 148998;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244708, `type`, `displayId`, 'PSX Warning Rune A', `IconName`, `castBarCaption`, `unk1`, 0.72,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_warning_rune_a', 12340
FROM `gameobject_template` WHERE `entry` = 170578;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244709, `type`, `displayId`, 'PSX Warning Rune B', `IconName`, `castBarCaption`, `unk1`, 0.72,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_warning_rune_b', 12340
FROM `gameobject_template` WHERE `entry` = 170582;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244710, `type`, `displayId`, 'PSX Smoke Brazier', `IconName`, `castBarCaption`, `unk1`, 1.00,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_smoke_brazier', 12340
FROM `gameobject_template` WHERE `entry` = 175289;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244711, `type`, `displayId`, 'PSX Fiery Brazier', `IconName`, `castBarCaption`, `unk1`, 0.90,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_fiery_brazier', 12340
FROM `gameobject_template` WHERE `entry` = 37089;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244712, `type`, `displayId`, 'PSX Horde War Banner', `IconName`, `castBarCaption`, `unk1`, 1.55,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_horde_banner', 12340
FROM `gameobject_template` WHERE `entry` = 181502;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244713, `type`, `displayId`, 'PSX Searing Blade Banner', `IconName`, `castBarCaption`, `unk1`, 1.20,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_searing_banner', 12340
FROM `gameobject_template` WHERE `entry` = 181505;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244714, `type`, `displayId`, 'PSX Red Ritual Crystal', `IconName`, `castBarCaption`, `unk1`, 0.45,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_red_crystal', 12340
FROM `gameobject_template` WHERE `entry` = 175524;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244715, `type`, `displayId`, 'PSX Red Power Pylon', `IconName`, `castBarCaption`, `unk1`, 0.70,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_red_pylon', 12340
FROM `gameobject_template` WHERE `entry` = 164660;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244716, `type`, `displayId`, 'PSX Bone Fire', `IconName`, `castBarCaption`, `unk1`, 0.90,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_bone_fire', 12340
FROM `gameobject_template` WHERE `entry` = 43118;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244717, `type`, `displayId`, 'PSX Demonic Crystal', `IconName`, `castBarCaption`, `unk1`, 0.75,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_demonic_crystal', 12340
FROM `gameobject_template` WHERE `entry` = 187120;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244718, `type`, `displayId`, 'PSX Blood Orb', `IconName`, `castBarCaption`, `unk1`, 0.60,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_blood_orb', 12340
FROM `gameobject_template` WHERE `entry` = 182024;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 244719, `type`, `displayId`, 'PSX Rune of the Defiler', `IconName`, `castBarCaption`, `unk1`, 1.15,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_rfc_defiler_rune', 12340
FROM `gameobject_template` WHERE `entry` = 153203;

DROP TEMPORARY TABLE IF EXISTS `psx_rfc_visual_spawn_plan`;
CREATE TEMPORARY TABLE `psx_rfc_visual_spawn_plan` (
  `guid` int unsigned NOT NULL PRIMARY KEY,
  `entry` int unsigned NOT NULL,
  `scene` varchar(64) NOT NULL,
  `role` varchar(64) NOT NULL,
  `x` float NOT NULL,
  `y` float NOT NULL,
  `z` float NOT NULL,
  `o` float NOT NULL,
  `note` varchar(255) NULL
) ENGINE=Memory;

INSERT INTO `psx_rfc_visual_spawn_plan`
(`guid`, `entry`, `scene`, `role`, `x`, `y`, `z`, `o`, `note`)
VALUES
-- Entrance staging: makes the keystone/gate read as an authored challenge start.
(2134800, 244712, 'entrance', 'banner', 6.10, -18.80, -18.18, 4.72, 'Left Horde banner at fire-gate threshold.'),
(2134801, 244712, 'entrance', 'banner', -1.85, -18.90, -18.18, 4.72, 'Right Horde banner at fire-gate threshold.'),
(2134802, 244711, 'entrance', 'brazier', 5.15, -12.35, -18.18, 4.72, 'Fire-lit keystone left.'),
(2134803, 244711, 'entrance', 'brazier', -0.95, -12.45, -18.18, 4.72, 'Fire-lit keystone right.'),
(2134804, 244703, 'entrance', 'smoke', 8.20, -20.20, -18.05, 4.72, 'Gate smoke plume.'),
(2134805, 244703, 'entrance', 'smoke', -3.80, -20.10, -18.05, 4.72, 'Gate smoke plume.'),
(2134806, 244708, 'entrance', 'warning_marker', 2.25, -9.75, -18.14, 4.72, 'Ground rune pointing at keystone.'),
(2134807, 244709, 'entrance', 'warning_marker', 2.15, -23.05, -18.14, 4.72, 'Ground rune before fire gate.'),

-- First corridor and molten river: frequent small vents sell heat without blocking the route.
(2134808, 244700, 'molten_corridor', 'lava_fissure', -19.20, -37.60, -20.35, 2.15, 'Lava fissure on first descent.'),
(2134809, 244702, 'molten_corridor', 'smoke', -21.40, -35.10, -20.15, 2.15, 'Smoke rising from first fissure.'),
(2134810, 244704, 'molten_corridor', 'fire_jet', -31.70, -44.20, -21.70, 2.80, 'Flame lick near molten elemental route.'),
(2134811, 244700, 'molten_corridor', 'lava_fissure', -39.90, -41.20, -21.70, 1.90, 'Second fissure beside molten pack.'),
(2134812, 244703, 'molten_corridor', 'smoke', -58.60, -27.30, -21.60, 2.60, 'Heavy smoke pocket before trogg route.'),
(2134813, 244705, 'molten_corridor', 'fire_jet', -72.40, -9.80, -21.15, 1.45, 'Small flame jet at bend.'),
(2134814, 244700, 'molten_corridor', 'lava_fissure', -94.60, 54.20, -17.95, 0.80, 'Hot crack beside molten patrol.'),
(2134815, 244702, 'molten_corridor', 'smoke', -111.30, 52.00, -18.60, 0.80, 'Smoke over molten patrol.'),

-- Trogg excavation: banners are absent here; it should feel rough, smoky, and unstable.
(2134816, 244716, 'trogg_excavation', 'bone_fire', -126.50, 32.40, -36.90, 3.35, 'Trogg campfire outside Oggleflint route.'),
(2134817, 244703, 'trogg_excavation', 'smoke', -131.50, 29.20, -37.20, 3.35, 'Trogg camp smoke.'),
(2134818, 244708, 'trogg_excavation', 'warning_marker', -142.20, 31.80, -38.30, 4.40, 'Frontal warning lane before Stonejaw.'),
(2134819, 244709, 'trogg_excavation', 'warning_marker', -150.80, 36.40, -38.55, 4.40, 'Frontal warning lane before Stonejaw.'),
(2134820, 244700, 'trogg_excavation', 'lava_fissure', -160.60, 28.80, -39.00, 2.05, 'Unstable edge near Oggleflint arena.'),
(2134821, 244704, 'trogg_excavation', 'fire_jet', -166.10, 31.90, -39.10, 2.05, 'Heat marker near Oggleflint arena.'),
(2134822, 244710, 'trogg_excavation', 'brazier', -151.80, 47.80, -38.75, 4.40, 'Smoke brazier behind Stonejaw.'),
(2134823, 244710, 'trogg_excavation', 'brazier', -141.20, 43.40, -38.75, 4.40, 'Smoke brazier near Oggleflint.'),
(2134824, 244708, 'oggleflint_arena', 'warning_marker', -147.55, 38.72, -38.65, 4.40, 'Oggleflint center danger marker.'),
(2134825, 244709, 'oggleflint_arena', 'warning_marker', -154.00, 44.60, -38.65, 4.40, 'Oggleflint reinforcement marker.'),
(2134826, 244709, 'oggleflint_arena', 'warning_marker', -139.60, 34.10, -38.65, 4.40, 'Oggleflint reinforcement marker.'),
(2134827, 244703, 'oggleflint_arena', 'smoke', -160.70, 50.40, -38.80, 4.40, 'Cave-in smoke.'),

-- Lava walk and Taragaman staging: warmer, brighter, and more ceremonial.
(2134828, 244700, 'lava_walk', 'lava_fissure', -198.60, 60.20, -13.86, 2.70, 'Fissure at lava bridge approach.'),
(2134829, 244704, 'lava_walk', 'fire_jet', -208.60, 55.85, -13.94, 2.70, 'Flame on lava bridge approach.'),
(2134830, 244711, 'lava_walk', 'brazier', -223.30, 78.20, -14.80, 3.15, 'Route brazier before Taragaman.'),
(2134831, 244711, 'lava_walk', 'brazier', -235.70, 92.70, -16.60, 3.45, 'Route brazier before Taragaman.'),
(2134832, 244700, 'taragaman_arena', 'lava_fissure', -251.90, 137.40, -18.85, 4.28, 'Taragaman left lava fissure.'),
(2134833, 244700, 'taragaman_arena', 'lava_fissure', -237.20, 158.90, -18.85, 1.15, 'Taragaman right lava fissure.'),
(2134834, 244701, 'taragaman_arena', 'boss_prop', -244.70, 150.10, -18.80, 4.28, 'Taragaman lava altar center.'),
(2134835, 244704, 'taragaman_arena', 'fire_jet', -259.20, 151.10, -18.70, 4.28, 'Taragaman flame wave marker.'),
(2134836, 244704, 'taragaman_arena', 'fire_jet', -231.60, 144.90, -18.70, 1.15, 'Taragaman flame wave marker.'),
(2134837, 244708, 'taragaman_arena', 'warning_marker', -244.70, 150.10, -18.62, 4.28, 'Taragaman soak center marker.'),
(2134838, 244709, 'taragaman_arena', 'warning_marker', -250.80, 156.90, -18.62, 4.28, 'Taragaman ring marker.'),
(2134839, 244709, 'taragaman_arena', 'warning_marker', -238.90, 143.10, -18.62, 4.28, 'Taragaman ring marker.'),
(2134840, 244703, 'taragaman_arena', 'smoke', -264.30, 159.70, -18.70, 4.28, 'Taragaman smoky edge.'),
(2134841, 244703, 'taragaman_arena', 'smoke', -228.60, 136.60, -18.70, 4.28, 'Taragaman smoky edge.'),

-- Searing Blade descent: establish cult ownership before Jergosh/Bazzalan.
(2134842, 244713, 'searing_blade_halls', 'banner', -300.20, 18.20, -46.85, 2.90, 'Searing Blade banner at lower tunnel.'),
(2134843, 244713, 'searing_blade_halls', 'banner', -278.30, 18.10, -49.30, 2.90, 'Searing Blade banner at lower tunnel.'),
(2134844, 244710, 'searing_blade_halls', 'brazier', -302.20, 25.80, -46.90, 2.90, 'Purple brazier for cult pack.'),
(2134845, 244710, 'searing_blade_halls', 'brazier', -284.40, 13.20, -49.20, 2.90, 'Purple brazier for cult pack.'),
(2134846, 244717, 'searing_blade_halls', 'crystal', -319.80, 70.30, -29.50, 3.60, 'Demonic crystal at first cult ritual.'),
(2134847, 244706, 'searing_blade_halls', 'ritual_circle', -322.40, 74.80, -29.30, 3.60, 'Cult ritual circle.'),
(2134848, 244719, 'searing_blade_halls', 'warning_marker', -332.70, 95.10, -20.50, 3.85, 'Defiler rune on path.'),
(2134849, 244710, 'searing_blade_halls', 'brazier', -344.10, 109.60, -17.40, 3.85, 'Purple brazier on route.'),
(2134850, 244713, 'searing_blade_halls', 'banner', -356.80, 122.70, -10.20, 4.05, 'Banner before Bazzalan fork.'),
(2134851, 244703, 'searing_blade_halls', 'smoke', -364.20, 131.30, -4.70, 4.05, 'Smoke before upper assassin path.'),

-- Bazzalan arena: smoke, decoy markers, and poison/spread readable pads.
(2134852, 244707, 'bazzalan_arena', 'ritual_circle', -384.90, 146.05, 7.92, 2.51, 'Bazzalan central trial circle.'),
(2134853, 244703, 'bazzalan_arena', 'smoke', -394.30, 137.10, 7.90, 2.51, 'Bazzalan vanish smoke left.'),
(2134854, 244703, 'bazzalan_arena', 'smoke', -374.10, 154.80, 7.90, 2.51, 'Bazzalan vanish smoke right.'),
(2134855, 244708, 'bazzalan_arena', 'warning_marker', -392.60, 145.20, 7.95, 2.51, 'Bazzalan spread marker.'),
(2134856, 244709, 'bazzalan_arena', 'warning_marker', -377.60, 139.20, 7.95, 2.51, 'Bazzalan spread marker.'),
(2134857, 244709, 'bazzalan_arena', 'warning_marker', -383.70, 157.80, 7.95, 2.51, 'Bazzalan spread marker.'),
(2134858, 244718, 'bazzalan_arena', 'boss_prop', -389.20, 151.40, 7.95, 2.51, 'Blood orb for poison ritual.'),
(2134859, 244710, 'bazzalan_arena', 'brazier', -398.60, 151.80, 7.85, 2.51, 'Bazzalan purple brazier.'),
(2134860, 244710, 'bazzalan_arena', 'brazier', -371.30, 136.30, 7.85, 2.51, 'Bazzalan purple brazier.'),

-- Jergosh arena: the most ritual-heavy room, with pylons and interrupt markers.
(2134861, 244706, 'jergosh_arena', 'ritual_circle', -376.80, 209.20, -21.70, 5.92, 'Jergosh center ritual circle.'),
(2134862, 244707, 'jergosh_arena', 'ritual_circle', -384.80, 213.25, -21.70, 5.92, 'Riftcaller trial circle.'),
(2134863, 244715, 'jergosh_arena', 'pylon', -366.80, 201.30, -21.65, 5.92, 'Ritual pylon northwest.'),
(2134864, 244715, 'jergosh_arena', 'pylon', -386.70, 199.10, -21.65, 5.92, 'Ritual pylon northeast.'),
(2134865, 244715, 'jergosh_arena', 'pylon', -365.60, 219.10, -21.65, 5.92, 'Ritual pylon southwest.'),
(2134866, 244715, 'jergosh_arena', 'pylon', -393.20, 218.70, -21.65, 5.92, 'Ritual pylon southeast.'),
(2134867, 244719, 'jergosh_arena', 'warning_marker', -376.10, 198.90, -21.60, 5.92, 'Interrupt window floor rune.'),
(2134868, 244719, 'jergosh_arena', 'warning_marker', -374.80, 220.60, -21.60, 5.92, 'Spread warning floor rune.'),
(2134869, 244713, 'jergosh_arena', 'banner', -398.80, 207.80, -21.60, 5.92, 'Searing Blade banner behind Jergosh.'),
(2134870, 244713, 'jergosh_arena', 'banner', -359.20, 208.50, -21.60, 5.92, 'Searing Blade banner opposite Jergosh.'),
(2134871, 244703, 'jergosh_arena', 'smoke', -400.60, 222.40, -21.60, 5.92, 'Void smoke edge.'),
(2134872, 244703, 'jergosh_arena', 'smoke', -354.20, 195.60, -21.60, 5.92, 'Void smoke edge.'),

-- Final read: connects both cult wings and gives the back half a finished route language.
(2134873, 244711, 'final_halls', 'brazier', -396.80, 234.10, -23.80, 5.92, 'Final hall brazier.'),
(2134874, 244711, 'final_halls', 'brazier', -360.90, 237.50, -24.00, 5.92, 'Final hall brazier.'),
(2134875, 244717, 'final_halls', 'crystal', -403.20, 252.30, -25.20, 5.92, 'Demonic crystal near final packs.'),
(2134876, 244717, 'final_halls', 'crystal', -374.50, 258.20, -25.20, 5.92, 'Demonic crystal near final packs.'),
(2134877, 244707, 'final_halls', 'ritual_circle', -386.40, 252.60, -25.10, 5.92, 'Final ritual staging.'),
(2134878, 244703, 'final_halls', 'smoke', -411.70, 265.10, -25.40, 5.92, 'Back wall smoke.'),
(2134879, 244703, 'final_halls', 'smoke', -372.10, 264.80, -25.40, 5.92, 'Back wall smoke.');

INSERT INTO `gameobject`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
 `position_x`, `position_y`, `position_z`, `orientation`,
 `rotation0`, `rotation1`, `rotation2`, `rotation3`,
 `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT
  `guid`, `entry`, 389, 2437, 2437, 1, 1,
  `x`, `y`, `z`, `o`,
  0, 0, SIN(`o` / 2), COS(`o` / 2),
  300, 100, 1, '', CONCAT('psx_rfc_visual_', `scene`), 12340
FROM `psx_rfc_visual_spawn_plan`;

INSERT INTO `dl_dungeon_visual_placements`
(`set_key`, `spawn_guid`, `object_entry`, `scene`, `visual_role`,
 `position_x`, `position_y`, `position_z`, `orientation`, `phase_mask`, `enabled`, `notes`)
SELECT
  'rfc_s1_visual_overhaul', `guid`, `entry`, `scene`, `role`,
  `x`, `y`, `z`, `o`, 1, 1, `note`
FROM `psx_rfc_visual_spawn_plan`;

DROP TEMPORARY TABLE IF EXISTS `psx_rfc_visual_spawn_plan`;

-- Toggle helpers:
--   Disable this cosmetic layer:
--     UPDATE gameobject g JOIN dl_dungeon_visual_placements p ON p.spawn_guid = g.guid
--       SET g.phaseMask = 0, p.enabled = 0
--       WHERE p.set_key = 'rfc_s1_visual_overhaul';
--     UPDATE dl_dungeon_visual_sets SET enabled = 0 WHERE set_key = 'rfc_s1_visual_overhaul';
--
--   Re-enable this cosmetic layer:
--     UPDATE gameobject g JOIN dl_dungeon_visual_placements p ON p.spawn_guid = g.guid
--       SET g.phaseMask = p.phase_mask, p.enabled = 1
--       WHERE p.set_key = 'rfc_s1_visual_overhaul';
--     UPDATE dl_dungeon_visual_sets SET enabled = 1 WHERE set_key = 'rfc_s1_visual_overhaul';
