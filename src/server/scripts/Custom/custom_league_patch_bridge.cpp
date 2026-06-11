/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY, to the extent permitted by law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 */

#include "ScriptMgr.h"
#include "Chat.h"
#include "ChatPackets.h"
#include "DatabaseEnv.h"
#include "Player.h"
#include "RBAC.h"
#include "WorldSession.h"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

using namespace Trinity::ChatCommands;

namespace
{
constexpr char const* LeaguePatchPrefix = "NSL";
constexpr uint32 ItemCinderSigil = 13652;
constexpr char const* IconCinderSigil = "Interface\\Icons\\INV_Elemental_Primal_Fire";
constexpr char const* IconDungeon = "Interface\\Icons\\INV_Misc_Map_01";
constexpr char const* IconCapstone = "Interface\\Icons\\INV_Misc_Key_03";
constexpr char const* IconChest = "Interface\\Icons\\INV_Misc_Chest_01";
constexpr char const* IconMount = "Interface\\Icons\\Ability_Mount_SpectralTiger";

std::string EscapeField(std::string value)
{
    for (char& c : value)
        if (c == '|' || c == '\t' || c == '\n' || c == '\r')
            c = ' ';

    return value;
}

std::string FormatDuration(uint32 seconds)
{
    return std::to_string(seconds / MINUTE) + "m " + std::to_string(seconds % MINUTE) + "s";
}

uint32 GetActiveSeasonId()
{
    if (QueryResult result = WorldDatabase.Query("SELECT season_id FROM dl_seasons WHERE status = 'active' ORDER BY season_id DESC LIMIT 1"))
        return result->Fetch()[0].GetUInt32();

    return 1;
}

int64 GetAccountCurrencyBalance(uint32 accountId, uint32 seasonId, char const* currencyKey)
{
    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT balance FROM dl_account_currency WHERE account_id = {} AND season_id = {} AND currency_key = '{}'",
        accountId, seasonId, currencyKey))
        return result->Fetch()[0].GetInt64();

    return 0;
}

int64 AddAccountCurrency(Player* player, uint32 seasonId, char const* currencyKey, uint32 amount, char const* reason)
{
    if (!player || amount == 0)
        return player ? GetAccountCurrencyBalance(player->GetSession()->GetAccountId(), seasonId, currencyKey) : 0;

    uint32 const accountId = player->GetSession()->GetAccountId();
    uint32 const characterGuid = player->GetGUID().GetCounter();

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_account_currency "
        "(account_id, season_id, currency_key, balance, total_earned, total_spent) "
        "VALUES ({}, {}, '{}', {}, {}, 0) "
        "ON DUPLICATE KEY UPDATE balance = balance + VALUES(balance), total_earned = total_earned + VALUES(total_earned)",
        accountId, seasonId, currencyKey, amount, amount);

    int64 const balanceAfter = GetAccountCurrencyBalance(accountId, seasonId, currencyKey);
    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_account_currency_ledger "
        "(account_id, character_guid, season_id, currency_key, delta_amount, balance_after, source_type, source_id, reason) "
        "VALUES ({}, {}, {}, '{}', {}, {}, 'script', NULL, '{}')",
        accountId, characterGuid, seasonId, currencyKey, int64(amount), balanceAfter, reason);

    return balanceAfter;
}

std::string GetLeagueName(uint32 seasonId, uint32 leagueId)
{
    if (QueryResult result = WorldDatabase.PQuery(
        "SELECT name FROM dl_leagues WHERE season_id = {} AND league_id = {} LIMIT 1",
        seasonId, leagueId))
        return result->Fetch()[0].GetString();

    return "League " + std::to_string(leagueId);
}

char const* GetRewardIcon(std::string const& rewardKey, std::string const& rewardType)
{
    if (rewardType == "mount")
        return IconMount;

    if (rewardKey.find("capstone") != std::string::npos)
        return IconCapstone;

    if (rewardKey.find("cache") != std::string::npos)
        return IconChest;

    return IconCinderSigil;
}

int64 AbsorbBagCinderSigils(Player* player, uint32 seasonId, bool notify)
{
    if (!player)
        return 0;

    uint32 const bagCount = player->GetItemCount(ItemCinderSigil);
    if (bagCount == 0)
        return GetAccountCurrencyBalance(player->GetSession()->GetAccountId(), seasonId, "cinder_sigil");

    int64 const balanceAfter = AddAccountCurrency(player, seasonId, "cinder_sigil", bagCount, "Converted physical Cinder Sigils into account balance");
    player->DestroyItemCount(ItemCinderSigil, bagCount, true, false);

    if (notify)
        player->GetSession()->SendNotification("Added %u Cinder Sigils to your account balance.", bagCount);

    return balanceAfter;
}

void SendPatchMessage(Player* player, std::string const& payload)
{
    WorldPackets::Chat::Chat packet;
    packet.Initialize(CHAT_MSG_WHISPER, LANG_ADDON, player, player, payload, 0, "", DEFAULT_LOCALE, LeaguePatchPrefix);
    player->SendDirectMessage(packet.Write());
}

void SendSummary(Player* player, uint32 seasonId)
{
    uint32 const characterGuid = player->GetGUID().GetCounter();
    uint32 const accountId = player->GetSession()->GetAccountId();

    uint32 runsCompleted = 0;
    uint32 bestScore = 0;
    uint32 rating = 0;
    uint32 leagueId = 1;
    uint32 highestLeagueId = 1;
    std::string lastRun = "none";

    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT core_clears, best_score, rating, current_league_id, highest_league_id, COALESCE(DATE_FORMAT(last_run_at, '%Y-%m-%d %H:%i'), 'none') "
        "FROM dl_account_season_progress WHERE season_id = {} AND account_id = {}",
        seasonId, accountId))
    {
        Field* fields = result->Fetch();
        runsCompleted = fields[0].GetUInt32();
        bestScore = fields[1].GetUInt32();
        rating = fields[2].GetUInt32();
        leagueId = fields[3].GetUInt32();
        highestLeagueId = fields[4].GetUInt32();
        lastRun = fields[5].GetString();
    }
    else if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT runs_completed, best_score, rating, league_id, COALESCE(DATE_FORMAT(last_run_at, '%Y-%m-%d %H:%i'), 'none') "
        "FROM dl_player_season_progress WHERE season_id = {} AND character_guid = {}",
        seasonId, characterGuid))
    {
        Field* fields = result->Fetch();
        runsCompleted = fields[0].GetUInt32();
        bestScore = fields[1].GetUInt32();
        rating = fields[2].GetUInt32();
        leagueId = fields[3].GetUInt32();
        highestLeagueId = leagueId;
        lastRun = fields[4].GetString();
    }

    int64 const foundingMarks = GetAccountCurrencyBalance(accountId, seasonId, "founding_mark");
    int64 const cinderSigils = AbsorbBagCinderSigils(player, seasonId, false);
    std::string const leagueName = GetLeagueName(seasonId, leagueId);
    std::string const highestLeagueName = GetLeagueName(seasonId, highestLeagueId);

    std::ostringstream payload;
    payload << "SUMMARY|" << seasonId << '|' << leagueId << '|' << runsCompleted << '|'
            << bestScore << '|' << rating << '|' << foundingMarks << '|' << cinderSigils << '|' << EscapeField(lastRun) << '|'
            << EscapeField(leagueName) << '|' << highestLeagueId << '|' << EscapeField(highestLeagueName);
    SendPatchMessage(player, payload.str());
}

uint32 GetAccountLeagueCoreClears(uint32 accountId, uint32 seasonId, uint32 leagueId)
{
    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT core_clears FROM dl_account_league_progress WHERE account_id = {} AND season_id = {} AND league_id = {}",
        accountId, seasonId, leagueId))
        return result->Fetch()[0].GetUInt32();

    return 0;
}

uint32 GetAccountLeagueRating(uint32 accountId, uint32 seasonId, uint32 leagueId)
{
    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT rating FROM dl_account_league_progress WHERE account_id = {} AND season_id = {} AND league_id = {}",
        accountId, seasonId, leagueId))
        return result->Fetch()[0].GetUInt32();

    return 0;
}

bool HasCapstoneGate(uint32 accountId, uint32 seasonId, uint32 leagueId, uint32 dungeonId, uint32 tier, bool requireTimed, bool hasMaxDeaths, uint32 maxDeaths)
{
    if (!dungeonId || !tier)
        return true;

    std::ostringstream query;
    query << "SELECT 1 FROM dl_capstone_unlocks "
          << "WHERE account_id = " << accountId
          << " AND season_id = " << seasonId
          << " AND league_id = " << leagueId
          << " AND capstone_dungeon_id = " << dungeonId
          << " AND capstone_tier >= " << tier;

    if (requireTimed)
        query << " AND timed = 1";
    if (hasMaxDeaths)
        query << " AND deaths <= " << maxDeaths;

    query << " LIMIT 1";
    return bool(CharacterDatabase.Query(query.str().c_str()));
}

void SendLeagueRows(Player* player, uint32 seasonId)
{
    uint32 const accountId = player->GetSession()->GetAccountId();
    uint32 currentLeagueId = 1;
    uint32 highestLeagueId = 1;
    if (QueryResult profile = CharacterDatabase.PQuery(
        "SELECT current_league_id, highest_league_id FROM dl_account_season_progress WHERE account_id = {} AND season_id = {}",
        accountId, seasonId))
    {
        Field* fields = profile->Fetch();
        currentLeagueId = std::max<uint32>(1, fields[0].GetUInt32());
        highestLeagueId = std::max<uint32>(currentLeagueId, fields[1].GetUInt32());
    }

    QueryResult leagues = WorldDatabase.PQuery(
        "SELECT league_id, slug, name, rank_order FROM dl_leagues WHERE season_id = {} ORDER BY rank_order",
        seasonId);
    if (!leagues)
        return;

    do
    {
        Field* fields = leagues->Fetch();
        uint32 const leagueId = fields[0].GetUInt32();
        std::string slug = fields[1].GetString();
        std::string name = fields[2].GetString();
        uint32 const rank = fields[3].GetUInt32();
        uint32 coreReq = 0;
        uint32 ratingReq = 0;
        uint32 capstoneDungeon = 0;
        uint32 capstoneTier = 0;
        bool requireTimed = false;
        bool hasMaxDeaths = false;
        uint32 maxDeaths = 0;
        std::string unlockText = "Highest unlocked league";

        if (QueryResult rule = WorldDatabase.PQuery(
            "SELECT required_core_clears, required_rating, COALESCE(required_capstone_dungeon_id, 0), required_capstone_tier, require_timed_clear, COALESCE(max_deaths, 4294967295), to_league_id "
            "FROM dl_league_unlock_rules WHERE season_id = {} AND from_league_id = {} AND enabled = 1 ORDER BY to_league_id LIMIT 1",
            seasonId, leagueId))
        {
            Field* ruleFields = rule->Fetch();
            coreReq = ruleFields[0].GetUInt32();
            ratingReq = ruleFields[1].GetUInt32();
            capstoneDungeon = ruleFields[2].GetUInt32();
            capstoneTier = ruleFields[3].GetUInt32();
            requireTimed = ruleFields[4].GetBool();
            maxDeaths = ruleFields[5].GetUInt32();
            hasMaxDeaths = maxDeaths != 4294967295U;
            unlockText = "Unlocks " + GetLeagueName(seasonId, ruleFields[6].GetUInt32());
        }

        uint32 const coreDone = GetAccountLeagueCoreClears(accountId, seasonId, leagueId);
        uint32 const rating = GetAccountLeagueRating(accountId, seasonId, leagueId);
        bool const capstoneDone = HasCapstoneGate(accountId, seasonId, leagueId, capstoneDungeon, capstoneTier, requireTimed, hasMaxDeaths, maxDeaths);
        char const* state = leagueId < currentLeagueId ? "complete" : (leagueId == currentLeagueId ? "current" : (leagueId <= highestLeagueId ? "unlocked" : "locked"));

        std::ostringstream payload;
        payload << "LEAGUE|" << leagueId << '|' << EscapeField(slug) << '|' << EscapeField(name) << '|'
                << rank << '|' << state << '|' << coreDone << '|' << coreReq << '|'
                << rating << '|' << ratingReq << '|' << (capstoneDone ? 1 : 0) << '|'
                << capstoneDungeon << '|' << capstoneTier << '|' << EscapeField(unlockText);
        SendPatchMessage(player, payload.str());
    } while (leagues->NextRow());
}

void SendProfile(Player* player, uint32 seasonId)
{
    uint32 const accountId = player->GetSession()->GetAccountId();
    uint32 currentLeagueId = 1;
    uint32 highestLeagueId = 1;
    uint32 rating = 0;
    uint32 bestScore = 0;
    uint32 coreClears = 0;
    uint32 capstoneClears = 0;
    uint32 highestCapstoneTier = 0;
    uint32 failedRuns = 0;
    uint32 abandonedRuns = 0;
    std::string lastRun = "none";

    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT current_league_id, highest_league_id, rating, best_score, core_clears, capstone_clears, highest_capstone_tier, failed_runs, abandoned_runs, "
        "COALESCE(DATE_FORMAT(last_run_at, '%Y-%m-%d %H:%i'), 'none') "
        "FROM dl_account_season_progress WHERE account_id = {} AND season_id = {}",
        accountId, seasonId))
    {
        Field* fields = result->Fetch();
        currentLeagueId = fields[0].GetUInt32();
        highestLeagueId = fields[1].GetUInt32();
        rating = fields[2].GetUInt32();
        bestScore = fields[3].GetUInt32();
        coreClears = fields[4].GetUInt32();
        capstoneClears = fields[5].GetUInt32();
        highestCapstoneTier = fields[6].GetUInt32();
        failedRuns = fields[7].GetUInt32();
        abandonedRuns = fields[8].GetUInt32();
        lastRun = fields[9].GetString();
    }

    std::ostringstream payload;
    payload << "PROFILE|" << accountId << '|' << seasonId << '|'
            << currentLeagueId << '|' << EscapeField(GetLeagueName(seasonId, currentLeagueId)) << '|'
            << highestLeagueId << '|' << EscapeField(GetLeagueName(seasonId, highestLeagueId)) << '|'
            << rating << '|' << bestScore << '|' << coreClears << '|'
            << capstoneClears << '|' << highestCapstoneTier << '|'
            << failedRuns << '|' << abandonedRuns << '|' << EscapeField(lastRun);
    SendPatchMessage(player, payload.str());
}

void SendDungeonCards(Player* player, uint32 seasonId)
{
    uint32 const accountId = player->GetSession()->GetAccountId();
    QueryResult result = WorldDatabase.PQuery(
        "SELECT dungeon_id, display_name, map_id, mode, target_time_seconds, enabled, is_capstone "
        "FROM dl_dungeons WHERE season_id = {} ORDER BY enabled DESC, is_capstone ASC, display_name",
        seasonId);

    if (!result)
    {
        SendPatchMessage(player, "DUNGEON_EMPTY");
        return;
    }

    do
    {
        Field* fields = result->Fetch();
        uint32 const dungeonId = fields[0].GetUInt32();
        std::string const name = fields[1].GetString();
        uint32 const mapId = fields[2].GetUInt32();
        std::string const mode = fields[3].GetString();
        uint32 const targetSeconds = fields[4].GetUInt32();
        uint32 const enabled = fields[5].GetUInt32();
        uint32 const isCapstone = fields[6].GetUInt32();
        uint64 runs = 0;
        uint32 bestScore = 0;
        uint32 bestTime = 0;
        uint32 bestStars = 0;
        uint32 bestCapstone = 0;

        if (QueryResult stats = CharacterDatabase.PQuery(
            "SELECT COUNT(*), COALESCE(MAX(e.score), 0), COALESCE(MIN(NULLIF(e.duration_seconds, 0)), 0), COALESCE(MAX(e.stars), 0), COALESCE(MAX(e.capstone_tier), 0) "
            "FROM dl_leaderboard_entries e JOIN dl_run_members m ON m.run_id = e.run_id "
            "WHERE m.account_id = {} AND e.season_id = {} AND e.dungeon_id = {} AND e.state = 'completed' AND e.is_valid = 1 AND e.archived = 0",
            accountId, seasonId, dungeonId))
        {
            Field* statFields = stats->Fetch();
            runs = statFields[0].GetUInt64();
            bestScore = statFields[1].GetUInt32();
            bestTime = statFields[2].GetUInt32();
            bestStars = statFields[3].GetUInt32();
            bestCapstone = statFields[4].GetUInt32();
        }

        std::ostringstream payload;
        payload << "DUNGEON|" << dungeonId << '|' << EscapeField(name) << '|' << mapId << '|'
                << EscapeField(mode) << '|' << FormatDuration(targetSeconds) << '|' << enabled << '|'
                << isCapstone << '|' << runs << '|' << bestScore << '|'
                << (bestTime ? FormatDuration(bestTime) : "-") << '|' << bestStars << '|'
                << bestCapstone << '|' << IconDungeon;
        SendPatchMessage(player, payload.str());
    } while (result->NextRow());
}

void SendCapstoneStatus(Player* player, uint32 seasonId)
{
    uint32 const accountId = player->GetSession()->GetAccountId();
    QueryResult result = WorldDatabase.PQuery(
        "SELECT c.tier, c.display_name, c.item_entry, c.health_multiplier, c.damage_multiplier, c.creature_kill_count_required, c.one_star_time_seconds, "
        "c.dungeon_id, d.display_name "
        "FROM dl_capstones c "
        "JOIN dl_dungeons d ON d.season_id = c.season_id AND d.dungeon_id = c.dungeon_id AND d.enabled = 1 "
        "WHERE c.season_id = {} AND c.enabled = 1 "
        "ORDER BY d.league_id ASC, d.dungeon_id ASC, c.tier ASC",
        seasonId);

    if (!result)
    {
        SendPatchMessage(player, "CAPSTONE_EMPTY");
        return;
    }

    do
    {
        Field* fields = result->Fetch();
        uint32 const tier = fields[0].GetUInt32();
        std::string const name = fields[1].GetString();
        uint32 const itemEntry = fields[2].GetUInt32();
        std::string const hp = fields[3].GetString();
        std::string const damage = fields[4].GetString();
        uint32 const kills = fields[5].GetUInt32();
        uint32 const oneStar = fields[6].GetUInt32();
        uint32 const dungeonId = fields[7].GetUInt32();
        std::string const dungeonName = fields[8].GetString();
        bool unlocked = tier == 1;
        uint32 bestScore = 0;
        uint32 bestTime = 0;
        uint32 bestStars = 0;
        uint32 deaths = 0;

        if (QueryResult unlock = CharacterDatabase.PQuery(
            "SELECT score, clear_time_seconds, stars, deaths FROM dl_capstone_unlocks "
            "WHERE account_id = {} AND season_id = {} AND capstone_dungeon_id = {} AND capstone_tier >= {} "
            "ORDER BY capstone_tier ASC, score DESC LIMIT 1",
            accountId, seasonId, dungeonId, tier))
        {
            Field* unlockFields = unlock->Fetch();
            unlocked = true;
            bestScore = unlockFields[0].GetUInt32();
            bestTime = unlockFields[1].GetUInt32();
            bestStars = unlockFields[2].GetUInt32();
            deaths = unlockFields[3].GetUInt32();
        }

        std::ostringstream payload;
        payload << "CAPSTONE|" << tier << '|' << EscapeField(name) << '|' << itemEntry << '|'
                << EscapeField(hp) << '|' << EscapeField(damage) << '|' << kills << '|'
                << FormatDuration(oneStar) << '|' << (unlocked ? 1 : 0) << '|'
                << bestScore << '|' << (bestTime ? FormatDuration(bestTime) : "-") << '|'
                << bestStars << '|' << deaths << '|' << IconCapstone << '|'
                << dungeonId << '|' << EscapeField(dungeonName);
        SendPatchMessage(player, payload.str());
    } while (result->NextRow());
}

void SendSeasonRewards(Player* player, uint32 seasonId)
{
    uint32 const accountId = player->GetSession()->GetAccountId();
    QueryResult result = WorldDatabase.PQuery(
        "SELECT reward_key, name, reward_type, COALESCE(currency_key, ''), quantity, COALESCE(item_entry, 0), enabled "
        "FROM dl_reward_catalog WHERE season_id = {} ORDER BY enabled DESC, reward_id",
        seasonId);

    if (!result)
    {
        SendPatchMessage(player, "REWARD_EMPTY");
        return;
    }

    do
    {
        Field* fields = result->Fetch();
        std::string key = fields[0].GetString();
        std::string escapedKey = key;
        CharacterDatabase.EscapeString(escapedKey);
        uint32 claimed = 0;

        if (QueryResult claims = CharacterDatabase.PQuery(
            "SELECT COUNT(*) FROM dl_reward_claims WHERE account_id = {} AND season_id = {} AND reward_key = '{}' AND status IN ('claimed', 'delivered')",
            accountId, seasonId, escapedKey))
            claimed = claims->Fetch()[0].GetUInt32();

        std::string const rewardType = fields[2].GetString();
        std::ostringstream payload;
        payload << "REWARD|" << EscapeField(key) << '|' << EscapeField(fields[1].GetString()) << '|'
                << EscapeField(rewardType) << '|' << EscapeField(fields[3].GetString()) << '|'
                << fields[4].GetUInt32() << '|' << fields[5].GetUInt32() << '|'
                << fields[6].GetUInt32() << '|' << claimed << '|' << GetRewardIcon(key, rewardType);
        SendPatchMessage(player, payload.str());
    } while (result->NextRow());
}

void SendCurrencyHistory(Player* player, uint32 seasonId)
{
    uint32 const accountId = player->GetSession()->GetAccountId();
    if (QueryResult currency = CharacterDatabase.PQuery(
        "SELECT currency_key, balance, total_earned, total_spent FROM dl_account_currency WHERE account_id = {} AND season_id = {} ORDER BY currency_key",
        accountId, seasonId))
    {
        do
        {
            Field* fields = currency->Fetch();
            std::ostringstream payload;
            payload << "CURRENCY|" << EscapeField(fields[0].GetString()) << '|'
                    << fields[1].GetInt64() << '|' << fields[2].GetUInt64() << '|'
                    << fields[3].GetUInt64() << '|' << IconCinderSigil;
            SendPatchMessage(player, payload.str());
        } while (currency->NextRow());
    }
    else
        SendPatchMessage(player, "CURRENCY_EMPTY");

    if (QueryResult ledger = CharacterDatabase.PQuery(
        "SELECT COALESCE(DATE_FORMAT(created_at, '%Y-%m-%d %H:%i'), ''), currency_key, delta_amount, balance_after, source_type, COALESCE(reason, '') "
        "FROM dl_account_currency_ledger WHERE account_id = {} AND season_id = {} ORDER BY created_at DESC, ledger_id DESC LIMIT 12",
        accountId, seasonId))
    {
        do
        {
            Field* fields = ledger->Fetch();
            std::ostringstream payload;
            payload << "LEDGER|" << EscapeField(fields[0].GetString()) << '|'
                    << EscapeField(fields[1].GetString()) << '|' << fields[2].GetInt64() << '|'
                    << fields[3].GetInt64() << '|' << EscapeField(fields[4].GetString()) << '|'
                    << EscapeField(fields[5].GetString());
            SendPatchMessage(player, payload.str());
        } while (ledger->NextRow());
    }
    else
        SendPatchMessage(player, "LEDGER_EMPTY");
}

void SendLastRunSummary(Player* player, uint32 seasonId)
{
    uint32 const accountId = player->GetSession()->GetAccountId();
    QueryResult result = CharacterDatabase.PQuery(
        "SELECT e.run_id, e.state, e.score, e.duration_seconds, e.deaths, e.completion_percent, e.bosses_killed, e.bosses_required, e.stars, e.capstone_tier, "
        "COALESCE(DATE_FORMAT(e.completed_at, '%Y-%m-%d %H:%i'), ''), e.league_id, COALESCE(SUM(rc.currency_amount), 0) "
        "FROM dl_leaderboard_entries e "
        "JOIN dl_run_members m ON m.run_id = e.run_id "
        "LEFT JOIN dl_reward_claims rc ON rc.source_run_id = e.run_id AND rc.account_id = m.account_id AND rc.status IN ('claimed', 'delivered') "
        "WHERE m.account_id = {} AND e.season_id = {} AND e.archived = 0 "
        "GROUP BY e.run_id, e.state, e.score, e.duration_seconds, e.deaths, e.completion_percent, e.bosses_killed, e.bosses_required, e.stars, e.capstone_tier, e.completed_at, e.league_id "
        "ORDER BY e.completed_at DESC LIMIT 1",
        accountId, seasonId);

    if (!result)
    {
        SendPatchMessage(player, "LAST_RUN_EMPTY");
        return;
    }

    Field* fields = result->Fetch();
    std::ostringstream payload;
    payload << "LAST_RUN|" << fields[0].GetUInt64() << '|' << EscapeField(fields[1].GetString()) << '|'
            << fields[2].GetUInt32() << '|' << FormatDuration(fields[3].GetUInt32()) << '|'
            << fields[4].GetUInt32() << '|' << fields[5].GetUInt32() << '|'
            << fields[6].GetUInt32() << '/' << fields[7].GetUInt32() << '|'
            << fields[8].GetUInt32() << '|' << fields[9].GetUInt32() << '|'
            << EscapeField(fields[10].GetString()) << '|' << EscapeField(GetLeagueName(seasonId, fields[11].GetUInt32())) << '|'
            << fields[12].GetUInt32() << '|' << IconChest;
    SendPatchMessage(player, payload.str());
}

void SendLeaderboard(Player* player, uint32 seasonId)
{
    QueryResult result = CharacterDatabase.PQuery(
        "SELECT e.party_display, e.score, e.duration_seconds, e.deaths, e.dungeon_id, e.league_id, e.capstone_tier, "
        "COALESCE(NULLIF(e.party_composition, ''), 'No roles'), e.run_id, e.stars, e.completion_percent, e.bosses_killed, e.bosses_required, "
        "COALESCE(e.affixes, ''), COALESCE(e.party_names_json, '[]'), COALESCE(e.party_roles_json, '[]'), COALESCE(e.party_classes_json, '[]'), "
        "COALESCE((SELECT CONCAT('[', COALESCE(GROUP_CONCAT(COALESCE(m.damage_done, 0) ORDER BY m.character_guid SEPARATOR ','), ''), ']') FROM dl_run_members m WHERE m.run_id = e.run_id), '[]'), "
        "COALESCE((SELECT CONCAT('[', COALESCE(GROUP_CONCAT(COALESCE(m.healing_done, 0) ORDER BY m.character_guid SEPARATOR ','), ''), ']') FROM dl_run_members m WHERE m.run_id = e.run_id), '[]'), "
        "COALESCE((SELECT CONCAT('[', COALESCE(GROUP_CONCAT(COALESCE(m.damage_taken, 0) ORDER BY m.character_guid SEPARATOR ','), ''), ']') FROM dl_run_members m WHERE m.run_id = e.run_id), '[]') "
        "FROM dl_leaderboard_entries e "
        "WHERE e.season_id = {} AND e.state = 'completed' AND e.is_valid = 1 AND e.archived = 0 "
        "AND NULLIF(TRIM(e.party_display), '') IS NOT NULL AND LOWER(TRIM(e.party_display)) NOT IN ('unknown party', 'unknown') "
        "ORDER BY e.score DESC, e.duration_seconds ASC, e.deaths ASC, e.completed_at ASC "
        "LIMIT 50",
        seasonId);

    uint32 rank = 1;
    if (result)
    {
        do
        {
            Field* fields = result->Fetch();
            std::string partyDisplay = fields[0].GetString();
            std::string partyNameCheck = partyDisplay;
            std::transform(partyNameCheck.begin(), partyNameCheck.end(), partyNameCheck.begin(), [](unsigned char c) { return char(std::tolower(c)); });
            if (partyDisplay.empty() || partyNameCheck == "unknown party" || partyNameCheck == "unknown")
                continue;

            std::string const leagueName = GetLeagueName(seasonId, fields[5].GetUInt32());
            std::ostringstream payload;
            payload << "TOP|" << rank << '|' << EscapeField(partyDisplay) << '|'
                    << fields[1].GetUInt32() << '|' << FormatDuration(fields[2].GetUInt32()) << '|'
                    << fields[3].GetUInt32() << '|' << fields[4].GetUInt32() << '|'
                    << EscapeField(leagueName) << '|' << fields[6].GetUInt32() << '|'
                    << EscapeField(fields[7].GetString()) << '|' << fields[8].GetUInt64() << '|'
                    << fields[9].GetUInt32() << '|' << fields[10].GetUInt32() << '|'
                    << fields[11].GetUInt32() << '/' << fields[12].GetUInt32() << '|'
                    << EscapeField(fields[13].GetString()) << '|' << EscapeField(fields[14].GetString()) << '|'
                    << EscapeField(fields[15].GetString()) << '|' << EscapeField(fields[16].GetString()) << '|'
                    << EscapeField(fields[17].GetString()) << '|' << EscapeField(fields[18].GetString()) << '|'
                    << EscapeField(fields[19].GetString());
            SendPatchMessage(player, payload.str());
            ++rank;
        } while (result->NextRow());
    }

    if (rank == 1)
        SendPatchMessage(player, "TOP_EMPTY");
}

void SendRecent(Player* player, uint32 seasonId)
{
    uint32 const characterGuid = player->GetGUID().GetCounter();
    QueryResult result = CharacterDatabase.PQuery(
        "SELECT e.score, e.duration_seconds, e.deaths, COALESCE(DATE_FORMAT(e.completed_at, '%Y-%m-%d %H:%i'), ''), e.dungeon_id, e.league_id, "
        "e.capstone_tier, e.state, e.is_valid, COALESCE(e.invalid_reason, ''), COALESCE(NULLIF(e.party_composition, ''), 'No roles'), "
        "e.completion_percent, e.bosses_killed, e.bosses_required, e.stars, COALESCE(e.affixes, ''), "
        "COALESCE(e.party_names_json, '[]'), COALESCE(e.party_roles_json, '[]'), COALESCE(e.party_classes_json, '[]'), "
        "COALESCE((SELECT CONCAT('[', COALESCE(GROUP_CONCAT(COALESCE(ms.damage_done, 0) ORDER BY ms.character_guid SEPARATOR ','), ''), ']') FROM dl_run_members ms WHERE ms.run_id = e.run_id), '[]'), "
        "COALESCE((SELECT CONCAT('[', COALESCE(GROUP_CONCAT(COALESCE(ms.healing_done, 0) ORDER BY ms.character_guid SEPARATOR ','), ''), ']') FROM dl_run_members ms WHERE ms.run_id = e.run_id), '[]'), "
        "COALESCE((SELECT CONCAT('[', COALESCE(GROUP_CONCAT(COALESCE(ms.damage_taken, 0) ORDER BY ms.character_guid SEPARATOR ','), ''), ']') FROM dl_run_members ms WHERE ms.run_id = e.run_id), '[]') "
        "FROM dl_leaderboard_entries e "
        "JOIN dl_run_members m ON m.run_id = e.run_id "
        "WHERE e.season_id = {} AND m.character_guid = {} AND e.archived = 0 "
        "ORDER BY e.completed_at DESC LIMIT 25",
        seasonId, characterGuid);

    if (result)
    {
        do
        {
            Field* fields = result->Fetch();
            std::string const leagueName = GetLeagueName(seasonId, fields[5].GetUInt32());
            std::ostringstream payload;
            payload << "RECENT|" << fields[0].GetUInt32() << '|' << FormatDuration(fields[1].GetUInt32()) << '|'
                    << fields[2].GetUInt32() << '|' << EscapeField(fields[3].GetString()) << '|' << fields[4].GetUInt32() << '|'
                    << EscapeField(leagueName) << '|' << fields[6].GetUInt32() << '|'
                    << EscapeField(fields[7].GetString()) << '|' << fields[8].GetUInt32() << '|'
                    << EscapeField(fields[9].GetString()) << '|' << EscapeField(fields[10].GetString()) << '|'
                    << fields[11].GetUInt32() << '|' << fields[12].GetUInt32() << '/' << fields[13].GetUInt32() << '|'
                    << fields[14].GetUInt32() << '|' << EscapeField(fields[15].GetString()) << '|'
                    << EscapeField(fields[16].GetString()) << '|' << EscapeField(fields[17].GetString()) << '|'
                    << EscapeField(fields[18].GetString()) << '|' << EscapeField(fields[19].GetString()) << '|'
                    << EscapeField(fields[20].GetString()) << '|' << EscapeField(fields[21].GetString());
            SendPatchMessage(player, payload.str());
        } while (result->NextRow());
    }
    else
        SendPatchMessage(player, "RECENT_EMPTY");
}

void SendLeaguePayload(Player* player)
{
    uint32 const seasonId = GetActiveSeasonId();
    SendPatchMessage(player, "RESET");
    SendSummary(player, seasonId);
    SendLeagueRows(player, seasonId);
    SendProfile(player, seasonId);
    SendDungeonCards(player, seasonId);
    SendCapstoneStatus(player, seasonId);
    SendSeasonRewards(player, seasonId);
    SendCurrencyHistory(player, seasonId);
    SendLastRunSummary(player, seasonId);
    SendLeaderboard(player, seasonId);
    SendRecent(player, seasonId);
    SendPatchMessage(player, "END");
}

bool IsLeagueRequest(std::string const& msg)
{
    if (msg == "REQ")
        return true;

    std::string const prefix = std::string(LeaguePatchPrefix) + '\t';
    if (msg.rfind(prefix, 0) == 0 && msg.substr(prefix.size()) == "REQ")
        return true;

    return msg == std::string(LeaguePatchPrefix) + "REQ";
}

std::string TrimCopy(std::string value)
{
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), [](unsigned char c) { return !std::isspace(c); }));
    value.erase(std::find_if(value.rbegin(), value.rend(), [](unsigned char c) { return !std::isspace(c); }).base(), value.end());
    return value;
}

bool ParseRunMutationArgs(std::string_view args, uint64& runId, std::string& reason, char const* defaultReason)
{
    if (args.empty())
        return false;

    std::istringstream stream{ std::string(args) };
    if (!(stream >> runId))
        return false;

    std::getline(stream, reason);
    reason = TrimCopy(reason);
    if (reason.empty())
        reason = defaultReason;

    return true;
}
}

void PSXOpenLeaguePanel(Player* player)
{
    if (!player)
        return;

    SendPatchMessage(player, "OPEN");
    SendLeaguePayload(player);
}

class custom_league_patch_bridge : public PlayerScript
{
public:
    custom_league_patch_bridge() : PlayerScript("custom_league_patch_bridge") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        AbsorbBagCinderSigils(player, GetActiveSeasonId(), true);
    }

    void OnChat(Player* player, uint32 type, uint32 lang, std::string& msg, Player* /*receiver*/) override
    {
        if (type != CHAT_MSG_WHISPER || lang != LANG_ADDON || !player)
            return;

        // League data is exposed through server commands/NPCs now, not loose client AddOns.
        return;
    }
};

class custom_league_patch_commandscript : public CommandScript
{
public:
    custom_league_patch_commandscript() : CommandScript("custom_league_patch_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable leagueCommandTable =
        {
            { "refresh", HandleLeagueRefreshCommand, rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "archive", HandleLeagueArchiveCommand, rbac::RBAC_PERM_COMMAND_DUNGEON, Console::Yes },
            { "invalidate", HandleLeagueInvalidateCommand, rbac::RBAC_PERM_COMMAND_DUNGEON, Console::Yes },
            { "restore", HandleLeagueRestoreCommand, rbac::RBAC_PERM_COMMAND_DUNGEON, Console::Yes }
        };

        static ChatCommandTable commandTable =
        {
            { "league", leagueCommandTable }
        };

        return commandTable;
    }

    static bool HandleLeagueRefreshCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        SendLeaguePayload(player);
        return true;
    }

    static bool HandleLeagueArchiveCommand(ChatHandler* handler, Tail args)
    {
        uint64 runId = 0;
        std::string reason;
        if (!ParseRunMutationArgs(args, runId, reason, "archived_by_staff"))
            return false;

        if (!CharacterDatabase.PQuery("SELECT 1 FROM dl_leaderboard_entries WHERE run_id = {} LIMIT 1", runId))
        {
            handler->PSendSysMessage("No leaderboard entry found for run %s.", std::to_string(runId).c_str());
            return true;
        }

        CharacterDatabase.EscapeString(reason);
        CharacterDatabase.DirectPExecute(
            "UPDATE dl_leaderboard_entries SET archived = 1, archive_reason = '{}', archived_at = NOW() WHERE run_id = {}",
            reason, runId);
        handler->PSendSysMessage("Archived leaderboard entry for run %s.", std::to_string(runId).c_str());
        return true;
    }

    static bool HandleLeagueInvalidateCommand(ChatHandler* handler, Tail args)
    {
        uint64 runId = 0;
        std::string reason;
        if (!ParseRunMutationArgs(args, runId, reason, "invalidated_by_staff"))
            return false;

        if (!CharacterDatabase.PQuery("SELECT 1 FROM dl_leaderboard_entries WHERE run_id = {} LIMIT 1", runId))
        {
            handler->PSendSysMessage("No leaderboard entry found for run %s.", std::to_string(runId).c_str());
            return true;
        }

        CharacterDatabase.EscapeString(reason);
        CharacterDatabase.DirectPExecute(
            "UPDATE dl_leaderboard_entries SET is_valid = 0, invalid_reason = '{}' WHERE run_id = {}",
            reason, runId);
        CharacterDatabase.DirectPExecute(
            "UPDATE dl_runs SET is_valid = 0, invalid_reason = '{}' WHERE run_id = {}",
            reason, runId);
        handler->PSendSysMessage("Invalidated leaderboard entry for run %s.", std::to_string(runId).c_str());
        return true;
    }

    static bool HandleLeagueRestoreCommand(ChatHandler* handler, Tail args)
    {
        uint64 runId = 0;
        std::string reason;
        if (!ParseRunMutationArgs(args, runId, reason, "restored_by_staff"))
            return false;

        if (!CharacterDatabase.PQuery("SELECT 1 FROM dl_leaderboard_entries WHERE run_id = {} LIMIT 1", runId))
        {
            handler->PSendSysMessage("No leaderboard entry found for run %s.", std::to_string(runId).c_str());
            return true;
        }

        CharacterDatabase.DirectPExecute(
            "UPDATE dl_leaderboard_entries SET archived = 0, archive_reason = NULL, archived_at = NULL WHERE run_id = {}",
            runId);
        handler->PSendSysMessage("Restored leaderboard entry for run %s.", std::to_string(runId).c_str());
        return true;
    }
};

void AddSC_custom_league_patch_bridge()
{
    new custom_league_patch_bridge();
    new custom_league_patch_commandscript();
}
