DELETE FROM `rbac_permissions` WHERE `id` = 110;
INSERT INTO `rbac_permissions` (`id`, `name`) VALUES
(110, 'Command: dungeon');

DELETE FROM `rbac_linked_permissions` WHERE `id` = 199 AND `linkedId` = 110;
INSERT INTO `rbac_linked_permissions` (`id`, `linkedId`) VALUES
(199, 110);
