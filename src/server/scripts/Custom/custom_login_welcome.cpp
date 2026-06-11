/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 */

#include "ScriptMgr.h"
#include "Chat.h"
#include "DatabaseEnv.h"
#include "Player.h"

#include <string>

namespace
{
struct SeasonBriefing
{
    uint32 SeasonId = 0;
    std::string SeasonName = "Season information unavailable";
    std::string DungeonName = "No dungeon is currently open";
    std::string DungeonMode;
};

SeasonBriefing GetSeasonBriefing()
{
    SeasonBriefing briefing;

    QueryResult seasonResult = WorldDatabase.Query(
        "SELECT season_id, name "
        "FROM dl_seasons "
        "WHERE status = 'active' "
        "ORDER BY season_id DESC "
        "LIMIT 1");

    if (!seasonResult)
        return briefing;

    Field* seasonFields = seasonResult->Fetch();
    briefing.SeasonId = seasonFields[0].GetUInt32();
    briefing.SeasonName = seasonFields[1].GetString();

    QueryResult dungeonResult = WorldDatabase.PQuery(
        "SELECT display_name, mode "
        "FROM dl_dungeons "
        "WHERE season_id = {} AND enabled = 1 "
        "ORDER BY is_capstone ASC, league_id ASC, dungeon_id ASC "
        "LIMIT 1",
        briefing.SeasonId);

    if (!dungeonResult)
        return briefing;

    Field* dungeonFields = dungeonResult->Fetch();
    briefing.DungeonName = dungeonFields[0].GetString();
    briefing.DungeonMode = dungeonFields[1].GetString();
    return briefing;
}
}

class custom_login_welcome : public PlayerScript
{
public:
    custom_login_welcome() : PlayerScript("custom_login_welcome") { }

    void OnLogin(Player* player, bool firstLogin) override
    {
        if (!player)
            return;

        SeasonBriefing const briefing = GetSeasonBriefing();
        ChatHandler handler(player->GetSession());

        if (briefing.SeasonId)
            handler.PSendSysMessage("|cff00ccffCurrent season:|r %s", briefing.SeasonName.c_str());
        else
            handler.SendSysMessage("|cff00ccffCurrent season:|r No active season configured.");

        if (!briefing.DungeonMode.empty())
            handler.PSendSysMessage("|cff00ccffOpen dungeon:|r %s (%s)", briefing.DungeonName.c_str(), briefing.DungeonMode.c_str());
        else
            handler.PSendSysMessage("|cff00ccffOpen dungeon:|r %s", briefing.DungeonName.c_str());

        if (firstLogin)
            handler.SendSysMessage("|cff00ff99Start here:|r speak to the Start Here Advisor near the Training Hall Guide, then save a role with the Queue Steward.");
        else
            handler.SendSysMessage("|cff00ff99Need direction?|r use .start or .home for the hub, or visit the Training Hall Advisor and Queue Steward.");
    }
};

void AddSC_custom_login_welcome()
{
    new custom_login_welcome();
}
