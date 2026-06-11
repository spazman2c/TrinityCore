-- Private Server X starting-zone onboarding polish.
-- Keep the public hub focused on: Start Here -> role/queue -> RFC -> rewards.

-- The Advisor is the first thing new players should understand.
UPDATE `creature_template`
   SET `name` = 'Start Here Advisor',
       `subname` = 'First Steps'
 WHERE `entry` = 43284;

UPDATE `npc_text`
   SET `text0_0` = 'Welcome to Private Server X, $n.$B$BStart here. Season 1 is built around level 60 Ragefire Chasm league runs: pick a role, queue or enter RFC, clear enemy forces and bosses, claim the reward cache, then spend Cinder Sigils and upgrades back here.$B$BRecommended first path:$B1. Speak with the Queue Steward beside the Training Hall Guide.$B2. Save your role and apply starter gear if needed.$B3. Enter Ragefire Chasm through the Dungeon Teleporter or portal.$B4. Finish the run, open the reward cache, then return with .home.$B$BChoose a topic below if you want more detail.'
 WHERE `ID` = 910000;

UPDATE `npc_text`
   SET `text0_0` = 'Your next steps:$B$B1. Speak with the Queue Steward beside the Training Hall Guide and save your role.$B2. Use Auto Gear if your starter setup looks wrong.$B3. Queue or enter Ragefire Chasm from the Dungeon Teleporter.$B4. Complete enemy forces and all bosses, then open the Cinderbound Cache.$B5. Return here with .home and check League, rewards, and gear upgrades.$B$BThe simple loop is: prepare, run RFC, claim rewards, upgrade, repeat.'
 WHERE `ID` = 910006;

-- Keep one public Capstone Gear Armory in the hub. The duplicate by the Training Hall side creates clutter.
DELETE FROM `creature`
 WHERE `guid` = 1022852
   AND `id` = 43285
   AND `map` = 0;

-- Move the GM inspection vendor out of the public starting area.
UPDATE `creature`
   SET `map` = 1,
       `zoneId` = 876,
       `areaId` = 876,
       `position_x` = 16231.000000,
       `position_y` = 16254.000000,
       `position_z` = 13.203600,
       `orientation` = 1.650070,
       `VerifiedBuild` = 12340
 WHERE `guid` = 1022849
   AND `id` = 920300;

-- Put the Queue Steward beside the public Training Hall Guide so the guide's first step is true in the hub.
DELETE FROM `creature`
 WHERE `guid` = 1022853
   AND `id` = 43291;

INSERT INTO `creature`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `modelid`, `equipment_id`,
 `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`,
 `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`,
 `dynamicflags`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(1022853, 43291, 0, 12, 12, 1, 1, 0, 0,
 -8222.150000, -150.600000, 235.735000, 1.150000, 300, 0,
 0, 1, 0, 0, 1, 768,
 0, '', NULL, 12340);
