DELETE FROM `quest_template` WHERE `ID` = 432870;
INSERT INTO `quest_template`
(`ID`, `QuestType`, `QuestLevel`, `MinLevel`, `QuestSortID`, `QuestInfoID`, `SuggestedGroupNum`, `TimeAllowed`, `Flags`, `AllowableRaces`,
 `LogTitle`, `LogDescription`, `QuestDescription`, `AreaDescription`, `QuestCompletionLog`,
 `RequiredNpcOrGo1`, `RequiredNpcOrGo2`, `RequiredNpcOrGoCount1`, `RequiredNpcOrGoCount2`,
 `ObjectiveText1`, `ObjectiveText2`, `VerifiedBuild`)
VALUES
(432870, 2, 60, 1, -1, 0, 5, 7200, 262144, 0,
 'Dungeon Challenge',
 'Timer active. Complete the dungeon before the timer expires.',
 'Timer active. Complete the dungeon before the timer expires.',
 '',
 'Dungeon challenge complete.',
 43286, 43286, 100, 4,
 'Completion', 'Bosses killed', 0);
