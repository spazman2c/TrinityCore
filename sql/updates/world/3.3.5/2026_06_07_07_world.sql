-- Private Server X: make every ranked Tier 1 capstone gear name show its rank.
-- The green tooltip line still carries the same rank, but the item name itself
-- must also be unique so vendor rows, item links, and cached tooltips are clear.

UPDATE `item_template` `ranked`
JOIN `psx_tier1_ranked_gear` `gear` ON `gear`.`item_entry` = `ranked`.`entry`
JOIN `item_template` `base` ON `base`.`entry` = `gear`.`base_entry`
   SET `ranked`.`name` = CONCAT(REGEXP_REPLACE(`base`.`name`, ' \\(Rank [0-9]+\\)$', ''), ' +', `gear`.`gear_rank`),
       `ranked`.`description` = CONCAT('|cff00ff00+', `gear`.`gear_rank`, '|r'),
       `ranked`.`VerifiedBuild` = 12340
 WHERE `gear`.`gear_rank` BETWEEN 1 AND 10;
