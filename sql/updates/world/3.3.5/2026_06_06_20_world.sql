-- Private Server X: keep ranked Tier 1 item names clean and show key tier in tooltip text.

UPDATE `item_template` `ranked`
JOIN `psx_tier1_ranked_gear` `gear` ON `gear`.`item_entry` = `ranked`.`entry`
JOIN `item_template` `base` ON `base`.`entry` = `gear`.`base_entry`
   SET `ranked`.`name` = REGEXP_REPLACE(`base`.`name`, ' \\(Rank [0-9]+\\)$', ''),
       `ranked`.`description` = CONCAT('|cff00ff00+', `gear`.`gear_rank`, '|r'),
       `ranked`.`VerifiedBuild` = 12340;
