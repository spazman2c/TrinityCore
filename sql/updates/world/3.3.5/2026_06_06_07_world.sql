-- Private Server X staged Season 2: The Deadmines - Iron Tide.

DROP PROCEDURE IF EXISTS `psx_dm_make_leagues_season_scoped`;
DELIMITER //
CREATE PROCEDURE `psx_dm_make_leagues_season_scoped`()
BEGIN
  IF NOT EXISTS (
    SELECT 1
    FROM information_schema.STATISTICS
    WHERE TABLE_SCHEMA = DATABASE()
      AND TABLE_NAME = 'dl_leagues'
      AND INDEX_NAME = 'PRIMARY'
      AND COLUMN_NAME = 'season_id'
  ) THEN
    ALTER TABLE `dl_leagues`
      DROP PRIMARY KEY,
      ADD PRIMARY KEY (`season_id`, `league_id`),
      ADD KEY `idx_dl_leagues_league_id` (`league_id`);
  END IF;
END//
DELIMITER ;

CALL `psx_dm_make_leagues_season_scoped`();
DROP PROCEDURE IF EXISTS `psx_dm_make_leagues_season_scoped`;

UPDATE `dl_seasons`
SET `status` = 'active',
    `ends_at` = NULL
WHERE `season_id` = 1;

INSERT INTO `dl_seasons`
(`season_id`, `slug`, `name`, `status`, `starts_at`, `ends_at`, `reset_power`, `notes`)
VALUES
(2, 'season-2-iron-tide', 'Season 2: The Iron Tide', 'planned', NULL, NULL, 1,
 'The Defias have turned the Deadmines into an industrial fortress. Season 2 is staged for The Deadmines: Iron Tide with custom mechanics, capstones, affixes, rewards, and leaderboards.')
ON DUPLICATE KEY UPDATE
  `slug` = VALUES(`slug`),
  `name` = VALUES(`name`),
  `status` = 'planned',
  `starts_at` = NULL,
  `ends_at` = NULL,
  `reset_power` = VALUES(`reset_power`),
  `notes` = VALUES(`notes`);

INSERT INTO `dl_leagues`
(`league_id`, `season_id`, `slug`, `name`, `rank_order`, `min_rating`, `base_hp_multiplier`, `base_damage_multiplier`, `max_affixes`, `capstone_dungeon_id`)
VALUES
(1, 2, 'dockhand', 'Dockhand', 1, 0, 1.000, 1.000, 0, 2002),
(2, 2, 'foreman', 'Foreman', 2, 900, 1.300, 1.180, 1, 2002),
(3, 2, 'privateer', 'Privateer', 3, 1400, 1.750, 1.400, 2, 2002),
(4, 2, 'kingpin', 'Kingpin', 4, 1850, 2.350, 1.750, 3, 2002)
ON DUPLICATE KEY UPDATE
  `slug` = VALUES(`slug`),
  `name` = VALUES(`name`),
  `rank_order` = VALUES(`rank_order`),
  `min_rating` = VALUES(`min_rating`),
  `base_hp_multiplier` = VALUES(`base_hp_multiplier`),
  `base_damage_multiplier` = VALUES(`base_damage_multiplier`),
  `max_affixes` = VALUES(`max_affixes`),
  `capstone_dungeon_id` = VALUES(`capstone_dungeon_id`);

INSERT INTO `dl_league_unlock_rules`
(`season_id`, `from_league_id`, `to_league_id`, `required_core_clears`, `required_distinct_dungeons`, `required_rating`, `required_capstone_dungeon_id`, `required_capstone_tier`, `require_timed_clear`, `max_deaths`, `enabled`)
VALUES
(2, 1, 2, 3, 1, 900, 2002, 2, 1, 10, 1),
(2, 2, 3, 6, 1, 1400, 2002, 5, 1, 7, 1),
(2, 3, 4, 10, 1, 1850, 2002, 8, 1, 5, 1)
ON DUPLICATE KEY UPDATE
  `required_core_clears` = VALUES(`required_core_clears`),
  `required_distinct_dungeons` = VALUES(`required_distinct_dungeons`),
  `required_rating` = VALUES(`required_rating`),
  `required_capstone_dungeon_id` = VALUES(`required_capstone_dungeon_id`),
  `required_capstone_tier` = VALUES(`required_capstone_tier`),
  `require_timed_clear` = VALUES(`require_timed_clear`),
  `max_deaths` = VALUES(`max_deaths`),
  `enabled` = VALUES(`enabled`);

INSERT INTO `dl_currency_types`
(`currency_key`, `season_id`, `display_name`, `description`, `account_wide`, `reset_each_season`, `weekly_cap`, `enabled`)
VALUES
('cinder_sigil', 2, 'Cinder Sigils', 'Account-wide dungeon currency earned from Season 2 Deadmines clears.', 1, 1, NULL, 1)
ON DUPLICATE KEY UPDATE
  `display_name` = VALUES(`display_name`),
  `description` = VALUES(`description`),
  `account_wide` = VALUES(`account_wide`),
  `reset_each_season` = VALUES(`reset_each_season`),
  `weekly_cap` = VALUES(`weekly_cap`),
  `enabled` = VALUES(`enabled`);

INSERT INTO `dl_dungeon_reward_tables`
(`reward_table_id`, `season_id`, `dungeon_id`, `slug`, `name`, `completion_reward_key`, `first_clear_reward_key`, `capstone_reward_key`, `failure_reward_key`,
 `currency_key`, `completion_quantity`, `first_clear_quantity`, `capstone_bonus_per_tier`, `failure_quantity`, `enabled`, `notes`)
VALUES
(6002, 2, 2002, 'deadmines_iron_tide_cache', 'Deadmines Iron Tide Cache',
 'deadmines_iron_tide_completion_cache', 'deadmines_iron_tide_first_clear_bonus', 'deadmines_iron_tide_capstone_bonus', 'deadmines_iron_tide_failure_practice',
 'cinder_sigil', 14, 40, 7, 3, 1, 'Season 2 Deadmines reward table enabled for dev testing while Season 2 remains planned.')
ON DUPLICATE KEY UPDATE
  `slug` = VALUES(`slug`),
  `name` = VALUES(`name`),
  `completion_reward_key` = VALUES(`completion_reward_key`),
  `first_clear_reward_key` = VALUES(`first_clear_reward_key`),
  `capstone_reward_key` = VALUES(`capstone_reward_key`),
  `failure_reward_key` = VALUES(`failure_reward_key`),
  `currency_key` = VALUES(`currency_key`),
  `completion_quantity` = VALUES(`completion_quantity`),
  `first_clear_quantity` = VALUES(`first_clear_quantity`),
  `capstone_bonus_per_tier` = VALUES(`capstone_bonus_per_tier`),
  `failure_quantity` = VALUES(`failure_quantity`),
  `enabled` = VALUES(`enabled`),
  `notes` = VALUES(`notes`);

INSERT INTO `dl_dungeons`
(`dungeon_id`, `season_id`, `league_id`, `map_id`, `internal_name`, `display_name`, `mode`,
 `target_time_seconds`, `three_star_time_seconds`, `two_star_time_seconds`, `one_star_time_seconds`,
 `creature_kill_count_required`, `enabled`, `is_capstone`, `reward_table_id`, `notes`)
VALUES
(2002, 2, 1, 36, 'deadmines_iron_tide', 'The Deadmines: Iron Tide', 'core',
 1920, 1080, 1440, 1920, 165, 1, 0, 6002,
 'Season 2 dev-enabled dungeon. Mythic-inspired Deadmines rework with Glubtok, Helix, Iron Reaper, Ripsnarl, Cookie, Vanessa, capstones, affixes, and ranked leaderboards. Season 2 remains planned.')
ON DUPLICATE KEY UPDATE
  `display_name` = VALUES(`display_name`),
  `target_time_seconds` = VALUES(`target_time_seconds`),
  `three_star_time_seconds` = VALUES(`three_star_time_seconds`),
  `two_star_time_seconds` = VALUES(`two_star_time_seconds`),
  `one_star_time_seconds` = VALUES(`one_star_time_seconds`),
  `creature_kill_count_required` = VALUES(`creature_kill_count_required`),
  `enabled` = VALUES(`enabled`),
  `is_capstone` = VALUES(`is_capstone`),
  `reward_table_id` = VALUES(`reward_table_id`),
  `notes` = VALUES(`notes`);

DELETE FROM `dl_dungeon_objectives` WHERE `dungeon_id` = 2002;
INSERT INTO `dl_dungeon_objectives`
(`dungeon_id`, `objective_type`, `target_entry`, `required_count`, `objective_score`, `description`, `required`)
VALUES
(2002, 'trash_count', 0, 165, 8500, 'Reach 100% enemy forces in The Deadmines: Iron Tide', 1),
(2002, 'boss_kill', 644, 1, 1250, 'Defeat Glubtok', 1),
(2002, 'boss_kill', 643, 1, 1250, 'Defeat Helix Gearbreaker', 1),
(2002, 'boss_kill', 1763, 1, 1250, 'Defeat Iron Reaper 5000', 1),
(2002, 'boss_kill', 647, 1, 1250, 'Defeat Admiral Ripsnarl', 1),
(2002, 'boss_kill', 645, 1, 1000, 'Defeat Cookie', 1),
(2002, 'boss_kill', 639, 1, 1500, 'Defeat Vanessa VanCleef', 1);

DELETE FROM `dl_dungeon_enemy_forces` WHERE `dungeon_id` = 2002;
INSERT INTO `dl_dungeon_enemy_forces`
(`dungeon_id`, `creature_entry`, `force_value`, `enabled`)
VALUES
(2002, 598, 1, 1),
(2002, 622, 3, 1),
(2002, 634, 3, 1),
(2002, 636, 3, 1),
(2002, 641, 2, 1),
(2002, 657, 2, 1),
(2002, 1725, 1, 1),
(2002, 1729, 2, 1),
(2002, 1731, 2, 1),
(2002, 1732, 2, 1),
(2002, 3586, 4, 1),
(2002, 3947, 2, 1),
(2002, 4416, 1, 1),
(2002, 4417, 2, 1),
(2002, 4418, 2, 1),
(2002, 920200, 0, 1),
(2002, 920201, 0, 1),
(2002, 920202, 0, 1),
(2002, 920203, 0, 1),
(2002, 920204, 0, 1),
(2002, 920205, 0, 1),
(2002, 920206, 0, 1),
(2002, 920207, 0, 1),
(2002, 644, 0, 1),
(2002, 642, 0, 1),
(2002, 643, 0, 1),
(2002, 1763, 0, 1),
(2002, 646, 0, 1),
(2002, 647, 0, 1),
(2002, 645, 0, 1),
(2002, 639, 0, 1);

DELETE FROM `dl_dungeon_placements` WHERE `dungeon_id` = 2002;
INSERT INTO `dl_dungeon_placements`
(`dungeon_id`, `placement_role`, `map_id`, `object_entry`, `spawn_guid`, `position_x`, `position_y`, `position_z`, `orientation`, `phase_mask`, `enabled`, `notes`)
VALUES
(2002, 'staging', 36, NULL, NULL, -15.000, -385.000, 61.000, 1.570, 1, 1, 'Season 2 Deadmines staging. Validate in smoke test.'),
(2002, 'gate', 36, 244608, 2134910, -15.000, -385.000, 61.000, 1.570, 1, 1, 'Season 2 Deadmines start gate.'),
(2002, 'keystone', 36, 244606, 2134911, -17.000, -382.000, 61.000, 1.570, 1, 1, 'Season 2 Deadmines keystone.'),
(2002, 'cache', 36, 244607, NULL, -87.369, -819.895, 39.300, 0.000, 1, 1, 'Fallback cache position near VanCleef. Runtime prefers final kill anchor.');

DELETE FROM `gameobject` WHERE `guid` IN (2134910, 2134911);
INSERT INTO `gameobject`
(`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`,
 `position_x`, `position_y`, `position_z`, `orientation`,
 `rotation0`, `rotation1`, `rotation2`, `rotation3`,
 `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(2134910, 244608, 36, 1581, 1581, 1, 1,
 -15.000, -385.000, 61.000, 1.570,
 0, 0, 0.706825, 0.707388,
 120, 255, 1, '', 'psx_dm_s2_start_gate', 12340),
(2134911, 244606, 36, 1581, 1581, 1, 1,
 -17.000, -382.000, 61.000, 1.570,
 0, 0, 0.706825, 0.707388,
 120, 255, 1, '', 'psx_dm_s2_keystone', 12340);

INSERT INTO `dl_dungeon_leaderboard_config`
(`season_id`, `dungeon_id`, `mode`, `rank_enabled`, `visible`, `score_weight`, `time_weight`, `death_penalty`, `max_party_size`, `notes`)
VALUES
(2, 2002, 'core', 0, 0, 1.000, 1.000, 250, 5, 'Season 2 staged Deadmines ranked leaderboard.')
ON DUPLICATE KEY UPDATE
  `rank_enabled` = VALUES(`rank_enabled`),
  `visible` = VALUES(`visible`),
  `score_weight` = VALUES(`score_weight`),
  `time_weight` = VALUES(`time_weight`),
  `death_penalty` = VALUES(`death_penalty`),
  `max_party_size` = VALUES(`max_party_size`),
  `notes` = VALUES(`notes`);

INSERT INTO `item_template`
(`entry`, `class`, `subclass`, `SoundOverrideSubclass`, `name`, `displayid`, `Quality`, `Flags`, `FlagsExtra`, `BuyCount`, `BuyPrice`, `SellPrice`, `InventoryType`, `AllowableClass`, `AllowableRace`, `ItemLevel`, `RequiredLevel`, `maxcount`, `stackable`, `bonding`, `description`, `Material`, `sheath`, `ScriptName`, `VerifiedBuild`)
VALUES
(912101, 15, 4, -1, 'Deadmines Capstone I', 7291, 3, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower The Deadmines: Iron Tide to Capstone I.', 0, 0, '', NULL),
(912102, 15, 4, -1, 'Deadmines Capstone II', 7291, 3, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower The Deadmines: Iron Tide to Capstone II.', 0, 0, '', NULL),
(912103, 15, 4, -1, 'Deadmines Capstone III', 7291, 3, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower The Deadmines: Iron Tide to Capstone III.', 0, 0, '', NULL),
(912104, 15, 4, -1, 'Deadmines Capstone IV', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower The Deadmines: Iron Tide to Capstone IV.', 0, 0, '', NULL),
(912105, 15, 4, -1, 'Deadmines Capstone V', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower The Deadmines: Iron Tide to Capstone V.', 0, 0, '', NULL),
(912106, 15, 4, -1, 'Deadmines Capstone VI', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower The Deadmines: Iron Tide to Capstone VI.', 0, 0, '', NULL),
(912107, 15, 4, -1, 'Deadmines Capstone VII', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower The Deadmines: Iron Tide to Capstone VII.', 0, 0, '', NULL),
(912108, 15, 4, -1, 'Deadmines Capstone VIII', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower The Deadmines: Iron Tide to Capstone VIII.', 0, 0, '', NULL),
(912109, 15, 4, -1, 'Deadmines Capstone IX', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower The Deadmines: Iron Tide to Capstone IX.', 0, 0, '', NULL),
(912110, 15, 4, -1, 'Deadmines Capstone X', 7291, 4, 0, 0, 1, 0, 0, 0, -1, -1, 60, 60, 0, 20, 1, 'Insert into the dungeon keystone to empower The Deadmines: Iron Tide to Capstone X.', 0, 0, '', NULL)
ON DUPLICATE KEY UPDATE
  `name` = VALUES(`name`),
  `Quality` = VALUES(`Quality`),
  `description` = VALUES(`description`);

INSERT INTO `dl_capstones`
(`capstone_id`, `season_id`, `dungeon_id`, `tier`, `item_entry`, `display_name`, `health_multiplier`, `damage_multiplier`, `creature_kill_count_required`, `three_star_time_seconds`, `two_star_time_seconds`, `one_star_time_seconds`, `enabled`)
VALUES
(200201, 2, 2002, 1, 912101, 'Deadmines Capstone I', 1.000, 1.000, 165, 1080, 1440, 1920, 1),
(200202, 2, 2002, 2, 912102, 'Deadmines Capstone II', 1.050, 1.040, 165, 1110, 1470, 1950, 1),
(200203, 2, 2002, 3, 912103, 'Deadmines Capstone III', 1.110, 1.080, 165, 1140, 1500, 1980, 1),
(200204, 2, 2002, 4, 912104, 'Deadmines Capstone IV', 1.180, 1.130, 165, 1170, 1530, 2010, 1),
(200205, 2, 2002, 5, 912105, 'Deadmines Capstone V', 1.260, 1.180, 165, 1200, 1560, 2040, 1),
(200206, 2, 2002, 6, 912106, 'Deadmines Capstone VI', 1.350, 1.240, 165, 1230, 1590, 2070, 1),
(200207, 2, 2002, 7, 912107, 'Deadmines Capstone VII', 1.450, 1.300, 165, 1260, 1620, 2100, 1),
(200208, 2, 2002, 8, 912108, 'Deadmines Capstone VIII', 1.560, 1.370, 165, 1290, 1650, 2130, 1),
(200209, 2, 2002, 9, 912109, 'Deadmines Capstone IX', 1.680, 1.450, 165, 1320, 1680, 2160, 1),
(200210, 2, 2002, 10, 912110, 'Deadmines Capstone X', 1.820, 1.540, 165, 1350, 1710, 2190, 1)
ON DUPLICATE KEY UPDATE
  `item_entry` = VALUES(`item_entry`),
  `display_name` = VALUES(`display_name`),
  `health_multiplier` = VALUES(`health_multiplier`),
  `damage_multiplier` = VALUES(`damage_multiplier`),
  `creature_kill_count_required` = VALUES(`creature_kill_count_required`),
  `three_star_time_seconds` = VALUES(`three_star_time_seconds`),
  `two_star_time_seconds` = VALUES(`two_star_time_seconds`),
  `one_star_time_seconds` = VALUES(`one_star_time_seconds`),
  `enabled` = VALUES(`enabled`);

DELETE FROM `gameobject_template` WHERE `entry` IN (920200, 920201);
INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 920200, `type`, `displayId`, 'PSX Deadmines Powder Keg Warning', `IconName`, `castBarCaption`, `unk1`, 0.80,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_dm_powder_keg_warning', 12340
FROM `gameobject_template` WHERE `entry` = 244714;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 920201, `type`, `displayId`, 'PSX Deadmines Cannon Marker', `IconName`, `castBarCaption`, `unk1`, 0.90,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`, `Data10`, `Data11`,
 `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`, `Data20`, `Data21`, `Data22`, `Data23`,
 `AIName`, '', 'psx_dm_cannon_marker', 12340
FROM `gameobject_template` WHERE `entry` = 244708;

-- These Deadmines entries move from stock/SmartAI handling to the Season 2 C++ rework.
-- Remove stale SmartAI rows so startup stays clean and creatures only run one AI source.
DELETE FROM `smart_scripts`
WHERE `source_type` = 0
  AND `entryorguid` IN (598, 622, 634, 636, 639, 641, 642, 643, 644, 645, 646, 647, 657, 1725, 1729, 1731, 1732, 1763, 3586, 3947, 4416, 4417, 4418);

DELETE FROM `creature_template` WHERE `entry` IN (920200, 920201, 920202, 920203, 920204, 920205, 920206, 920207);
INSERT INTO `creature_template`
(`entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, `name`, `subname`, `IconName`, `gossip_menu_id`,
 `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `rank`,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`,
 `pickpocketloot`, `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`,
 `MovementType`, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 920200, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, 'Defias Powder Runner', 'Iron Tide Saboteur', `IconName`, `gossip_menu_id`,
 60, 60, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, 1.00, `rank`,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, 0,
 0, 0, `PetSpellDataId`, `VehicleId`, 0, 0, '',
 `MovementType`, `HoverHeight`, 2.250, `ManaModifier`, `ArmorModifier`, 3.800,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, 'npc_psx_dm_powder_runner', 'psx_dm_powder_runner', 12340
FROM `creature_template` WHERE `entry` = 598;

INSERT INTO `creature_template`
(`entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, `name`, `subname`, `IconName`, `gossip_menu_id`,
 `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `rank`,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`,
 `pickpocketloot`, `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`,
 `MovementType`, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 920201, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, 'Defias Executioner', 'VanCleef Assassin', `IconName`, `gossip_menu_id`,
 60, 60, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, 1.00, `rank`,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, 0,
 0, 0, `PetSpellDataId`, `VehicleId`, 0, 0, '',
 `MovementType`, `HoverHeight`, 3.000, `ManaModifier`, `ArmorModifier`, 4.200,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, 'npc_psx_dm_brawler', 'psx_dm_vancleef_assassin', 12340
FROM `creature_template` WHERE `entry` = 636;

INSERT INTO `creature_template`
(`entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, `name`, `subname`, `IconName`, `gossip_menu_id`,
 `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `rank`,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`,
 `pickpocketloot`, `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`,
 `MovementType`, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 920202, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, 'Defias Boarding Party', 'Iron Tide Raider', `IconName`, `gossip_menu_id`,
 60, 60, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, 1.00, `rank`,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, 0,
 0, 0, `PetSpellDataId`, `VehicleId`, 0, 0, '',
 `MovementType`, `HoverHeight`, 2.800, `ManaModifier`, `ArmorModifier`, 4.000,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, 'npc_psx_dm_cannoneer', 'psx_dm_boarding_party', 12340
FROM `creature_template` WHERE `entry` = 657;

INSERT INTO `creature_template`
(`entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, `name`, `subname`, `IconName`, `gossip_menu_id`,
 `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `rank`,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`,
 `pickpocketloot`, `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`,
 `MovementType`, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 920203, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, 'Deadmines Mine Rat', 'Helix Rat Pack', `IconName`, `gossip_menu_id`,
 60, 60, `exp`, 14, `npcflag`, `speed_walk`, 1.35, 0.70, 0,
 `dmgschool`, 1200, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, 0,
 0, 0, `PetSpellDataId`, `VehicleId`, 0, 0, '',
 `MovementType`, `HoverHeight`, 0.650, `ManaModifier`, `ArmorModifier`, 1.800,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, 'npc_psx_dm_mine_rat', 'psx_dm_mine_rat', 12340
FROM `creature_template` WHERE `entry` = 4075;

INSERT INTO `creature_template`
(`entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, `name`, `subname`, `IconName`, `gossip_menu_id`,
 `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `rank`,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`,
 `pickpocketloot`, `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`,
 `MovementType`, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 920204, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, 'Prototype Reaper', 'Keep Above 90%', `IconName`, `gossip_menu_id`,
 60, 60, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, 0.85, 1,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, 0,
 0, 0, `PetSpellDataId`, `VehicleId`, 0, 0, '',
 `MovementType`, `HoverHeight`, 4.000, `ManaModifier`, `ArmorModifier`, 2.000,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, 'npc_psx_dm_reaper_support', 'psx_dm_reaper_prototype', 12340
FROM `creature_template` WHERE `entry` = 573;

INSERT INTO `creature_template`
(`entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, `name`, `subname`, `IconName`, `gossip_menu_id`,
 `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `rank`,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`,
 `pickpocketloot`, `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`,
 `MovementType`, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 920205, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, 'Defias Repair Bot', 'Iron Reaper Crew', `IconName`, `gossip_menu_id`,
 60, 60, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, 0.85, 0,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, 0,
 0, 0, `PetSpellDataId`, `VehicleId`, 0, 0, '',
 `MovementType`, `HoverHeight`, 1.800, `ManaModifier`, `ArmorModifier`, 2.600,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, 'npc_psx_dm_reaper_support', 'psx_dm_repair_bot', 12340
FROM `creature_template` WHERE `entry` = 622;

INSERT INTO `creature_template`
(`entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, `name`, `subname`, `IconName`, `gossip_menu_id`,
 `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `rank`,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`,
 `pickpocketloot`, `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`,
 `MovementType`, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 920206, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, 'Freezing Vapor', 'Ripsnarl Fog', `IconName`, `gossip_menu_id`,
 60, 60, `exp`, 14, `npcflag`, `speed_walk`, `speed_run`, 0.75, 0,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, 0,
 0, 0, `PetSpellDataId`, `VehicleId`, 0, 0, '',
 `MovementType`, `HoverHeight`, 1.900, `ManaModifier`, `ArmorModifier`, 2.800,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, 'npc_psx_dm_freezing_vapor', 'psx_dm_freezing_vapor', 12340
FROM `creature_template` WHERE `entry` = 7370;

INSERT INTO `creature_template`
(`entry`, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, `name`, `subname`, `IconName`, `gossip_menu_id`,
 `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `rank`,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, `lootid`,
 `pickpocketloot`, `skinloot`, `PetSpellDataId`, `VehicleId`, `mingold`, `maxgold`, `AIName`,
 `MovementType`, `HoverHeight`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, `ScriptName`, `StringId`, `VerifiedBuild`)
SELECT 920207, `difficulty_entry_1`, `difficulty_entry_2`, `difficulty_entry_3`, `KillCredit1`, `KillCredit2`,
 `modelid1`, `modelid2`, `modelid3`, `modelid4`, 'Nightmare Shade', 'Vanessa''s Memory', `IconName`, `gossip_menu_id`,
 60, 60, `exp`, 14, `npcflag`, `speed_walk`, `speed_run`, 0.95, 0,
 `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `BaseVariance`, `RangeVariance`, `unit_class`,
 `unit_flags`, `unit_flags2`, `dynamicflags`, `family`, `type`, `type_flags`, 0,
 0, 0, `PetSpellDataId`, `VehicleId`, 0, 0, '',
 `MovementType`, `HoverHeight`, 2.600, `ManaModifier`, `ArmorModifier`, 4.000,
 `ExperienceModifier`, `RacialLeader`, `movementId`, `RegenHealth`, `mechanic_immune_mask`,
 `spell_school_immune_mask`, `flags_extra`, 'npc_psx_dm_nightmare_shade', 'psx_dm_nightmare_shade', 12340
FROM `creature_template` WHERE `entry` = 11284;

UPDATE `creature_template`
SET `name` = CASE `entry`
  WHEN 644 THEN 'Glubtok'
  WHEN 642 THEN 'Helix''s Lumbering Oaf'
  WHEN 643 THEN 'Helix Gearbreaker'
  WHEN 1763 THEN 'Iron Reaper 5000'
  WHEN 646 THEN 'Mr. Smite'
  WHEN 647 THEN 'Admiral Ripsnarl'
  WHEN 645 THEN 'Captain Cookie'
  WHEN 639 THEN 'Vanessa VanCleef'
  ELSE `name`
END,
`subname` = CASE `entry`
  WHEN 644 THEN 'Defias Magus'
  WHEN 642 THEN 'Gearbreaker Brute'
  WHEN 643 THEN 'Defias Saboteur'
  WHEN 1763 THEN 'Prototype Harvest Engine'
  WHEN 646 THEN 'Deck Enforcer'
  WHEN 647 THEN 'Terror of the Iron Tide'
  WHEN 645 THEN 'Ship Cook'
  WHEN 639 THEN 'Defias Kingpin'
  ELSE `subname`
END,
`modelid1` = CASE `entry`
  WHEN 644 THEN 4420
  WHEN 1763 THEN 548
  WHEN 639 THEN 29536
  ELSE `modelid1`
END,
`minlevel` = 63, `maxlevel` = 63, `AIName` = '', `ScriptName` = CASE `entry`
  WHEN 644 THEN 'boss_psx_dm_glubtok'
  WHEN 642 THEN 'boss_psx_dm_helix_oaf'
  WHEN 643 THEN 'boss_psx_dm_helix'
  WHEN 1763 THEN 'boss_psx_dm_foe_reaper'
  WHEN 646 THEN 'boss_psx_dm_mr_smite'
  WHEN 647 THEN 'boss_psx_dm_ripsnarl'
  WHEN 645 THEN 'boss_psx_dm_cookie'
  WHEN 639 THEN 'boss_psx_dm_vanessa'
  ELSE `ScriptName`
END,
`HealthModifier` = CASE `entry`
  WHEN 644 THEN 11.500
  WHEN 642 THEN 7.000
  WHEN 643 THEN 6.500
  WHEN 1763 THEN 12.500
  WHEN 646 THEN 9.500
  WHEN 647 THEN 10.500
  WHEN 645 THEN 7.000
  WHEN 639 THEN 12.000
  ELSE `HealthModifier`
END,
`DamageModifier` = 8.000
WHERE `entry` IN (644, 642, 643, 1763, 646, 647, 645, 639);

UPDATE `creature_template`
SET `minlevel` = 60,
    `maxlevel` = 60,
    `AIName` = '',
    `ScriptName` = CASE
      WHEN `entry` IN (634, 636, 4417) THEN 'npc_psx_dm_lookout'
      WHEN `entry` IN (598, 4416, 622) THEN 'npc_psx_dm_powder_runner'
      WHEN `entry` IN (641, 1731, 3947) THEN 'npc_psx_dm_saboteur'
      WHEN `entry` IN (1729, 1732, 4418) THEN 'npc_psx_dm_caster'
      WHEN `entry` IN (657) THEN 'npc_psx_dm_cannoneer'
      ELSE 'npc_psx_dm_brawler'
    END,
    `HealthModifier` = CASE
      WHEN `entry` IN (598, 4416, 1725) THEN 2.200
      WHEN `entry` IN (622, 634, 636, 657, 1729, 1732, 3947, 4417, 4418) THEN 3.400
      ELSE 2.800
    END,
    `DamageModifier` = 3.900
WHERE `entry` IN (598, 622, 634, 636, 641, 657, 1725, 1729, 1731, 1732, 3586, 3947, 4416, 4417, 4418);

INSERT INTO `dl_affixes`
(`affix_id`, `season_id`, `slug`, `name`, `description`, `spell_id`, `visual_spell_id`, `min_capstone_tier`, `max_capstone_tier`, `health_multiplier`, `damage_multiplier`, `enabled`)
VALUES
(2001, 2, 'powder_surge', 'Powder Surge', 'Trash packs arm powder kegs that detonate after a warning. Move quickly and use the blast windows well.', 11970, 24414, 2, 0, 1.000, 1.000, 1),
(2002, 2, 'iron_command', 'Iron Command', 'Bosses call extra Defias pressure and accelerate their signature mechanics at higher capstones.', 5242, 20800, 4, 0, 1.000, 1.040, 1)
ON DUPLICATE KEY UPDATE
  `name` = VALUES(`name`),
  `description` = VALUES(`description`),
  `spell_id` = VALUES(`spell_id`),
  `visual_spell_id` = VALUES(`visual_spell_id`),
  `min_capstone_tier` = VALUES(`min_capstone_tier`),
  `max_capstone_tier` = VALUES(`max_capstone_tier`),
  `health_multiplier` = VALUES(`health_multiplier`),
  `damage_multiplier` = VALUES(`damage_multiplier`),
  `enabled` = VALUES(`enabled`);

INSERT INTO `dl_affix_rotation`
(`season_id`, `dungeon_id`, `week_start_date`, `slot`, `affix_id`, `enabled`)
VALUES
(2, 2002, DATE_SUB(CURDATE(), INTERVAL WEEKDAY(CURDATE()) DAY), 1, 2001, 1),
(2, 2002, DATE_SUB(CURDATE(), INTERVAL WEEKDAY(CURDATE()) DAY), 2, 2002, 1)
ON DUPLICATE KEY UPDATE
  `affix_id` = VALUES(`affix_id`),
  `enabled` = VALUES(`enabled`);

INSERT INTO `dl_reward_catalog`
(`season_id`, `reward_key`, `name`, `description`, `reward_type`, `item_entry`, `quantity`, `currency_key`, `currency_cost`, `required_league_id`, `required_dungeon_id`, `required_rating`, `claim_limit_per_account`, `enabled`)
VALUES
(2, 'deadmines_iron_tide_completion_cache', 'Iron Tide Completion Cache', 'Season 2 Deadmines completion Cinder Sigils.', 'currency', NULL, 14, 'cinder_sigil', 0, NULL, 2002, 0, NULL, 1),
(2, 'deadmines_iron_tide_first_clear_bonus', 'Iron Tide First Clear Bonus', 'One-time Season 2 Deadmines first clear bonus.', 'currency', NULL, 40, 'cinder_sigil', 0, NULL, 2002, 0, 1, 1),
(2, 'deadmines_iron_tide_capstone_bonus', 'Iron Tide Capstone Bonus', 'Bonus Cinder Sigils for empowered Deadmines capstone clears.', 'currency', NULL, 7, 'cinder_sigil', 0, NULL, 2002, 0, NULL, 1),
(2, 'deadmines_iron_tide_failure_practice', 'Iron Tide Practice Reward', 'Small practice reward for unfinished Deadmines attempts.', 'currency', NULL, 3, 'cinder_sigil', 0, NULL, 2002, 0, NULL, 1)
ON DUPLICATE KEY UPDATE
  `name` = VALUES(`name`),
  `description` = VALUES(`description`),
  `reward_type` = VALUES(`reward_type`),
  `quantity` = VALUES(`quantity`),
  `currency_key` = VALUES(`currency_key`),
  `required_dungeon_id` = VALUES(`required_dungeon_id`),
  `claim_limit_per_account` = VALUES(`claim_limit_per_account`),
  `enabled` = VALUES(`enabled`);
