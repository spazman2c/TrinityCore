-- Phase 8 polish: make affix spells real persistent aura carriers.

UPDATE `dl_affixes`
SET `description` = 'Non-boss enemies mark players with Cinderwake. Spread out before the eruption splashes nearby allies.',
    `visual_spell_id` = 11970
WHERE `season_id` = 1 AND `affix_id` = 1001;

UPDATE `dl_affixes`
SET `description` = 'Bosses carry Molten Command, pulse fire pressure, and empower nearby enemies.',
    `visual_spell_id` = 20800
WHERE `season_id` = 1 AND `affix_id` = 1002;

UPDATE `spell_dbc`
SET `DurationIndex` = 21,
    `Effect1` = 6,
    `EffectImplicitTargetA1` = 1,
    `EffectApplyAuraName1` = 4,
    `EffectRadiusIndex1` = 0,
    `DmgMultiplier1` = 1,
    `DmgMultiplier2` = 1,
    `DmgMultiplier3` = 1,
    `SchoolMask` = 4
WHERE `Id` = 910201;

UPDATE `spell_dbc`
SET `DurationIndex` = 21,
    `Effect1` = 6,
    `EffectImplicitTargetA1` = 1,
    `EffectApplyAuraName1` = 4,
    `EffectRadiusIndex1` = 0,
    `DmgMultiplier1` = 1,
    `DmgMultiplier2` = 1,
    `DmgMultiplier3` = 1,
    `SchoolMask` = 4
WHERE `Id` = 910202;
