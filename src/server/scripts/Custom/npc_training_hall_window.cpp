/*
 * Private Server X - Training Hall guide window.
 */

#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "WorldSession.h"

namespace
{
constexpr uint32 GossipTextId = 910010;
enum GuideAction : uint32
{
    ActionAdvisor = GOSSIP_ACTION_INFO_DEF + 1,
    ActionQueue,
    ActionAutoGear,
    ActionDungeon,
    ActionClose
};
}

class npc_training_hall_window_guide : public CreatureScript
{
public:
    npc_training_hall_window_guide() : CreatureScript("npc_training_hall_window_guide") { }

    struct npc_training_hall_window_guideAI : public ScriptedAI
    {
        npc_training_hall_window_guideAI(Creature* creature) : ScriptedAI(creature) { }

        bool OnGossipHello(Player* player) override
        {
            player->GetSession()->SendNotification("Training Hall Guide opened.");
            ShowFallbackGuide(player);
            return true;
        }

        bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
        {
            uint32 const action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);
            switch (action)
            {
                case ActionAdvisor:
                    Whisper(player, "The Start Here Advisor gives the Season 1 loop: choose a role, run RFC, claim rewards, upgrade, and repeat.");
                    ShowFallbackGuide(player);
                    return true;
                case ActionQueue:
                    Whisper(player, "The Queue Steward saves your role, applies starter gear if needed, and opens Dungeon Finder.");
                    ShowFallbackGuide(player);
                    return true;
                case ActionAutoGear:
                    Whisper(player, "Use Auto Gear at the Queue Steward before your first run if your starter loadout looks wrong.");
                    ShowFallbackGuide(player);
                    return true;
                case ActionDungeon:
                    Whisper(player, "Queue through Dungeon Finder first. If the queue window fails, the Dungeon Teleporter can still place you inside Ragefire Chasm. Use the Capstone Trial dummy lane when you want a key-level DPS check.");
                    ShowFallbackGuide(player);
                    return true;
                case ActionClose:
                default:
                    CloseGossipMenuFor(player);
                    return true;
            }
        }

    private:
        void Whisper(Player* player, char const* text) const
        {
            if (player)
                player->Whisper(text, LANG_UNIVERSAL, player);
        }

        void ShowFallbackGuide(Player* player) const
        {
            ClearGossipMenuFor(player);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Start Here: speak to the Advisor for season basics.", GOSSIP_SENDER_MAIN, ActionAdvisor);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Choose a role with the Queue Steward.", GOSSIP_SENDER_MAIN, ActionQueue);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Use Auto Gear before your first queue.", GOSSIP_SENDER_MAIN, ActionAutoGear);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Use .match queue solo or the Dungeon Teleporter.", GOSSIP_SENDER_MAIN, ActionDungeon);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Close.", GOSSIP_SENDER_MAIN, ActionClose);
            SendGossipMenuFor(player, GossipTextId, me->GetGUID());
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_training_hall_window_guideAI(creature);
    }
};

void AddSC_npc_training_hall_window()
{
    new npc_training_hall_window_guide();
}
