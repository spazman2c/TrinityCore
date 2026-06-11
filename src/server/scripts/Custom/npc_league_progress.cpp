/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "ScriptMgr.h"
#include "Player.h"
#include "ScriptedCreature.h"

class npc_league_progress : public CreatureScript
{
public:
    npc_league_progress() : CreatureScript("npc_league_progress") { }

    struct npc_league_progressAI : public ScriptedAI
    {
        npc_league_progressAI(Creature* creature) : ScriptedAI(creature) { }

        bool OnGossipHello(Player* /*player*/) override
        {
            // The League Steward is owned by the NightScape TSWoW module.
            // Returning false lets DB/TSWoW gossip own the interaction if this
            // legacy script name is ever left on a creature template.
            return false;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_league_progressAI(creature);
    }
};

void AddSC_npc_league_progress()
{
    new npc_league_progress();
}
