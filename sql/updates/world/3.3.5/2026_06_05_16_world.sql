-- RFC authored route cleanup and weighted enemy forces.

CREATE TABLE IF NOT EXISTS `dl_dungeon_enemy_forces` (
  `dungeon_id` INT UNSIGNED NOT NULL,
  `creature_entry` INT UNSIGNED NOT NULL,
  `force_value` SMALLINT UNSIGNED NOT NULL DEFAULT 1,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 1,
  `notes` VARCHAR(255) NULL,
  PRIMARY KEY (`dungeon_id`, `creature_entry`),
  KEY `idx_dl_dungeon_enemy_forces_enabled` (`dungeon_id`, `enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

DELETE FROM `dl_dungeon_enemy_forces` WHERE `dungeon_id` = 1001;
INSERT INTO `dl_dungeon_enemy_forces`
(`dungeon_id`, `creature_entry`, `force_value`, `enabled`, `notes`)
VALUES
(1001, 11318, 1, 1, 'Ragefire Trogg: baseline melee forces.'),
(1001, 11319, 2, 1, 'Ragefire Shaman: healer/caster priority target.'),
(1001, 11320, 1, 1, 'Earthborer: baseline movement hazard.'),
(1001, 11321, 1, 1, 'Molten Elemental: baseline fire hazard.'),
(1001, 11322, 1, 1, 'Searing Blade Cultist: baseline caster forces.'),
(1001, 11323, 2, 1, 'Searing Blade Enforcer: high-threat control target.'),
(1001, 11324, 2, 1, 'Searing Blade Warlock: summon/caster priority target.'),
(1001, 11517, 0, 1, 'Oggleflint is tracked as a boss objective, not enemy-forces filler.'),
(1001, 11518, 0, 1, 'Jergosh is tracked as a boss objective, not enemy-forces filler.'),
(1001, 11519, 0, 1, 'Bazzalan is tracked as a boss objective, not enemy-forces filler.'),
(1001, 11520, 0, 1, 'Taragaman is tracked as a boss objective, not enemy-forces filler.');

UPDATE `dl_dungeons`
SET `creature_kill_count_required` = 120,
    `notes` = 'Season 1 opening dungeon reworked as a level 60 five-player mini-raid. Completion requires 120 weighted enemy forces and all four bosses. Star windows: 18/24/30 minutes.'
WHERE `dungeon_id` = 1001;

UPDATE `dl_capstones`
SET `creature_kill_count_required` = 120
WHERE `season_id` = 1
  AND `dungeon_id` = 1001
  AND `tier` BETWEEN 1 AND 10;

UPDATE `dl_dungeon_leaderboard_config`
SET `death_penalty` = 500,
    `notes` = 'Active RFC leaderboard. Ranked scoring uses stricter death penalties after RFC MVP hardening.'
WHERE `season_id` = 1
  AND `dungeon_id` = 1001
  AND `mode` = 'core';

UPDATE `dl_dungeon_placements`
SET `object_entry` = 186859,
    `position_x` = 2.144678,
    `position_y` = -16.33745,
    `position_z` = -18.181616,
    `orientation` = 4.728135,
    `notes` = 'Active RFC challenge fire gate collision. Live static spawn GUID 2134531 uses object 186859.'
WHERE `dungeon_id` = 1001
  AND `placement_role` = 'gate';

UPDATE `dl_dungeon_placements`
SET `spawn_guid` = 2134532,
    `position_x` = 2.144678,
    `position_y` = -13.900000,
    `position_z` = -18.181616,
    `orientation` = 4.728135,
    `notes` = 'Active RFC keystone object, intentionally placed just in front of the gate.'
WHERE `dungeon_id` = 1001
  AND `placement_role` = 'keystone';

DELETE FROM `creature` WHERE `map` = 389 AND `id` IN (43283, 11834);
DELETE FROM `gameobject` WHERE `map` = 389 AND `id` = 182024;
