-- Private Server X Season 1: wire Ember Broker title rewards to real CharTitles.dbc IDs.
-- CharTitles rows are patched by scripts/patch-custom-title-dbc.py and shipped through patch-X.MPQ/patch-enUS-X.MPQ.

UPDATE `dl_reward_catalog`
   SET `title_id` = 178,
       `reward_type` = 'title',
       `item_entry` = 913005
 WHERE `season_id` = 1
   AND `reward_key` = 'founding_flame_title';

UPDATE `dl_reward_catalog`
   SET `title_id` = 179,
       `reward_type` = 'title',
       `item_entry` = 913006
 WHERE `season_id` = 1
   AND `reward_key` = 'ragefire_runner_title';

UPDATE `dl_reward_catalog`
   SET `title_id` = 180,
       `reward_type` = 'title',
       `item_entry` = 913007
 WHERE `season_id` = 1
   AND `reward_key` = 'flawless_flame_title';
