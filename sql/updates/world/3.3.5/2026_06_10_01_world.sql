-- Private Server X: simplify Syndralis gear tokens now that the Capstone Gear Armory
-- spends only the Founding Armor Token for ranked Tier 1 purchases.

UPDATE `item_template`
SET `name` = 'Founding Armor Token',
    `description` = 'Season 1 armor token spent at the Capstone Gear Armory for ranked Tier 1 gear.',
    `stackable` = 20,
    `VerifiedBuild` = 12340
WHERE `entry` = 913301;

UPDATE `dl_reward_catalog`
SET `purchase_enabled` = 0,
    `enabled` = 0,
    `description` = 'Retired placeholder token; the live Capstone Gear Armory uses Founding Armor Tokens.',
    `sort_order` = 9990
WHERE `season_id` = 1
  AND `reward_key` IN (
    'founding_armament_token',
    'cinderforged_weapon_token',
    'ragefire_trinket_core',
    'molten_thread'
  );

UPDATE `dl_reward_catalog`
SET `name` = 'Founding Armor Token',
    `description` = 'Single armor token spent at the Capstone Gear Armory for ranked Tier 1 gear.',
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

UPDATE `dl_reward_catalog_items` `items`
JOIN `dl_reward_catalog` `catalog` ON `catalog`.`reward_id` = `items`.`reward_id`
SET `items`.`quantity` = 1,
    `items`.`description` = 'Capstone Gear Armory armor token'
WHERE `catalog`.`season_id` = 1
  AND `catalog`.`reward_key` = 'ashen_armor_token'
  AND `items`.`item_entry` = 913301;
