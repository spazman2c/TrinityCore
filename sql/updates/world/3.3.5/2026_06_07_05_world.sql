-- Private Server X Season 1 RFC: stronger Molten Core silhouette pass.
-- Second presentation pass after in-game review showed the first pass was too
-- Flamewaker-heavy. This uses distinct MC boss displays for bosses and broader
-- trash silhouettes.

UPDATE `creature_template`
   SET `name` = CASE `entry`
        WHEN 11318 THEN 'Cindermaw Hound'
        WHEN 11319 THEN 'Ashwake Firecaller'
        WHEN 11320 THEN 'Coreburrow Slagspawn'
        WHEN 11321 THEN 'Living Core Spark'
        WHEN 11322 THEN 'Ashenblade Acolyte'
        WHEN 11323 THEN 'Obsidian Flameguard'
        WHEN 11324 THEN 'Cinderbound Warlock'
        WHEN 11517 THEN 'Gral''kor the Corebreaker'
        WHEN 11518 THEN 'Vhal''zur the Flamebinder'
        WHEN 11519 THEN 'Skarthis the Ashstalker'
        WHEN 11520 THEN 'Thar''goran the Incinerator'
        WHEN 43310 THEN 'Obsidian Wardbreaker'
        WHEN 43311 THEN 'Cinderlash Firelord'
        WHEN 43312 THEN 'Ember Riftcaller'
        WHEN 43313 THEN 'Living Core Spark'
        ELSE `name`
       END,
       `modelid1` = CASE `entry`
        WHEN 11318 THEN 12168  -- Core Hound
        WHEN 11319 THEN 12231  -- Firelord
        WHEN 11320 THEN 2172   -- Lava Spawn
        WHEN 11321 THEN 12190  -- Flame Imp
        WHEN 11322 THEN 12030  -- Flamewaker
        WHEN 11323 THEN 5488   -- Flameguard
        WHEN 11324 THEN 12029  -- Majordomo Executus-style robed caster
        WHEN 11517 THEN 12110  -- Garr boss display
        WHEN 11518 THEN 13031  -- Lucifron boss display
        WHEN 11519 THEN 13032  -- Shazzrah boss display
        WHEN 11520 THEN 11986  -- Golemagg boss display
        WHEN 43310 THEN 8269   -- Molten Giant
        WHEN 43311 THEN 12231  -- Firelord
        WHEN 43312 THEN 13030  -- Sulfuron/Gehennas-style caster
        WHEN 43313 THEN 12190  -- Flame Imp
        ELSE `modelid1`
       END,
       `modelid2` = 0,
       `modelid3` = 0,
       `modelid4` = 0,
       `scale` = CASE `entry`
        WHEN 11318 THEN 0.28
        WHEN 11319 THEN 0.30
        WHEN 11320 THEN 0.78
        WHEN 11321 THEN 0.55
        WHEN 11322 THEN 0.46
        WHEN 11323 THEN 0.62
        WHEN 11324 THEN 0.58
        WHEN 11517 THEN 0.46
        WHEN 11518 THEN 0.76
        WHEN 11519 THEN 0.72
        WHEN 11520 THEN 0.36
        WHEN 43310 THEN 0.36
        WHEN 43311 THEN 0.42
        WHEN 43312 THEN 0.58
        WHEN 43313 THEN 0.50
        ELSE `scale`
       END,
       `VerifiedBuild` = 12340
 WHERE `entry` IN
       (11318, 11319, 11320, 11321, 11322, 11323, 11324,
        11517, 11518, 11519, 11520, 43310, 43311, 43312, 43313);

UPDATE `creature`
   SET `modelid` = 0
 WHERE `id` IN
       (11318, 11319, 11320, 11321, 11322, 11323, 11324,
        11517, 11518, 11519, 11520, 43310, 43311, 43312, 43313);

UPDATE `creature_text`
   SET `Text` = REPLACE(`Text`, 'Cindermaw delvers', 'Cindermaw hounds'),
       `comment` = REPLACE(`comment`, 'Delver', 'Hound')
 WHERE `CreatureID` = 11517;

UPDATE `creature_text`
   SET `Text` = REPLACE(`Text`, 'Cindermaw reinforcements', 'Cindermaw hounds'),
       `comment` = REPLACE(`comment`, 'Cinderlash', 'Cinderlash Firelord')
 WHERE `CreatureID` IN (43310, 43311);

UPDATE `dl_dungeon_enemy_forces`
   SET `notes` = CASE `creature_entry`
        WHEN 11318 THEN 'Cindermaw Hound: fast melee pressure with a distinct core-hound silhouette.'
        WHEN 11319 THEN 'Ashwake Firecaller: firelord caster/healer priority target.'
        WHEN 11320 THEN 'Coreburrow Slagspawn: lava-spawn movement hazard.'
        WHEN 11321 THEN 'Living Core Spark: flame-imp fire hazard.'
        WHEN 11322 THEN 'Ashenblade Acolyte: Flamewaker-style baseline caster forces.'
        WHEN 11323 THEN 'Obsidian Flameguard: high-threat melee control target.'
        WHEN 11324 THEN 'Cinderbound Warlock: robed MC caster and summon priority target.'
        WHEN 11517 THEN 'Gral''kor uses Garr''s boss silhouette and is tracked as a boss objective.'
        WHEN 11518 THEN 'Vhal''zur uses Lucifron''s boss silhouette and is tracked as a boss objective.'
        WHEN 11519 THEN 'Skarthis uses Shazzrah''s boss silhouette and is tracked as a boss objective.'
        WHEN 11520 THEN 'Thar''goran uses Golemagg''s boss silhouette and is tracked as a boss objective.'
        WHEN 43310 THEN 'Obsidian Wardbreaker lieutenant: scaled Molten Giant tank knockback check.'
        WHEN 43311 THEN 'Cinderlash Firelord lieutenant: scaled Firelord movement and molten add check.'
        WHEN 43312 THEN 'Ember Riftcaller lieutenant: MC caster silhouette interrupt and add-control check.'
        WHEN 43313 THEN 'Living Core Spark: flame-imp custom RFC fire hazard entry.'
        ELSE `notes`
       END
 WHERE `dungeon_id` = 1001
   AND `creature_entry` IN
       (11318, 11319, 11320, 11321, 11322, 11323, 11324,
        11517, 11518, 11519, 11520, 43310, 43311, 43312, 43313);
