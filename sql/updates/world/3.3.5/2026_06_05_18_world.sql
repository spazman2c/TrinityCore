-- Make Dungeon League affix indicator spells behave as visible debuffs.
DELETE FROM `spell_dbc` WHERE `Id` IN (910201, 910202);

INSERT INTO `spell_dbc`
(`Id`, `Attributes`, `AttributesEx`, `CastingTimeIndex`, `ProcChance`, `BaseLevel`, `SpellLevel`, `DurationIndex`, `RangeIndex`, `Effect1`, `EffectImplicitTargetA1`, `EffectRadiusIndex1`, `EffectApplyAuraName1`, `SpellName`, `DmgMultiplier1`, `DmgMultiplier2`, `DmgMultiplier3`, `SchoolMask`)
VALUES
(910201, 67108864, 0, 1, 101, 60, 60, 21, 6, 6, 1, 0, 4, 'Cinderwake', 1, 1, 1, 4),
(910202, 67108864, 0, 1, 101, 60, 60, 21, 6, 6, 1, 0, 4, 'Molten Command', 1, 1, 1, 4);
