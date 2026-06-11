-- Private Server X: RFC challenge mobs should never drop creature loot,
-- pickpocket loot, skinning loot, or copper in any core/capstone version.

DROP TEMPORARY TABLE IF EXISTS `tmp_psx_rfc_no_loot_entries`;
CREATE TEMPORARY TABLE `tmp_psx_rfc_no_loot_entries` (
  `entry` int unsigned NOT NULL PRIMARY KEY
);

INSERT IGNORE INTO `tmp_psx_rfc_no_loot_entries` (`entry`)
SELECT DISTINCT `id`
FROM `creature`
WHERE `map` = 389;

-- Include custom/scripted RFC templates that may be summoned or reused by a
-- capstone run even if they are not present in the static spawn table yet.
INSERT IGNORE INTO `tmp_psx_rfc_no_loot_entries` (`entry`) VALUES
(11318), -- Ragefire Trogg
(11319), -- Ragefire Shaman
(11320), -- Earthborer
(11321), -- stock Molten Elemental source template
(11322), -- Searing Blade Cultist
(11323), -- Searing Blade Enforcer
(11324), -- Searing Blade Warlock
(11517), -- Oggleflint
(11518), -- Jergosh the Invoker
(11519), -- Bazzalan
(11520), -- Taragaman the Hungerer
(43310), -- Stonejaw Breaker
(43311), -- Emberlash Pyromancer
(43312), -- Searing Blade Riftcaller
(43313); -- custom Molten Elemental

DROP TEMPORARY TABLE IF EXISTS `tmp_psx_rfc_no_loot_ids`;
CREATE TEMPORARY TABLE `tmp_psx_rfc_no_loot_ids` (
  `lootid` int unsigned NOT NULL PRIMARY KEY
);

INSERT IGNORE INTO `tmp_psx_rfc_no_loot_ids` (`lootid`)
SELECT `lootid`
FROM `creature_template`
WHERE `entry` IN (SELECT `entry` FROM `tmp_psx_rfc_no_loot_entries`)
  AND `lootid` <> 0;

INSERT IGNORE INTO `tmp_psx_rfc_no_loot_ids` (`lootid`)
SELECT `pickpocketloot`
FROM `creature_template`
WHERE `entry` IN (SELECT `entry` FROM `tmp_psx_rfc_no_loot_entries`)
  AND `pickpocketloot` <> 0;

INSERT IGNORE INTO `tmp_psx_rfc_no_loot_ids` (`lootid`)
SELECT `skinloot`
FROM `creature_template`
WHERE `entry` IN (SELECT `entry` FROM `tmp_psx_rfc_no_loot_entries`)
  AND `skinloot` <> 0;

DELETE FROM `creature_loot_template`
WHERE `Entry` IN (SELECT `lootid` FROM `tmp_psx_rfc_no_loot_ids`);

DELETE FROM `pickpocketing_loot_template`
WHERE `Entry` IN (SELECT `lootid` FROM `tmp_psx_rfc_no_loot_ids`);

DELETE FROM `skinning_loot_template`
WHERE `Entry` IN (SELECT `lootid` FROM `tmp_psx_rfc_no_loot_ids`);

-- Some stock RFC bosses have orphan loot rows keyed directly by their creature
-- entry even when `creature_template.lootid` is already 0. Remove those too so
-- restoring a lootid later cannot resurrect boss drops.
DELETE FROM `creature_loot_template`
WHERE `Entry` IN (SELECT `entry` FROM `tmp_psx_rfc_no_loot_entries`);

DELETE FROM `pickpocketing_loot_template`
WHERE `Entry` IN (SELECT `entry` FROM `tmp_psx_rfc_no_loot_entries`);

DELETE FROM `skinning_loot_template`
WHERE `Entry` IN (SELECT `entry` FROM `tmp_psx_rfc_no_loot_entries`);

UPDATE `creature_template`
SET `lootid` = 0,
    `pickpocketloot` = 0,
    `skinloot` = 0,
    `mingold` = 0,
    `maxgold` = 0,
    `VerifiedBuild` = 0
WHERE `entry` IN (SELECT `entry` FROM `tmp_psx_rfc_no_loot_entries`);

DROP TEMPORARY TABLE IF EXISTS `tmp_psx_rfc_no_loot_ids`;
DROP TEMPORARY TABLE IF EXISTS `tmp_psx_rfc_no_loot_entries`;
