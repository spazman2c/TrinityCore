-- Private Server X Training Hall polish.
-- Split the guide from the queue steward and make the check targets read like real training dummies.

UPDATE `creature_template`
   SET `ScriptName` = 'npc_training_hall_window_guide',
       `subname` = 'Training Hall'
 WHERE `entry` = 43290;

UPDATE `creature_template`
   SET `ScriptName` = 'npc_training_hall_queue_steward',
       `subname` = 'Queue and Loadouts'
 WHERE `entry` = 43291;

UPDATE `creature_template`
   SET `modelid1` = 3019,
       `modelid2` = 0,
       `modelid3` = 0,
       `modelid4` = 0,
       `scale` = 0.80,
       `name` = 'Training Dummy',
       `subname` = 'Tank Check'
 WHERE `entry` = 43292;

UPDATE `creature_template`
   SET `modelid1` = 3019,
       `modelid2` = 0,
       `modelid3` = 0,
       `modelid4` = 0,
       `scale` = 0.75,
       `name` = 'Training Dummy',
       `subname` = 'Interrupt Check'
 WHERE `entry` = 43293;
