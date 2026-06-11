DELETE FROM `quest_template` WHERE `ID` BETWEEN 432870 AND 442870;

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
 43286, 43286, 100, 100,
 'Completion', 'Boss progress', 0);

INSERT INTO `quest_template`
(`ID`, `QuestType`, `QuestLevel`, `MinLevel`, `QuestSortID`, `QuestInfoID`, `SuggestedGroupNum`, `TimeAllowed`, `Flags`, `AllowableRaces`,
 `LogTitle`, `LogDescription`, `QuestDescription`, `AreaDescription`, `QuestCompletionLog`,
 `RequiredNpcOrGo1`, `RequiredNpcOrGo2`, `RequiredNpcOrGoCount1`, `RequiredNpcOrGoCount2`,
 `ObjectiveText1`, `ObjectiveText2`, `VerifiedBuild`)
SELECT
  432870 + d.`dungeon_id`,
  2,
  60,
  1,
  -1,
  0,
  5,
  GREATEST(60, d.`target_time_seconds`),
  262144,
  0,
  CONCAT(d.`display_name`, ' Challenge'),
  'Timer active. Complete the dungeon before the timer expires.',
  'Timer active. Complete the dungeon before the timer expires.',
  '',
  'Dungeon challenge complete.',
  43286,
  43286,
  100,
  LEAST(100, GREATEST(1, COALESCE(SUM(CASE WHEN o.`required` = 1 THEN o.`required_count` ELSE 0 END), 0))),
  'Completion',
  'Bosses killed',
  0
FROM `dl_dungeons` d
LEFT JOIN `dl_dungeon_objectives` o
  ON o.`dungeon_id` = d.`dungeon_id`
 AND o.`objective_type` = 'boss_kill'
 AND o.`target_entry` > 0
WHERE d.`enabled` = 1
GROUP BY d.`dungeon_id`, d.`display_name`, d.`target_time_seconds`;
