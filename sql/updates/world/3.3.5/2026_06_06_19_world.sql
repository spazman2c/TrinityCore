-- Private Server X: enable the class-filtered Capstone Gear Armory.

UPDATE `item_template`
SET `name` = 'Founding Armor Token',
    `description` = 'Season 1 armor token spent at the Capstone Gear Armory.',
    `stackable` = 20,
    `VerifiedBuild` = 12340
WHERE `entry` = 913301;

UPDATE `creature_template`
SET `name` = 'Capstone Gear Armory',
    `subname` = 'Class Armor Upgrades',
    `IconName` = 'Buy',
    `npcflag` = 1,
    `faction` = 35,
    `minlevel` = 60,
    `maxlevel` = 60,
    `scale` = 0.85,
    `ScriptName` = 'npc_capstone_gear_vendor',
    `VerifiedBuild` = 12340
WHERE `entry` = 43285;

UPDATE `creature`
SET `npcflag` = 1,
    `unit_flags` = 768,
    `ScriptName` = '',
    `VerifiedBuild` = 12340
WHERE `id` = 43285;
