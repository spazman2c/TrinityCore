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

#include "Chat.h"
#include "Config.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "WorldSession.h"

using namespace Trinity::ChatCommands;

namespace
{
constexpr uint32 DefaultStartingZoneMap = 0;
constexpr float DefaultStartingZoneX = -8225.055664f;
constexpr float DefaultStartingZoneY = -138.286469f;
constexpr float DefaultStartingZoneZ = 235.702042f;
constexpr float DefaultStartingZoneO = 2.003877f;

bool TeleportToStartingZone(ChatHandler* handler)
{
    Player* player = handler->GetSession()->GetPlayer();
    if (!player)
        return false;

    uint32 const mapId = sConfigMgr->GetIntDefault("PrivateServerX.Start.Map", DefaultStartingZoneMap);
    float const x = sConfigMgr->GetFloatDefault("PrivateServerX.Start.X", DefaultStartingZoneX);
    float const y = sConfigMgr->GetFloatDefault("PrivateServerX.Start.Y", DefaultStartingZoneY);
    float const z = sConfigMgr->GetFloatDefault("PrivateServerX.Start.Z", DefaultStartingZoneZ);
    float const o = sConfigMgr->GetFloatDefault("PrivateServerX.Start.O", DefaultStartingZoneO);

    if (!player->TeleportTo(mapId, x, y, z, o))
    {
        handler->SendSysMessage("Teleport failed. Please try again in a moment.");
        return true;
    }

    handler->SendSysMessage("Returning you to the starting zone.");
    return true;
}
}

class custom_hub_commandscript : public CommandScript
{
public:
    custom_hub_commandscript() : CommandScript("custom_hub_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable commandTable =
        {
            { "start", HandleStartCommand, rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "home",  HandleHomeCommand,  rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No }
        };

        return commandTable;
    }

    static bool HandleStartCommand(ChatHandler* handler)
    {
        return TeleportToStartingZone(handler);
    }

    static bool HandleHomeCommand(ChatHandler* handler)
    {
        return TeleportToStartingZone(handler);
    }
};

void AddSC_custom_hub_commands()
{
    new custom_hub_commandscript();
}
