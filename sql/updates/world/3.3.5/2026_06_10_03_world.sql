-- Private Server X: RFC encounter script wiring and keystone placement follow-up.
-- Ensures every RFC overhaul C++ AI is attached to its creature template and
-- makes the active RFC keystone placement point at the live static orb spawn.

UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = CASE `entry`
      WHEN 11318 THEN 'npc_ns_rfc_trogg'
      WHEN 11319 THEN 'npc_ns_rfc_shaman'
      WHEN 11320 THEN 'npc_ns_rfc_borer_elemental'
      WHEN 11321 THEN 'npc_ns_rfc_borer_elemental'
      WHEN 11322 THEN 'npc_ns_rfc_cultist'
      WHEN 11323 THEN 'npc_ns_rfc_enforcer'
      WHEN 11324 THEN 'npc_ns_rfc_warlock'
      WHEN 11517 THEN 'boss_ns_rfc_oggleflint'
      WHEN 11518 THEN 'boss_ns_rfc_jergosh'
      WHEN 11519 THEN 'boss_ns_rfc_bazzalan'
      WHEN 11520 THEN 'boss_ns_rfc_taragaman'
      WHEN 43310 THEN 'npc_ns_rfc_stonejaw_breaker'
      WHEN 43311 THEN 'npc_ns_rfc_emberlash_pyromancer'
      WHEN 43312 THEN 'npc_ns_rfc_riftcaller'
      WHEN 43313 THEN 'npc_ns_rfc_borer_elemental'
      ELSE `ScriptName`
    END,
    `VerifiedBuild` = 12340
WHERE `entry` IN (
  11318, 11319, 11320, 11321, 11322, 11323, 11324,
  11517, 11518, 11519, 11520,
  43310, 43311, 43312, 43313
);

UPDATE `dl_dungeon_placements`
SET `object_entry` = 244606,
    `spawn_guid` = 2134532,
    `position_x` = 0.650000,
    `position_y` = -13.900000,
    `position_z` = -18.181616,
    `orientation` = 4.728135,
    `notes` = 'Active RFC keystone object, offset to the player right of the staging point.'
WHERE `dungeon_id` = 1001
  AND `placement_role` = 'keystone';
