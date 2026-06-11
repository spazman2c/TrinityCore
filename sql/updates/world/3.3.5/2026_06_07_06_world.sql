-- Private Server X Season 1 RFC: align names with the active MC display models.
-- This is a naming-only follow-up to keep nameplates/objectives/text coherent
-- with the second visual pass.

UPDATE `creature_template`
   SET `name` = CASE `entry`
        WHEN 11318 THEN 'Cindermaw Core Hound'
        WHEN 11319 THEN 'Ashwake Firelord'
        WHEN 11320 THEN 'Coreburrow Slagspawn'
        WHEN 11321 THEN 'Living Flame Imp'
        WHEN 11322 THEN 'Ashenblade Flamewaker'
        WHEN 11323 THEN 'Obsidian Flameguard'
        WHEN 11324 THEN 'Ashenblade Hierophant'
        WHEN 11517 THEN 'Gral''kor the Corebreaker'
        WHEN 11518 THEN 'Vhal''zur the Flamebinder'
        WHEN 11519 THEN 'Skarthis the Spellshade'
        WHEN 11520 THEN 'Thar''goran the Incinerator'
        WHEN 43310 THEN 'Obsidian Wardbreaker'
        WHEN 43311 THEN 'Cinderlash Firelord'
        WHEN 43312 THEN 'Ember Riftcaller'
        WHEN 43313 THEN 'Living Flame Imp'
        ELSE `name`
       END,
       `VerifiedBuild` = 12340
 WHERE `entry` IN
       (11318, 11319, 11320, 11321, 11322, 11323, 11324,
        11517, 11518, 11519, 11520, 43310, 43311, 43312, 43313);

UPDATE `dl_dungeon_enemy_forces`
   SET `notes` = CASE `creature_entry`
        WHEN 11318 THEN 'Cindermaw Core Hound: fast melee pressure with a clear core-hound silhouette.'
        WHEN 11319 THEN 'Ashwake Firelord: scaled firelord caster/healer priority target.'
        WHEN 11320 THEN 'Coreburrow Slagspawn: lava-spawn movement hazard.'
        WHEN 11321 THEN 'Living Flame Imp: flame-imp fire hazard.'
        WHEN 11322 THEN 'Ashenblade Flamewaker: Flamewaker-style baseline caster forces.'
        WHEN 11323 THEN 'Obsidian Flameguard: Flameguard melee control target.'
        WHEN 11324 THEN 'Ashenblade Hierophant: Majordomo-style robed caster and summon priority target.'
        WHEN 11517 THEN 'Gral''kor uses Garr''s boss silhouette and is tracked as a boss objective.'
        WHEN 11518 THEN 'Vhal''zur uses Lucifron''s boss silhouette and is tracked as a boss objective.'
        WHEN 11519 THEN 'Skarthis uses Shazzrah''s spellcaster silhouette and is tracked as a boss objective.'
        WHEN 11520 THEN 'Thar''goran uses Golemagg''s boss silhouette and is tracked as a boss objective.'
        WHEN 43310 THEN 'Obsidian Wardbreaker lieutenant: scaled Molten Giant tank knockback check.'
        WHEN 43311 THEN 'Cinderlash Firelord lieutenant: scaled Firelord movement and molten add check.'
        WHEN 43312 THEN 'Ember Riftcaller lieutenant: MC caster silhouette interrupt and add-control check.'
        WHEN 43313 THEN 'Living Flame Imp: flame-imp custom RFC fire hazard entry.'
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
        WHEN 11519 THEN 'Defeat Skarthis the Spellshade'
        ELSE `description`
       END
 WHERE `dungeon_id` = 1001
   AND `target_entry` IN (11517, 11518, 11519, 11520);

UPDATE `creature_text`
   SET `Text` = CASE
        WHEN `CreatureID` = 11517 AND `GroupID` = 3 THEN 'Core hounds, split them open!'
        WHEN `CreatureID` = 11517 AND `GroupID` = 6 THEN 'Cindermaw core hounds swarm the backline. Burn them down!'
        WHEN `CreatureID` = 11519 AND `GroupID` = 0 THEN 'Breathe deep. The spellshade works faster that way.'
        WHEN `CreatureID` = 11519 AND `GroupID` = 5 THEN 'Smoke hides the spellshade. Keep moving!'
        WHEN `CreatureID` = 43310 AND `GroupID` = 5 THEN 'Cindermaw core hounds rush the tunnel!'
        ELSE `Text`
       END,
       `comment` = CASE
        WHEN `CreatureID` = 11517 THEN REPLACE(REPLACE(`comment`, 'Hound', 'Core Hound'), 'Delver', 'Core Hound')
        WHEN `CreatureID` = 11519 THEN REPLACE(`comment`, 'Ashstalker', 'Spellshade')
        WHEN `CreatureID` = 43311 THEN REPLACE(REPLACE(`comment`, 'Cinderlash Firelord Firelord', 'Cinderlash Firelord'), 'Cinderlash Firelord', 'Cinderlash Firelord')
        ELSE `comment`
       END
 WHERE `CreatureID` IN (11517, 11519, 43310, 43311);
