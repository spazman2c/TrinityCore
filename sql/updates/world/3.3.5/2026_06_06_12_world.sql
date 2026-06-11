-- Oggleflint presentation pass: larger WotLK-era trogg model and explicit phase say lines.

UPDATE `creature_template`
   SET `modelid1` = 6530,
       `modelid2` = 0,
       `modelid3` = 0,
       `modelid4` = 0,
       `scale` = 2.0,
       `VerifiedBuild` = 12340
 WHERE `entry` = 11517;

UPDATE `creature`
   SET `modelid` = 0
 WHERE `id` = 11517;

UPDATE `creature_text`
   SET `Type` = 12,
       `TextRange` = 0
 WHERE `CreatureID` = 11517
   AND `GroupID` IN (1, 2, 3);
