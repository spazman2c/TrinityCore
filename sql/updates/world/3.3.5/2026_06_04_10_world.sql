UPDATE `gameobject`
SET
  `position_x` = 2.144678,
  `position_y` = -16.337450,
  `position_z` = -18.181616,
  `orientation` = 4.728135,
  `rotation0` = 0,
  `rotation1` = 0,
  `rotation2` = -0.70151787,
  `rotation3` = 0.71265187,
  `state` = 1
WHERE `guid` = 2134531 AND `id` = 186859 AND `map` = 389;

REPLACE INTO `gameobject_overrides` (`spawnId`, `faction`, `flags`) VALUES
(2134531, 0, 16);
