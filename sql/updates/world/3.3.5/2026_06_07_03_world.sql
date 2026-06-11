-- Private Server X Season 1 RFC: affix tuning and visual polish.
--
-- Runtime now reads visual_spell_id for affix effect casts and falls back to the
-- latest configured rotation if the seeded week rolls over.

UPDATE `dl_affixes`
   SET `description` = 'Non-boss enemies erupt into Cinderwake on death. Spread before the ember splash detonates.',
       `spell_id` = 910201,
       `visual_spell_id` = 11970,
       `health_multiplier` = 1.000,
       `damage_multiplier` = 1.000
 WHERE `season_id` = 1
   AND `affix_id` = 1001;

UPDATE `dl_affixes`
   SET `description` = 'Bosses carry Molten Command, empowering nearby enemies and pulsing avoidable fire pressure.',
       `spell_id` = 910203,
       `visual_spell_id` = 62530,
       `health_multiplier` = 1.000,
       `damage_multiplier` = 1.020
 WHERE `season_id` = 1
   AND `affix_id` = 1002;

DELETE FROM `spell_dbc` WHERE `Id` IN (910202, 910203);

INSERT INTO `spell_dbc`
(`Id`, `Attributes`, `AttributesEx`, `CastingTimeIndex`, `ProcChance`, `BaseLevel`, `SpellLevel`, `DurationIndex`, `RangeIndex`, `Effect1`, `EffectImplicitTargetA1`, `EffectRadiusIndex1`, `EffectApplyAuraName1`, `SpellName`, `DmgMultiplier1`, `DmgMultiplier2`, `DmgMultiplier3`, `SchoolMask`)
VALUES
(910203, 67108864, 0, 1, 101, 60, 60, 21, 6, 6, 1, 0, 4, 'Molten Command', 1, 1, 1, 4);

DELETE FROM `dl_affix_rotation`
 WHERE `season_id` = 1
   AND `dungeon_id` = 1001
   AND `week_start_date` = DATE_SUB(CURDATE(), INTERVAL WEEKDAY(CURDATE()) DAY);

INSERT INTO `dl_affix_rotation`
(`season_id`, `dungeon_id`, `week_start_date`, `slot`, `affix_id`, `enabled`)
VALUES
(1, 1001, DATE_SUB(CURDATE(), INTERVAL WEEKDAY(CURDATE()) DAY), 1, 1001, 1),
(1, 1001, DATE_SUB(CURDATE(), INTERVAL WEEKDAY(CURDATE()) DAY), 2, 1002, 1);
