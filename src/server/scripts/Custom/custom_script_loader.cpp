/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// This is where scripts' loading functions should be declared:
void AddSC_custom_dungeon_challenge();
void AddSC_custom_client_query_warmup();
void AddSC_custom_dungeon_loadouts();
void AddSC_custom_dungeon_matchmaking();
void AddSC_custom_deadmines_iron_tide();
void AddSC_custom_ghost_wall_barrier();
void AddSC_custom_hub_commands();
void AddSC_custom_league_patch_bridge();
void AddSC_custom_login_welcome();
void AddSC_custom_rfc_overhaul();
void AddSC_custom_travel_portals();
void AddSC_npc_capstone_gear_vendor();
void AddSC_npc_cinder_sigil_vendor();
void AddSC_npc_dungeon_teleporter();
void AddSC_npc_league_progress();
void AddSC_npc_season_advisor();
void AddSC_npc_training_hall();
void AddSC_npc_training_hall_window();

// The name of this function should match:
// void Add${NameOfDirectory}Scripts()
void AddCustomScripts()
{
    AddSC_custom_dungeon_challenge();
    AddSC_custom_client_query_warmup();
    AddSC_custom_dungeon_loadouts();
    AddSC_custom_dungeon_matchmaking();
    AddSC_custom_deadmines_iron_tide();
    AddSC_custom_ghost_wall_barrier();
    AddSC_custom_hub_commands();
    AddSC_custom_league_patch_bridge();
    AddSC_custom_login_welcome();
    AddSC_custom_rfc_overhaul();
    AddSC_custom_travel_portals();
    AddSC_npc_capstone_gear_vendor();
    AddSC_npc_cinder_sigil_vendor();
    AddSC_npc_dungeon_teleporter();
    AddSC_npc_league_progress();
    AddSC_npc_season_advisor();
    AddSC_npc_training_hall();
    AddSC_npc_training_hall_window();
}
