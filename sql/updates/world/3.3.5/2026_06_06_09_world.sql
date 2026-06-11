-- Season 1 reward shop foundation: catalog requirements, cosmetics, utilities, and gear tokens.

DROP PROCEDURE IF EXISTS `psx_add_world_column`;
DELIMITER //
CREATE PROCEDURE `psx_add_world_column`(
  IN tableName VARCHAR(64),
  IN columnName VARCHAR(64),
  IN alterSql TEXT
)
BEGIN
  IF NOT EXISTS (
    SELECT 1
      FROM `information_schema`.`COLUMNS`
     WHERE `TABLE_SCHEMA` = DATABASE()
       AND `TABLE_NAME` = tableName
       AND `COLUMN_NAME` = columnName
  ) THEN
    SET @ddl = alterSql;
    PREPARE stmt FROM @ddl;
    EXECUTE stmt;
    DEALLOCATE PREPARE stmt;
  END IF;
END//
DELIMITER ;

CALL `psx_add_world_column`('dl_reward_catalog', 'reward_category',
  'ALTER TABLE `dl_reward_catalog` ADD COLUMN `reward_category` VARCHAR(32) NOT NULL DEFAULT ''general'' AFTER `reward_type`');
CALL `psx_add_world_column`('dl_reward_catalog', 'purchase_enabled',
  'ALTER TABLE `dl_reward_catalog` ADD COLUMN `purchase_enabled` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `currency_cost`');
CALL `psx_add_world_column`('dl_reward_catalog', 'required_capstone_tier',
  'ALTER TABLE `dl_reward_catalog` ADD COLUMN `required_capstone_tier` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `required_rating`');
CALL `psx_add_world_column`('dl_reward_catalog', 'require_timed_clear',
  'ALTER TABLE `dl_reward_catalog` ADD COLUMN `require_timed_clear` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `required_capstone_tier`');
CALL `psx_add_world_column`('dl_reward_catalog', 'require_zero_death',
  'ALTER TABLE `dl_reward_catalog` ADD COLUMN `require_zero_death` TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER `require_timed_clear`');
CALL `psx_add_world_column`('dl_reward_catalog', 'sort_order',
  'ALTER TABLE `dl_reward_catalog` ADD COLUMN `sort_order` INT UNSIGNED NOT NULL DEFAULT 1000 AFTER `claim_limit_per_account`');

DROP PROCEDURE IF EXISTS `psx_add_world_column`;

INSERT INTO `item_template`
(`entry`, `class`, `subclass`, `SoundOverrideSubclass`, `name`, `displayid`, `Quality`, `Flags`, `FlagsExtra`,
 `BuyCount`, `BuyPrice`, `SellPrice`, `InventoryType`, `AllowableClass`, `AllowableRace`, `ItemLevel`, `RequiredLevel`,
 `maxcount`, `stackable`, `bonding`, `description`, `Material`, `sheath`, `ScriptName`, `VerifiedBuild`)
VALUES
(913001, 10, 0, -1, 'Flamebound Tabard Voucher', 6270, 4, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 1, 1, 1, 'Redeemable Season 1 cosmetic token for the Flamebound Tabard.', -1, 0, '', 12340),
(913002, 10, 0, -1, 'Cinder-Forged Cloak Voucher', 22995, 4, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 1, 1, 1, 'Redeemable Season 1 cosmetic token for the Cinder-Forged Cloak.', -1, 0, '', 12340),
(913003, 10, 0, -1, 'Ragefire Pennant', 31506, 3, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 1, 1, 1, 'A Season 1 account cosmetic pennant earned from Ragefire Chasm progress.', -1, 0, '', 12340),
(913004, 10, 0, -1, 'Ashen Trailstone', 29447, 3, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 1, 1, 1, 'A cosmetic Season 1 toy token. The visual redemption hook will be attached later.', -1, 0, '', 12340),
(913005, 10, 0, -1, 'Founding Flame Title Writ', 35274, 4, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 1, 1, 1, 'Proof of the Founding Flame title unlock for Season 1.', -1, 0, '', 12340),
(913006, 10, 0, -1, 'Ragefire Runner Title Writ', 35275, 4, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 1, 1, 1, 'Proof of the Ragefire Runner title unlock for Season 1.', -1, 0, '', 12340),
(913007, 10, 0, -1, 'Flawless Flame Title Writ', 35276, 4, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 1, 1, 1, 'Proof of a zero-death Season 1 title unlock.', -1, 0, '', 12340),
(913200, 10, 0, -1, 'Ragefire Teleport Scroll', 13422, 2, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 0, 20, 1, 'Utility token for future direct travel to the Ragefire Chasm challenge entrance.', -1, 0, '', 12340),
(913201, 10, 0, -1, 'Training Hall Return Scroll', 13422, 2, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 0, 20, 1, 'Utility token for future direct travel back to the Training Hall.', -1, 0, '', 12340),
(913202, 10, 0, -1, 'Field Repair Voucher', 13494, 2, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 0, 20, 1, 'Utility voucher for Season 1 support services.', -1, 0, '', 12340),
(913203, 10, 0, -1, 'Respec Voucher', 13494, 3, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 0, 20, 1, 'Utility voucher for future role and talent service support.', -1, 0, '', 12340),
(913300, 10, 0, -1, 'Founding Armament Token', 35275, 3, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 0, 20, 1, 'Gear progression token placeholder for the future Season 1 gearing rework.', -1, 0, '', 12340),
(913301, 10, 0, -1, 'Ashen Armor Token', 35275, 3, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 0, 20, 1, 'Armor upgrade token placeholder for the future Season 1 gearing rework.', -1, 0, '', 12340),
(913302, 10, 0, -1, 'Cinderforged Weapon Token', 35275, 4, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 0, 20, 1, 'Weapon upgrade token placeholder for the future Season 1 gearing rework.', -1, 0, '', 12340),
(913303, 10, 0, -1, 'Ragefire Trinket Core', 35275, 4, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 0, 20, 1, 'Trinket token placeholder for the future Season 1 gearing rework.', -1, 0, '', 12340),
(913304, 10, 0, -1, 'Molten Thread', 35275, 3, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 0, 20, 1, 'Enchant and socket support token placeholder for the future Season 1 gearing rework.', -1, 0, '', 12340),
(913204, 10, 0, -1, 'Weekly Cinder Supply Cache', 44607, 3, 134217728, 0, 1, 0, 0, 0, 262143, 32767, 60, 60, 0, 5, 1, 'Utility cache token for weekly Season 1 support supplies.', -1, 0, '', 12340)
ON DUPLICATE KEY UPDATE
  `name` = VALUES(`name`),
  `displayid` = VALUES(`displayid`),
  `Quality` = VALUES(`Quality`),
  `stackable` = VALUES(`stackable`),
  `description` = VALUES(`description`);

UPDATE `dl_reward_catalog`
SET `reward_category` = 'currency',
    `purchase_enabled` = 0,
    `sort_order` = CASE `reward_key`
      WHEN 'rfc_completion_cache' THEN 10
      WHEN 'rfc_first_clear_bonus' THEN 20
      WHEN 'rfc_capstone_bonus' THEN 30
      WHEN 'rfc_failure_practice' THEN 40
      ELSE `sort_order`
    END
WHERE `season_id` = 1
  AND `reward_key` IN ('rfc_completion_cache', 'rfc_first_clear_bonus', 'rfc_capstone_bonus', 'rfc_failure_practice');

INSERT INTO `dl_reward_catalog`
(`season_id`, `reward_key`, `name`, `description`, `reward_type`, `reward_category`, `item_entry`, `quantity`,
 `currency_key`, `currency_cost`, `purchase_enabled`, `required_league_id`, `required_dungeon_id`, `required_rating`,
 `required_capstone_tier`, `require_timed_clear`, `require_zero_death`, `claim_limit_per_account`, `sort_order`, `enabled`)
VALUES
(1, 'cinder_tiger', 'Reins of the Cinder Tiger', 'A cosmetic Season 1 mount purchased with Cinder Sigils.', 'mount', 'cosmetic', 13653, 1, 'cinder_sigil', 200, 1, NULL, NULL, 0, 0, 0, 0, 1, 100, 1),
(1, 'flamebound_tabard', 'Flamebound Tabard Voucher', 'Season 1 cosmetic tabard token.', 'cosmetic', 'cosmetic', 913001, 1, 'cinder_sigil', 75, 1, 1, 1001, 0, 0, 0, 0, 1, 110, 1),
(1, 'cinder_forged_cloak', 'Cinder-Forged Cloak Voucher', 'Season 1 cosmetic cloak token.', 'cosmetic', 'cosmetic', 913002, 1, 'cinder_sigil', 90, 1, 1, 1001, 0, 2, 1, 0, 1, 120, 1),
(1, 'ragefire_pennant', 'Ragefire Pennant', 'Season 1 Ragefire cosmetic pennant.', 'cosmetic', 'cosmetic', 913003, 1, 'cinder_sigil', 60, 1, 1, 1001, 0, 0, 0, 0, 1, 130, 1),
(1, 'ashen_trailstone', 'Ashen Trailstone', 'Cosmetic toy-token placeholder for a future ember trail effect.', 'cosmetic', 'cosmetic', 913004, 1, 'cinder_sigil', 125, 1, 1, 1001, 0, 4, 1, 0, 1, 140, 1),
(1, 'founding_flame_title', 'Founding Flame Title Writ', 'Prestige title writ for Season 1 founders.', 'title', 'prestige', 913005, 1, 'cinder_sigil', 150, 1, 1, 1001, 0, 1, 1, 0, 1, 150, 1),
(1, 'ragefire_runner_title', 'Ragefire Runner Title Writ', 'Prestige title writ for timed Ragefire runners.', 'title', 'prestige', 913006, 1, 'cinder_sigil', 225, 1, 1, 1001, 0, 5, 1, 0, 1, 160, 1),
(1, 'flawless_flame_title', 'Flawless Flame Title Writ', 'Prestige title writ for zero-death Ragefire mastery.', 'title', 'prestige', 913007, 1, 'cinder_sigil', 300, 1, 1, 1001, 0, 7, 1, 1, 1, 170, 1),
(1, 'ragefire_teleport_scroll', 'Ragefire Teleport Scroll', 'Utility token reserved for future direct RFC travel.', 'item', 'utility', 913200, 1, 'cinder_sigil', 15, 1, 1, 1001, 0, 0, 0, 0, NULL, 220, 1),
(1, 'training_hall_return_scroll', 'Training Hall Return Scroll', 'Utility token reserved for future Training Hall return travel.', 'item', 'utility', 913201, 1, 'cinder_sigil', 15, 1, 1, NULL, 0, 0, 0, 0, NULL, 230, 1),
(1, 'field_repair_voucher', 'Field Repair Voucher', 'Utility voucher for future support services.', 'item', 'utility', 913202, 1, 'cinder_sigil', 20, 1, 1, NULL, 0, 0, 0, 0, NULL, 240, 1),
(1, 'respec_voucher', 'Respec Voucher', 'Utility voucher for future role/talent support services.', 'item', 'utility', 913203, 1, 'cinder_sigil', 35, 1, 1, NULL, 0, 0, 0, 0, NULL, 250, 1),
(1, 'weekly_cinder_supply_cache', 'Weekly Cinder Supply Cache', 'Utility cache token for weekly support supplies.', 'item', 'utility', 913204, 1, 'cinder_sigil', 45, 1, 1, 1001, 0, 0, 0, 0, NULL, 260, 1),
(1, 'founding_armament_token', 'Founding Armament Token', 'Future Season 1 role gear token.', 'item', 'gear_token', 913300, 1, 'cinder_sigil', 80, 1, 1, 1001, 0, 0, 0, 0, NULL, 320, 1),
(1, 'ashen_armor_token', 'Ashen Armor Token', 'Future Season 1 armor upgrade token.', 'item', 'gear_token', 913301, 1, 'cinder_sigil', 120, 1, 1, 1001, 0, 2, 1, 0, NULL, 330, 1),
(1, 'cinderforged_weapon_token', 'Cinderforged Weapon Token', 'Future Season 1 weapon upgrade token.', 'item', 'gear_token', 913302, 1, 'cinder_sigil', 180, 1, 1, 1001, 0, 4, 1, 0, NULL, 340, 1),
(1, 'ragefire_trinket_core', 'Ragefire Trinket Core', 'Future Season 1 trinket token.', 'item', 'gear_token', 913303, 1, 'cinder_sigil', 220, 1, 1, 1001, 0, 5, 1, 0, NULL, 350, 1),
(1, 'molten_thread', 'Molten Thread', 'Future Season 1 enchant/socket support token.', 'item', 'gear_token', 913304, 1, 'cinder_sigil', 60, 1, 1, 1001, 0, 0, 0, 0, NULL, 360, 1)
ON DUPLICATE KEY UPDATE
  `name` = VALUES(`name`),
  `description` = VALUES(`description`),
  `reward_type` = VALUES(`reward_type`),
  `reward_category` = VALUES(`reward_category`),
  `item_entry` = VALUES(`item_entry`),
  `quantity` = VALUES(`quantity`),
  `currency_key` = VALUES(`currency_key`),
  `currency_cost` = VALUES(`currency_cost`),
  `purchase_enabled` = VALUES(`purchase_enabled`),
  `required_league_id` = VALUES(`required_league_id`),
  `required_dungeon_id` = VALUES(`required_dungeon_id`),
  `required_rating` = VALUES(`required_rating`),
  `required_capstone_tier` = VALUES(`required_capstone_tier`),
  `require_timed_clear` = VALUES(`require_timed_clear`),
  `require_zero_death` = VALUES(`require_zero_death`),
  `claim_limit_per_account` = VALUES(`claim_limit_per_account`),
  `sort_order` = VALUES(`sort_order`),
  `enabled` = VALUES(`enabled`);

INSERT INTO `dl_reward_catalog_items` (`reward_id`, `item_entry`, `quantity`, `description`)
SELECT `reward_id`, `item_entry`, `quantity`, 'Primary reward item'
  FROM `dl_reward_catalog`
 WHERE `season_id` = 1
   AND `item_entry` IS NOT NULL
   AND `reward_key` IN (
     'cinder_tiger',
     'flamebound_tabard',
     'cinder_forged_cloak',
     'ragefire_pennant',
     'ashen_trailstone',
     'founding_flame_title',
     'ragefire_runner_title',
     'flawless_flame_title',
     'ragefire_teleport_scroll',
     'training_hall_return_scroll',
     'field_repair_voucher',
     'respec_voucher',
     'weekly_cinder_supply_cache',
     'founding_armament_token',
     'ashen_armor_token',
     'cinderforged_weapon_token',
     'ragefire_trinket_core',
     'molten_thread'
   )
ON DUPLICATE KEY UPDATE
  `quantity` = VALUES(`quantity`),
  `description` = VALUES(`description`);
