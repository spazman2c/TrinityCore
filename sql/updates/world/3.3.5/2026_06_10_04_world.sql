-- Private Server X: starting hub and Training Hall creature reconciliation.
-- Keeps the first-run path true in both onboarding locations.

UPDATE `creature_template`
   SET `npcflag` = 1,
       `unit_flags` = 768,
       `ScriptName` = 'npc_dungeon_teleporter',
       `VerifiedBuild` = 12340
 WHERE `entry` = 43283;

UPDATE `creature_template`
   SET `name` = 'Start Here Advisor',
       `subname` = 'First Steps',
       `npcflag` = 1,
       `unit_flags` = 768,
       `ScriptName` = 'npc_season_advisor',
       `VerifiedBuild` = 12340
 WHERE `entry` = 43284;

UPDATE `creature_template`
   SET `subname` = 'Training Hall',
       `npcflag` = 1,
       `unit_flags` = 768,
       `ScriptName` = 'npc_training_hall_window_guide',
       `VerifiedBuild` = 12340
 WHERE `entry` = 43290;

UPDATE `creature_template`
   SET `subname` = 'Queue and Loadouts',
       `npcflag` = 1,
       `unit_flags` = 768,
       `ScriptName` = 'npc_training_hall_queue_steward',
       `VerifiedBuild` = 12340
 WHERE `entry` = 43291;

UPDATE `creature_template`
   SET `npcflag` = 1,
       `unit_flags` = 768,
       `ScriptName` = 'npc_training_hall_healer_patient',
       `RegenHealth` = 0,
       `VerifiedBuild` = 12340
 WHERE `entry` = 43294;

UPDATE `npc_text`
   SET `text0_0` = 'Welcome to Private Server X, $n.$B$BStart here. Season 1 is built around level 60 Ragefire Chasm league runs: pick a role, queue or enter RFC, clear enemy forces and bosses, claim the reward cache, then spend Cinder Sigils and upgrades back in the hub.$B$BRecommended first path:$B1. Speak with the Start Here Advisor and Training Hall Guide.$B2. Save your role with the nearby Queue Steward and apply starter gear if needed.$B3. Enter Ragefire Chasm through Dungeon Finder or the Dungeon Teleporter.$B4. Finish the run, open the reward cache, then return with .home.$B$BChoose a topic below if you want more detail.',
       `VerifiedBuild` = 12340
 WHERE `ID` = 910000;

UPDATE `npc_text`
   SET `text0_0` = 'Your next steps:$B$B1. Speak with the Start Here Advisor or Training Hall Guide if you need the season loop again.$B2. Save your role with the Queue Steward and use Auto Gear if your starter setup looks wrong.$B3. Queue or enter Ragefire Chasm from the Dungeon Teleporter.$B4. Complete enemy forces and all bosses, then open the Cinderbound Cache.$B5. Return to the hub with .home and check League, rewards, and gear upgrades.$B$BThe simple loop is: prepare, run RFC, claim rewards, upgrade, repeat.',
       `VerifiedBuild` = 12340
 WHERE `ID` = 910006;

UPDATE `npc_text`
   SET `text0_0` = 'Welcome to the Training Hall, $n.$B$BStart with the Advisor and Guide, then save a role with the Queue Steward. Try the role station, open Dungeon Finder, queue for your first group, and clear Ragefire Chasm.$B$BThe realm remembers your role per character, so once you set it here the rest of the dungeon platform can use it.',
       `VerifiedBuild` = 12340
 WHERE `ID` = 910010;

-- Remove stale stock-vendor rows from the scripted Capstone Gear Armory.
DELETE FROM `npc_vendor`
 WHERE `entry` = 43285;

DELETE `event_vendor`
  FROM `game_event_npc_vendor` `event_vendor`
  JOIN `creature` `armory` ON `armory`.`guid` = `event_vendor`.`guid`
 WHERE `armory`.`id` = 43285;

-- Keep the public hub teleporter queryable as a starting-zone creature.
UPDATE `creature`
   SET `zoneId` = 12,
       `areaId` = 12,
       `npcflag` = 1,
       `unit_flags` = 768,
       `VerifiedBuild` = 12340
 WHERE `guid` = 214016
   AND `id` = 43283;

UPDATE `creature`
   SET `npcflag` = 1,
       `unit_flags` = 768,
       `VerifiedBuild` = 12340
 WHERE `guid` = 1022683
   AND `id` = 43284;

-- The hub needs the same guide/queue pair referenced by the Advisor text.
DELETE FROM `creature`
 WHERE `map` = 0
   AND `zoneId` = 12
   AND `areaId` = 12
   AND `id` IN (43290, 43291);

INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `modelid`, `equipment_id`,
 `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
 `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`,
 `dynamicflags`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(1022853, 43291, 0, 12, 12, 1, 1, 0, 0,
 -8222.150000, -150.600000, 235.735000, 1.150000, 300, 0,
 0, 1, 0, 0, 1, 768,
 0, '', NULL, 12340),
(1022854, 43290, 0, 12, 12, 1, 1, 0, 0,
 -8225.050000, -148.650000, 235.735000, 1.050000, 300, 0,
 0, 1, 0, 0, 1, 768,
 0, '', NULL, 12340);

-- First-login lands in the Training Hall, so place an Advisor there too.
DELETE FROM `creature`
 WHERE `map` = 1
   AND `zoneId` = 14
   AND `areaId` = 14
   AND `id` = 43284;

INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `modelid`, `equipment_id`,
 `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
 `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`,
 `dynamicflags`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(1022855, 43284, 1, 14, 14, 1, 1, 0, 0,
 2163.650000, -5216.650000, 251.285000, 2.420000, 300, 0,
 0, 1, 0, 0, 1, 768,
 0, '', NULL, 12340);

-- This live-only steward occupied the first-login landing coordinates.
DELETE FROM `creature`
 WHERE `guid` = 1022867
   AND `id` = 43291;

-- Re-pin the canonical Training Hall guide and steward positions.
UPDATE `creature`
   SET `map` = 1,
       `zoneId` = 14,
       `areaId` = 14,
       `position_x` = 2159.243000,
       `position_y` = -5212.678000,
       `position_z` = 251.287000,
       `orientation` = 5.247000,
       `npcflag` = 1,
       `unit_flags` = 768,
       `VerifiedBuild` = 12340
 WHERE `guid` = 1022800
   AND `id` = 43290;

UPDATE `creature`
   SET `map` = 1,
       `zoneId` = 14,
       `areaId` = 14,
       `position_x` = 2157.071000,
       `position_y` = -5214.490000,
       `position_z` = 251.285000,
       `orientation` = 5.452000,
       `npcflag` = 1,
       `unit_flags` = 768,
       `VerifiedBuild` = 12340
 WHERE `guid` = 1022801
   AND `id` = 43291;
