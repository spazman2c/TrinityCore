-- Private Server X Season 1 RFC: Molten Core-inspired creature visual/name pass.
-- Keeps existing encounter scripts and tuning intact while refreshing the
-- dungeon roster presentation.

UPDATE `creature_template`
   SET `name` = CASE `entry`
        WHEN 11318 THEN 'Cindermaw Delver'
        WHEN 11319 THEN 'Ashwake Mender'
        WHEN 11320 THEN 'Coreburrow Scorcher'
        WHEN 11321 THEN 'Living Core Spark'
        WHEN 11322 THEN 'Ashenblade Acolyte'
        WHEN 11323 THEN 'Obsidian Bladeguard'
        WHEN 11324 THEN 'Cinderbound Warlock'
        WHEN 11517 THEN 'Gral''kor the Corebreaker'
        WHEN 11518 THEN 'Vhal''zur the Flamebinder'
        WHEN 11519 THEN 'Skarthis the Ashstalker'
        WHEN 11520 THEN 'Thar''goran the Incinerator'
        WHEN 43310 THEN 'Obsidian Wardbreaker'
        WHEN 43311 THEN 'Cinderlash Pyromancer'
        WHEN 43312 THEN 'Ember Riftcaller'
        WHEN 43313 THEN 'Living Core Spark'
        ELSE `name`
       END,
       `subname` = CASE `entry`
        WHEN 11517 THEN 'Founding Trial'
        WHEN 11518 THEN 'Founding Trial'
        WHEN 11519 THEN 'Founding Trial'
        WHEN 11520 THEN 'Founding Trial'
        WHEN 43310 THEN 'Corebound Lieutenant'
        WHEN 43311 THEN 'Corebound Lieutenant'
        WHEN 43312 THEN 'Corebound Lieutenant'
        ELSE 'Corebound'
       END,
       `modelid1` = CASE `entry`
        WHEN 11318 THEN 5488   -- Flameguard
        WHEN 11319 THEN 13029  -- Flamewaker Healer
        WHEN 11320 THEN 2172   -- Lava Spawn
        WHEN 11321 THEN 12190  -- Flame Imp
        WHEN 11322 THEN 12030  -- Flamewaker
        WHEN 11323 THEN 12002  -- Flamewaker Elite
        WHEN 11324 THEN 13030  -- Gehennas/Sulfuron-style caster
        WHEN 11517 THEN 12162  -- Molten Destroyer
        WHEN 11518 THEN 13031  -- Lucifron
        WHEN 11519 THEN 13032  -- Shazzrah
        WHEN 11520 THEN 11986  -- Golemagg the Incinerator
        WHEN 43310 THEN 8269   -- Molten Giant
        WHEN 43311 THEN 13030  -- Sulfuron/Gehennas-style caster
        WHEN 43312 THEN 13032  -- Shazzrah-style rift caster
        WHEN 43313 THEN 2172   -- Lava Spawn
        ELSE `modelid1`
       END,
       `modelid2` = 0,
       `modelid3` = 0,
       `modelid4` = 0,
       `scale` = CASE `entry`
        WHEN 11318 THEN 0.58
        WHEN 11319 THEN 0.46
        WHEN 11320 THEN 0.78
        WHEN 11321 THEN 0.55
        WHEN 11322 THEN 0.46
        WHEN 11323 THEN 0.56
        WHEN 11324 THEN 0.48
        WHEN 11517 THEN 0.40
        WHEN 11518 THEN 0.72
        WHEN 11519 THEN 0.68
        WHEN 11520 THEN 0.38
        WHEN 43310 THEN 0.36
        WHEN 43311 THEN 0.56
        WHEN 43312 THEN 0.56
        WHEN 43313 THEN 0.72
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

DELETE FROM `creature_text`
 WHERE `CreatureID` IN (11517, 11518, 11519, 11520, 43310, 43311, 43312);

INSERT INTO `creature_text`
(`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`)
VALUES
(11517, 0, 0, 'Stone breaks. Bone breaks faster.', 14, 0, 100, 0, 0, 0, 0, 3, 'Gral''kor aggro'),
(11517, 1, 0, 'The ceiling answers my call.', 14, 0, 100, 0, 0, 0, 0, 3, 'Gral''kor 70'),
(11517, 2, 0, 'Stand before the Corebreaker.', 14, 0, 100, 0, 0, 0, 0, 3, 'Gral''kor 40'),
(11517, 3, 0, 'Delvers, split them open!', 14, 0, 100, 0, 0, 0, 0, 3, 'Gral''kor 20'),
(11517, 4, 0, 'Gral''kor raises his mace. Move from the frontal smash!', 41, 0, 100, 0, 0, 0, 0, 3, 'Gral''kor Stonebreaker Combo'),
(11517, 5, 0, 'Loose stone falls from above. Keep moving!', 41, 0, 100, 0, 0, 0, 0, 3, 'Gral''kor Falling Rubble'),
(11517, 6, 0, 'Cindermaw delvers swarm the backline. Burn them down!', 41, 0, 100, 0, 0, 0, 0, 3, 'Gral''kor Delver Warcall'),

(11520, 0, 0, 'The core hungers, and I feed it heroes.', 14, 0, 100, 0, 0, 0, 0, 3, 'Thar''goran aggro'),
(11520, 1, 0, 'Run. The fire has your scent.', 14, 0, 100, 0, 0, 0, 0, 3, 'Thar''goran 70'),
(11520, 2, 0, 'Stand together, or burn alone!', 14, 0, 100, 0, 0, 0, 0, 3, 'Thar''goran 40'),
(11520, 3, 0, 'Everything burns now!', 14, 0, 100, 0, 0, 0, 0, 3, 'Thar''goran 20'),
(11520, 4, 0, 'An expanding fire ring erupts. Move out!', 41, 0, 100, 0, 0, 0, 0, 3, 'Thar''goran ring'),
(11520, 5, 0, 'Molten heat gathers on the group. Soak together!', 41, 0, 100, 0, 0, 0, 0, 3, 'Thar''goran soak'),
(11520, 6, 0, 'Fel flame rolls across the platform!', 41, 0, 100, 0, 0, 0, 0, 3, 'Thar''goran waves'),

(11518, 0, 0, 'The Ashenblade writes your names in shadow.', 14, 0, 100, 0, 0, 0, 0, 3, 'Vhal''zur aggro'),
(11518, 1, 0, 'The ritual anchors are set.', 14, 0, 100, 0, 0, 0, 0, 3, 'Vhal''zur 70'),
(11518, 2, 0, 'Chains for the reckless. Spread!', 14, 0, 100, 0, 0, 0, 0, 3, 'Vhal''zur 40'),
(11518, 3, 0, 'The breach opens. Servants, through!', 14, 0, 100, 0, 0, 0, 0, 3, 'Vhal''zur 20'),
(11518, 4, 0, 'Shadow chains bind the group. Spread!', 41, 0, 100, 0, 0, 0, 0, 3, 'Vhal''zur chains'),
(11518, 5, 0, 'An Ashenblade ritual begins. Interrupt or kill the servants!', 41, 0, 100, 0, 0, 0, 0, 3, 'Vhal''zur ritual'),
(11518, 6, 0, 'A void breach opens beneath Vhal''zur!', 41, 0, 100, 0, 0, 0, 0, 3, 'Vhal''zur breach'),

(11519, 0, 0, 'Breathe deep. The ash works faster that way.', 14, 0, 100, 0, 0, 0, 0, 3, 'Skarthis aggro'),
(11519, 1, 0, 'Venom will choose for me.', 14, 0, 100, 0, 0, 0, 0, 3, 'Skarthis 70'),
(11519, 2, 0, 'Smoke hides the blade.', 14, 0, 100, 0, 0, 0, 0, 3, 'Skarthis 40'),
(11519, 3, 0, 'Every shadow has my knife.', 14, 0, 100, 0, 0, 0, 0, 3, 'Skarthis 20'),
(11519, 4, 0, 'Venom mark blooms. Spread out!', 41, 0, 100, 0, 0, 0, 0, 3, 'Skarthis venom mark'),
(11519, 5, 0, 'Smoke hides the ambush. Keep moving!', 41, 0, 100, 0, 0, 0, 0, 3, 'Skarthis smoke ambush'),
(11519, 6, 0, 'False blades rush from the dark. Kill the decoys!', 41, 0, 100, 0, 0, 0, 0, 3, 'Skarthis false blades'),

(43310, 0, 0, 'This tunnel belongs to the core.', 14, 0, 100, 0, 0, 0, 0, 0, 'Obsidian Wardbreaker aggro'),
(43310, 2, 0, 'Obsidian Wardbreaker hardens his stance. Watch the cleave!', 41, 0, 100, 0, 0, 0, 0, 0, 'Obsidian Wardbreaker 40'),
(43310, 3, 0, 'Obsidian Wardbreaker starts a cave-in. Adds incoming!', 41, 0, 100, 0, 0, 0, 0, 0, 'Obsidian Wardbreaker 20'),
(43310, 4, 0, 'Obsidian Wardbreaker raises both fists for a tank knockback!', 41, 0, 100, 0, 0, 0, 0, 0, 'Obsidian Wardbreaker knockback'),
(43310, 5, 0, 'Cindermaw reinforcements rush the tunnel!', 41, 0, 100, 0, 0, 0, 0, 0, 'Obsidian Wardbreaker adds'),

(43311, 0, 0, 'The lava answers me.', 14, 0, 100, 0, 0, 0, 0, 0, 'Cinderlash aggro'),
(43311, 3, 0, 'The lava is loose!', 41, 0, 100, 0, 0, 0, 0, 0, 'Cinderlash 20'),
(43311, 4, 0, 'A fire ring expands. Move out!', 41, 0, 100, 0, 0, 0, 0, 0, 'Cinderlash ring'),
(43311, 5, 0, 'Molten guards climb from the chasm!', 41, 0, 100, 0, 0, 0, 0, 0, 'Cinderlash adds'),

(43312, 0, 0, 'The rift opens for the worthy.', 14, 0, 100, 0, 0, 0, 0, 0, 'Ember Riftcaller aggro'),
(43312, 3, 0, 'The breach tears wide!', 41, 0, 100, 0, 0, 0, 0, 0, 'Ember Riftcaller 20'),
(43312, 4, 0, 'Shadow chains mark a player. Spread!', 41, 0, 100, 0, 0, 0, 0, 0, 'Ember Riftcaller chains'),
(43312, 5, 0, 'Ashenblade servants answer the rift!', 41, 0, 100, 0, 0, 0, 0, 0, 'Ember Riftcaller adds');

UPDATE `dl_dungeon_enemy_forces`
   SET `notes` = CASE `creature_entry`
        WHEN 11318 THEN 'Cindermaw Delver: baseline melee forces.'
        WHEN 11319 THEN 'Ashwake Mender: healer/caster priority target.'
        WHEN 11320 THEN 'Coreburrow Scorcher: baseline movement hazard.'
        WHEN 11321 THEN 'Living Core Spark: baseline fire hazard.'
        WHEN 11322 THEN 'Ashenblade Acolyte: baseline caster forces.'
        WHEN 11323 THEN 'Obsidian Bladeguard: high-threat control target.'
        WHEN 11324 THEN 'Cinderbound Warlock: summon/caster priority target.'
        WHEN 11517 THEN 'Gral''kor is tracked as a boss objective, not enemy-forces filler.'
        WHEN 11518 THEN 'Vhal''zur is tracked as a boss objective, not enemy-forces filler.'
        WHEN 11519 THEN 'Skarthis is tracked as a boss objective, not enemy-forces filler.'
        WHEN 11520 THEN 'Thar''goran is tracked as a boss objective, not enemy-forces filler.'
        WHEN 43310 THEN 'Obsidian Wardbreaker lieutenant: tank knockback and reinforcement check.'
        WHEN 43311 THEN 'Cinderlash Pyromancer lieutenant: fire movement and molten add check.'
        WHEN 43312 THEN 'Ember Riftcaller lieutenant: interrupt and add-control check.'
        WHEN 43313 THEN 'Living Core Spark: custom RFC fire hazard entry to avoid stale client Unknown names.'
        ELSE `notes`
       END
 WHERE `dungeon_id` = 1001
   AND `creature_entry` IN
       (11318, 11319, 11320, 11321, 11322, 11323, 11324,
        11517, 11518, 11519, 11520, 43310, 43311, 43312, 43313);

UPDATE `dl_dungeon_objectives`
   SET `description` = CASE `target_entry`
        WHEN 11517 THEN 'Defeat Gral''kor the Corebreaker'
        WHEN 11520 THEN 'Defeat Thar''goran the Incinerator'
        WHEN 11518 THEN 'Defeat Vhal''zur the Flamebinder'
        WHEN 11519 THEN 'Defeat Skarthis the Ashstalker'
        ELSE `description`
       END
 WHERE `dungeon_id` = 1001
   AND `target_entry` IN (11517, 11518, 11519, 11520);
