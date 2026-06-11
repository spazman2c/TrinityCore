-- RFC completion reward currency and dynamic cache object.
INSERT INTO `dl_currency_types`
(`currency_key`, `season_id`, `display_name`, `description`, `account_wide`, `reset_each_season`, `weekly_cap`, `enabled`)
VALUES
('cinder_sigil', 1, 'Cinder Sigils', 'Season 1 account currency earned from completed Ragefire Chasm challenge caches.', 1, 1, NULL, 1)
ON DUPLICATE KEY UPDATE
  `display_name` = VALUES(`display_name`),
  `description` = VALUES(`description`),
  `account_wide` = VALUES(`account_wide`),
  `reset_each_season` = VALUES(`reset_each_season`),
  `weekly_cap` = VALUES(`weekly_cap`),
  `enabled` = VALUES(`enabled`);

DELETE FROM `gameobject_template` WHERE `entry` = 244607;

INSERT INTO `gameobject_template`
(`entry`, `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`,
 `Data0`, `Data1`, `Data2`, `Data3`, `Data4`, `Data5`, `Data6`, `Data7`, `Data8`, `Data9`,
 `Data10`, `Data11`, `Data12`, `Data13`, `Data14`, `Data15`, `Data16`, `Data17`, `Data18`, `Data19`,
 `Data20`, `Data21`, `Data22`, `Data23`, `AIName`, `ScriptName`, `StringId`, `VerifiedBuild`)
VALUES
(244607, 10, 9069, 'Cinderbound Cache', 'Interact', '', '', 1.35,
 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
 0, 0, 0, 1, 0, 0, 1, 0, 1, 0,
 0, 0, 0, 0, '', 'go_dungeon_reward_chest', NULL, 12340);
