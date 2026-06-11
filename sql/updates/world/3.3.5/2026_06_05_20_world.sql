-- Keep Molten Command on the non-colliding custom spell id used by runtime/client.
UPDATE `dl_affixes`
SET `spell_id` = 910203
WHERE `season_id` = 1 AND `affix_id` = 1002;

DELETE FROM `spell_dbc` WHERE `Id` IN (910202, 910203);

INSERT INTO `spell_dbc`
(`Id`, `Attributes`, `AttributesEx`, `CastingTimeIndex`, `ProcChance`, `BaseLevel`, `SpellLevel`, `DurationIndex`, `RangeIndex`, `Effect1`, `EffectImplicitTargetA1`, `EffectRadiusIndex1`, `EffectApplyAuraName1`, `SpellName`, `DmgMultiplier1`, `DmgMultiplier2`, `DmgMultiplier3`, `SchoolMask`)
VALUES
(910203, 67108864, 0, 1, 101, 60, 60, 21, 6, 6, 1, 0, 4, 'Molten Command', 1, 1, 1, 4);
