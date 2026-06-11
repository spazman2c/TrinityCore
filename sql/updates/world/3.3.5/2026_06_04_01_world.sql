-- Scale classic 5-player dungeon combat creatures for level-60 endgame tuning.
-- Trash/non-boss combat creatures become level 60 with level-60 elite damage.
-- Encounter bosses become level 63 boss-rank creatures with boss damage.

DROP TEMPORARY TABLE IF EXISTS `tmp_classic_dungeon_maps`;
CREATE TEMPORARY TABLE `tmp_classic_dungeon_maps` (`map` smallint unsigned NOT NULL PRIMARY KEY);
INSERT INTO `tmp_classic_dungeon_maps` (`map`) VALUES
(33),  -- Shadowfang Keep
(34),  -- The Stockade
(36),  -- The Deadmines
(43),  -- Wailing Caverns
(47),  -- Razorfen Kraul
(48),  -- Blackfathom Deeps
(70),  -- Uldaman
(90),  -- Gnomeregan
(109), -- Sunken Temple
(129), -- Razorfen Downs
(189), -- Scarlet Monastery
(209), -- Zul'Farrak
(229), -- Blackrock Spire
(230), -- Blackrock Depths
(289), -- Scholomance
(329), -- Stratholme
(349), -- Maraudon
(389), -- Ragefire Chasm
(429); -- Dire Maul

DROP TEMPORARY TABLE IF EXISTS `tmp_classic_dungeon_bosses`;
CREATE TEMPORARY TABLE `tmp_classic_dungeon_bosses` (`entry` int unsigned NOT NULL PRIMARY KEY);
INSERT IGNORE INTO `tmp_classic_dungeon_bosses` (`entry`)
SELECT DISTINCT `ie`.`creditEntry`
FROM `instance_encounters` `ie`
JOIN `creature_template` `ct` ON `ct`.`entry` = `ie`.`creditEntry`
WHERE (`ie`.`creditEntry` IN (
    SELECT DISTINCT `c`.`id`
    FROM `creature` `c`
    JOIN `tmp_classic_dungeon_maps` `m` ON `m`.`map` = `c`.`map`
) OR `ie`.`creditEntry` IN (643, 1853))
AND `ct`.`maxlevel` <= 63;

DROP TEMPORARY TABLE IF EXISTS `tmp_classic_dungeon_combat`;
CREATE TEMPORARY TABLE `tmp_classic_dungeon_combat` (`entry` int unsigned NOT NULL PRIMARY KEY);
INSERT IGNORE INTO `tmp_classic_dungeon_combat` (`entry`)
SELECT DISTINCT `c`.`id`
FROM `creature` `c`
JOIN `tmp_classic_dungeon_maps` `m` ON `m`.`map` = `c`.`map`
JOIN `creature_template` `ct` ON `ct`.`entry` = `c`.`id`
LEFT JOIN `tmp_classic_dungeon_bosses` `b` ON `b`.`entry` = `ct`.`entry`
WHERE `ct`.`maxlevel` <= 63
  AND `ct`.`type` <> 8 -- critters
  AND (`ct`.`flags_extra` & 128) = 0 -- trigger creatures
  AND (`ct`.`flags_extra` & 8192) = 0 -- cannot enter combat
  AND (`ct`.`npcflag` = 0 OR `b`.`entry` IS NOT NULL);

UPDATE `creature_template` `ct`
JOIN `tmp_classic_dungeon_combat` `combat` ON `combat`.`entry` = `ct`.`entry`
LEFT JOIN `tmp_classic_dungeon_bosses` `boss` ON `boss`.`entry` = `ct`.`entry`
SET `ct`.`minlevel` = 60,
    `ct`.`maxlevel` = 60,
    `ct`.`DamageModifier` = 3.5,
    `ct`.`VerifiedBuild` = 0
WHERE `boss`.`entry` IS NULL;

UPDATE `creature_template` `ct`
JOIN `tmp_classic_dungeon_bosses` `boss` ON `boss`.`entry` = `ct`.`entry`
SET `ct`.`minlevel` = 63,
    `ct`.`maxlevel` = 63,
    `ct`.`rank` = 3,
    `ct`.`DamageModifier` = 7.5,
    `ct`.`VerifiedBuild` = 0;

DROP TEMPORARY TABLE IF EXISTS `tmp_classic_dungeon_combat`;
DROP TEMPORARY TABLE IF EXISTS `tmp_classic_dungeon_bosses`;
DROP TEMPORARY TABLE IF EXISTS `tmp_classic_dungeon_maps`;
