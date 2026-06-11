-- Private Server X Season 1 RFC: allow Taragaman ward triggers to use the stock Netherbeam visual.

DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId` = 13
  AND `SourceEntry` IN (36089, 36090)
  AND `ElseGroup` = 1
  AND `ConditionTypeOrReference` = 31
  AND `ConditionValue1` = 3
  AND `ConditionValue2` = 11520;

INSERT INTO `conditions`
(`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
 `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
 `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`)
VALUES
(13, 1, 36089, 0, 1, 31, 0, 3, 11520, 0, 0, 0, 0, '', 'Group 1: Spell Netherbeam channel can target Taragaman in RFC'),
(13, 1, 36090, 0, 1, 31, 0, 3, 11520, 0, 0, 0, 0, '', 'Group 1: Spell Netherbeam channel can target Taragaman in RFC');
