-- Private Server X: Cinderforged rank labels are rendered under the item name
-- by the MPQ addon, so ranked Tier 1 items should not use the bottom flavor
-- description field for their rank.

UPDATE `item_template` `ranked`
JOIN `psx_tier1_ranked_gear` `gear` ON `gear`.`item_entry` = `ranked`.`entry`
JOIN `item_template` `base` ON `base`.`entry` = `gear`.`base_entry`
   SET `ranked`.`name` = REGEXP_REPLACE(REGEXP_REPLACE(`base`.`name`, ' \\(Rank [0-9]+\\)$', ''), ' \\+[0-9]+$', ''),
       `ranked`.`description` = '',
       `ranked`.`VerifiedBuild` = 12340
 WHERE `gear`.`gear_rank` BETWEEN 1 AND 10;
