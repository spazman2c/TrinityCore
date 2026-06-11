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

#include "ScriptMgr.h"
#include "ChatPackets.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "WorldSession.h"
#include <sstream>
#include <string>

namespace
{
struct DungeonTeleport
{
    char const* Name;
    char const* Status;
    uint32 MapId;
    float X;
    float Y;
    float Z;
    float O;
    bool Active;
};

constexpr uint32 GossipTextId = 68;
constexpr uint32 DestinationActionBase = GOSSIP_ACTION_INFO_DEF;
constexpr uint32 InfoActionBase = GOSSIP_ACTION_INFO_DEF + 1000;
constexpr char const* DungeonPatchPrefix = "NSD";
constexpr uint32 SpellCinderwake = 910201;
constexpr uint32 SpellMoltenCommand = 910203;
constexpr uint32 StartingZoneMap = 0;
constexpr float StartingZoneX = -8225.103516f;
constexpr float StartingZoneY = -138.197281f;
constexpr float StartingZoneZ = 235.701996f;
constexpr float StartingZoneO = 2.035296f;
constexpr uint32 RagefireChasmMap = 389;
constexpr float RagefireChasmX = 2.144678f;
constexpr float RagefireChasmY = -16.337450f;
constexpr float RagefireChasmZ = -18.181616f;
constexpr float RagefireChasmO = 4.728135f;

DungeonTeleport constexpr DungeonTeleports[] =
{
    { "Ragefire Chasm", "Active", RagefireChasmMap, RagefireChasmX, RagefireChasmY, RagefireChasmZ, RagefireChasmO, true },
    { "The Deadmines", "Coming Soon", 0, -11208.0f, 1676.41f, 24.5716f, 4.71238f, false },
    { "Shadowfang Keep", "Coming Soon", 0, -234.675f, 1561.63f, 76.892f, 1.240f, false },
    { "Wailing Caverns", "Coming Soon", 1, -751.131f, -2213.33f, 17.028f, 2.799f, false }
};

constexpr uint32 DungeonTeleportCount = sizeof(DungeonTeleports) / sizeof(DungeonTeleports[0]);

std::string EscapeAddonField(std::string value)
{
    for (char& character : value)
        if (character == '|' || character == '\t' || character == '\n' || character == '\r')
            character = ' ';

    return value;
}

void SendTeleporterPatchMessage(Player* player, std::string const& payload)
{
    if (!player)
        return;

    WorldPackets::Chat::Chat packet;
    packet.Initialize(CHAT_MSG_WHISPER, LANG_ADDON, player, player, payload, 0, "", DEFAULT_LOCALE, DungeonPatchPrefix);
    player->SendDirectMessage(packet.Write());
}

void SendTeleporterPatchWindow(Player* player)
{
    std::ostringstream payload;
    payload << "TELEPORTER_OPEN|Season 1: Founding Trials|"
            << "Cinderwake|" << SpellCinderwake << "|Interface\\\\Icons\\\\Spell_Fire_FlameBlades|"
            << EscapeAddonField("Non-boss enemies mark players with Cinderwake. Spread out before the eruption splashes nearby allies.") << '|'
            << "Molten Command|" << SpellMoltenCommand << "|Interface\\\\Icons\\\\Spell_Fire_MoltenBlood|"
            << EscapeAddonField("Bosses carry Molten Command, pulse fire pressure, and empower nearby enemies.");

    SendTeleporterPatchMessage(player, payload.str());
}

bool TeleportToDestination(Player* player, DungeonTeleport const& destination)
{
    if (!player)
        return false;

    if (!destination.Active)
    {
        player->GetSession()->SendNotification("%s is %s and is not open yet.", destination.Name, destination.Status);
        return false;
    }

    if (!player->TeleportTo(destination.MapId, destination.X, destination.Y, destination.Z, destination.O))
    {
        player->GetSession()->SendNotification("Teleport failed. Please report this destination.");
        return false;
    }

    return true;
}
}

class npc_dungeon_teleporter : public CreatureScript
{
public:
    npc_dungeon_teleporter() : CreatureScript("npc_dungeon_teleporter") { }

    struct npc_dungeon_teleporterAI : public ScriptedAI
    {
        npc_dungeon_teleporterAI(Creature* creature) : ScriptedAI(creature) { }

        bool OnGossipHello(Player* player) override
        {
            ShowTeleportPage(player);
            return true;
        }

        bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
        {
            uint32 const action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);

            if (action >= InfoActionBase)
            {
                ShowTeleportPage(player);
                return true;
            }

            if (action >= DestinationActionBase && action < DestinationActionBase + DungeonTeleportCount)
            {
                DungeonTeleport const& destination = DungeonTeleports[action - DestinationActionBase];
                CloseGossipMenuFor(player);
                TeleportToDestination(player, destination);
                return true;
            }

            if (action != DestinationActionBase)
            {
                CloseGossipMenuFor(player);
                return true;
            }

            return true;
        }

    private:
        void ShowTeleportPage(Player* player) const
        {
            ClearGossipMenuFor(player);

            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "League Season 1: Founding Trials", GOSSIP_SENDER_MAIN, InfoActionBase);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Active dungeon: Ragefire Chasm", GOSSIP_SENDER_MAIN, InfoActionBase + 1);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "New here? Speak to the Start Here Advisor in the hub or Training Hall.", GOSSIP_SENDER_MAIN, InfoActionBase + 4);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Affix Slot 1: Coming soon", GOSSIP_SENDER_MAIN, InfoActionBase + 2);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Affix Slot 2: Coming soon", GOSSIP_SENDER_MAIN, InfoActionBase + 3);

            for (uint32 i = 0; i < DungeonTeleportCount; ++i)
            {
                DungeonTeleport const& destination = DungeonTeleports[i];
                std::string label = std::string(destination.Active ? "Enter " : "") + destination.Name;
                if (!destination.Active)
                    label += std::string(" - ") + destination.Status;

                AddGossipItemFor(player, destination.Active ? GOSSIP_ICON_TAXI : GOSSIP_ICON_CHAT, label.c_str(), GOSSIP_SENDER_MAIN, DestinationActionBase + i);
            }

            SendGossipMenuFor(player, GossipTextId, me->GetGUID());
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_dungeon_teleporterAI(creature);
    }
};

class npc_dungeon_teleporter_player : public PlayerScript
{
public:
    npc_dungeon_teleporter_player() : PlayerScript("npc_dungeon_teleporter_player") { }

    void OnChat(Player* player, uint32 type, uint32 lang, std::string& msg, Player* /*receiver*/) override
    {
        if (!player || type != CHAT_MSG_WHISPER || lang != LANG_ADDON)
            return;

        // Teleports are handled by gossip and .home; loose AddOns should not drive them.
        return;

        std::string const prefix = std::string(DungeonPatchPrefix) + '\t';
        std::string command = msg;
        if (command.rfind(prefix, 0) == 0)
            command = command.substr(prefix.size());

        if (command == "TELEPORTER_OPEN")
        {
            SendTeleporterPatchWindow(player);
            return;
        }

        if (command == "TELEPORT_HOME")
        {
            if (!player->TeleportTo(StartingZoneMap, StartingZoneX, StartingZoneY, StartingZoneZ, StartingZoneO))
                player->GetSession()->SendNotification("Teleport failed. Please try again in a moment.");
            return;
        }

        if (command.rfind("TELEPORT|", 0) != 0)
            return;

        uint32 index = 0;
        try
        {
            index = uint32(std::stoul(command.substr(9)));
        }
        catch (...)
        {
            player->GetSession()->SendNotification("Invalid dungeon teleport selection.");
            return;
        }

        if (index >= DungeonTeleportCount)
        {
            player->GetSession()->SendNotification("Invalid dungeon teleport selection.");
            return;
        }

        TeleportToDestination(player, DungeonTeleports[index]);
    }
};

void AddSC_npc_dungeon_teleporter()
{
    new npc_dungeon_teleporter();
    new npc_dungeon_teleporter_player();
}
