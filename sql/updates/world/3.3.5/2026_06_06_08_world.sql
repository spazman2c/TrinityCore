-- Private Server X: remove placeholder warning rune props from RFC.
-- Oggleflint and later encounters now use spell visuals for mechanics instead.

DELETE `addon`
FROM `gameobject_addon` `addon`
INNER JOIN `gameobject` `object` ON `object`.`guid` = `addon`.`guid`
WHERE `object`.`map` = 389
  AND `object`.`id` IN (244708, 244709);

DELETE FROM `gameobject`
WHERE `map` = 389
  AND `id` IN (244708, 244709);
