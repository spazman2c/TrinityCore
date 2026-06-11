-- Private Server X: ranked Tier 1 capstone gear should keep clean item names,
-- with the upgrade track shown in the green tooltip line.

UPDATE `item_template` `ranked`
JOIN `psx_tier1_ranked_gear` `gear` ON `gear`.`item_entry` = `ranked`.`entry`
JOIN `item_template` `base` ON `base`.`entry` = `gear`.`base_entry`
   SET `ranked`.`name` = REGEXP_REPLACE(REGEXP_REPLACE(`base`.`name`, ' \\(Rank [0-9]+\\)$', ''), ' \\+[0-9]+$', ''),
       `ranked`.`description` = CONCAT('|cff00ff00FireForged +', `gear`.`gear_rank`, '|r'),
       `ranked`.`VerifiedBuild` = 12340
 WHERE `gear`.`gear_rank` BETWEEN 1 AND 10;
