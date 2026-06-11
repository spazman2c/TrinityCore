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

#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "WorldSession.h"

namespace
{
constexpr uint32 GossipTextId = 68;

enum AdvisorAction : uint32
{
    ActionChooseRole = GOSSIP_ACTION_INFO_DEF + 1,
    ActionPrepare,
    ActionEnterDungeon,
    ActionCompleteTrial,
    ActionRewards,
    ActionUpgrade,
    ActionClose
};
}

class npc_season_advisor : public CreatureScript
{
public:
    npc_season_advisor() : CreatureScript("npc_season_advisor") { }

    struct npc_season_advisorAI : public ScriptedAI
    {
        npc_season_advisorAI(Creature* creature) : ScriptedAI(creature) { }

        bool OnGossipHello(Player* player) override
        {
            ShowAdvisorMenu(player);
            return true;
        }

        bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
        {
            uint32 const action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);
            switch (action)
            {
                case ActionChooseRole:
                    Whisper(player, "Choose your role at the Queue Steward. The saved role drives matchmaking and dungeon loadout checks.");
                    break;
                case ActionPrepare:
                    Whisper(player, "Use the Training Hall to confirm gear, practice your role, and run Capstone Trial dummies.");
                    break;
                case ActionEnterDungeon:
                    Whisper(player, "Use .match queue solo for matchmaking, or the Dungeon Teleporter for direct Ragefire Chasm entry.");
                    break;
                case ActionCompleteTrial:
                    Whisper(player, "A valid run needs enemy forces, all bosses, and clean timing for stars and rating.");
                    break;
                case ActionRewards:
                    Whisper(player, "Cinder Sigils are account-wide. The reward broker converts bag sigils and sells season rewards.");
                    break;
                case ActionUpgrade:
                    Whisper(player, "Use the League Steward, reward broker, and capstone armory to track progress and upgrade gear.");
                    break;
                case ActionClose:
                default:
                    CloseGossipMenuFor(player);
                    return true;
            }

            ShowAdvisorMenu(player);
            return true;
        }

    private:
        void Whisper(Player* player, char const* text) const
        {
            if (player)
                player->Whisper(text, LANG_UNIVERSAL, player);
        }

        void ShowAdvisorMenu(Player* player) const
        {
            ClearGossipMenuFor(player);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "1. Choose a role", GOSSIP_SENDER_MAIN, ActionChooseRole);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "2. Prepare your character", GOSSIP_SENDER_MAIN, ActionPrepare);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "3. Enter Ragefire Chasm", GOSSIP_SENDER_MAIN, ActionEnterDungeon);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "4. Complete the trial", GOSSIP_SENDER_MAIN, ActionCompleteTrial);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "5. Claim rewards", GOSSIP_SENDER_MAIN, ActionRewards);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "6. Upgrade and repeat", GOSSIP_SENDER_MAIN, ActionUpgrade);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Close.", GOSSIP_SENDER_MAIN, ActionClose);
            SendGossipMenuFor(player, GossipTextId, me->GetGUID());
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_season_advisorAI(creature);
    }
};

void AddSC_npc_season_advisor()
{
    new npc_season_advisor();
}
