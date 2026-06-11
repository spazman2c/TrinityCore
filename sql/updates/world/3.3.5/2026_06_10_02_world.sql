-- Private Server X: gearing/vendor cleanup after the Capstone Gear Armory review.
-- Keeps Syndralis and the armory data aligned with the live one-token rank 1 flow.

UPDATE `creature_template`
SET `name` = 'Syndralis the Ember Broker',
    `subname` = 'Cinder Sigil Rewards',
    `ScriptName` = 'npc_cinder_sigil_vendor',
    `VerifiedBuild` = 12340
WHERE `entry` = 43288;

DELETE FROM `psx_capstone1_weapon_gear`
WHERE `item_entry` BETWEEN 936001 AND 936062;

UPDATE `item_template`
SET `name` = 'Founding Armor Token',
    `description` = 'Season 1 token spent at the Capstone Gear Armory for rank 1 gear.',
    `stackable` = 20,
    `VerifiedBuild` = 12340
WHERE `entry` = 913301;

UPDATE `dl_reward_catalog`
SET `name` = 'Founding Armor Token',
    `description` = 'Single token spent at the Capstone Gear Armory for rank 1 gear.',
    `reward_type` = 'item',
    `reward_category` = 'gear_token',
    `item_entry` = 913301,
    `quantity` = 1,
    `currency_key` = 'cinder_sigil',
    `currency_cost` = 120,
    `purchase_enabled` = 1,
    `required_league_id` = 1,
    `required_dungeon_id` = 1001,
    `required_rating` = 0,
    `required_capstone_tier` = 0,
    `require_timed_clear` = 0,
    `require_zero_death` = 0,
    `claim_limit_per_account` = NULL,
    `sort_order` = 320,
    `enabled` = 1
WHERE `season_id` = 1
  AND `reward_key` = 'ashen_armor_token';

INSERT INTO `dl_reward_catalog_items` (`reward_id`, `item_entry`, `quantity`, `description`)
SELECT `reward_id`, 913301, 1, 'Capstone Gear Armory rank 1 token'
FROM `dl_reward_catalog`
WHERE `season_id` = 1
  AND `reward_key` = 'ashen_armor_token'
ON DUPLICATE KEY UPDATE
  `quantity` = VALUES(`quantity`),
  `description` = VALUES(`description`);
