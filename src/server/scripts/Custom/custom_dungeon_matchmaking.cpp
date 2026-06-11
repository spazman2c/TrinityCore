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
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 */

#include "ScriptMgr.h"
#include "custom_dungeon_challenge_api.h"
#include "custom_dungeon_loadouts.h"
#include "Chat.h"
#include "ChatPackets.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "GroupMgr.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "RBAC.h"
#include "WorldSession.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace Trinity::ChatCommands;

namespace
{
constexpr char const* MatchmakingPrefix = "NSM";
constexpr uint32 RequiredTanks = 1;
constexpr uint32 RequiredHealers = 1;
constexpr uint32 RequiredDamage = 3;
constexpr uint32 RequiredPartySize = RequiredTanks + RequiredHealers + RequiredDamage;
constexpr uint32 ProposalLifetimeSeconds = 45;
constexpr uint32 MatchmakingUpdateMs = 1000;
constexpr uint32 MatchmakingSeasonId = 1;
constexpr uint32 MatchmakingDungeonId = 1001;

enum class Role
{
    Unknown,
    Tank,
    Healer,
    Damage
};

struct AccountProgress
{
    uint32 LeagueId = 1;
    std::string LeagueName = "Recruit";
    uint32 Rating = 0;
    uint32 BestScore = 0;
};

struct DungeonSelection
{
    uint32 SeasonId = 0;
    uint32 DungeonId = 0;
    uint32 MapId = 0;
    std::string Name;
    std::string Mode;
};

struct QueuedMember
{
    ObjectGuid::LowType Guid = 0;
    Role PlayerRole = Role::Unknown;
};

struct QueueUnit
{
    uint64 Id = 0;
    ObjectGuid::LowType LeaderGuid = 0;
    uint32 SeasonId = 0;
    uint32 DungeonId = 0;
    std::vector<QueuedMember> Members;
    uint32 CapstoneTier = 0;
    uint32 EnqueuedAt = 0;
    bool GroupQueue = false;
};

struct ManualListing
{
    ObjectGuid::LowType Guid = 0;
    Role PlayerRole = Role::Unknown;
    uint32 SeasonId = 0;
    uint32 DungeonId = 0;
    uint32 CapstoneTier = 0;
    uint32 ListedAt = 0;
    std::string Note;
};

struct MatchProposal
{
    uint64 Id = 0;
    std::vector<QueueUnit> Units;
    std::vector<QueuedMember> Members;
    std::set<ObjectGuid::LowType> Accepted;
    uint32 SeasonId = 0;
    uint32 DungeonId = 0;
    uint32 CapstoneTier = 0;
    uint32 CreatedAt = 0;
};

std::map<ObjectGuid::LowType, Role> PlayerRoles;
std::vector<QueueUnit> Queue;
std::map<ObjectGuid::LowType, ManualListing> ManualListings;
std::map<uint64, MatchProposal> Proposals;
std::map<ObjectGuid::LowType, uint64> ProposalByPlayer;
uint64 NextQueueUnitId = 1;
uint64 NextProposalId = 1;
uint32 MatchmakingTimer = 0;
std::map<std::string, bool> CharacterTableCache;

std::string EscapeField(std::string value)
{
    for (char& c : value)
        if (c == '|' || c == '\t' || c == '\n' || c == '\r')
            c = ' ';

    return value;
}

std::vector<std::string> Split(std::string const& value, char delimiter = '|')
{
    std::vector<std::string> parts;
    std::string current;
    std::istringstream stream(value);
    while (std::getline(stream, current, delimiter))
        parts.push_back(current);

    if (!value.empty() && value.back() == delimiter)
        parts.emplace_back();

    return parts;
}

ObjectGuid PlayerGuid(ObjectGuid::LowType lowGuid)
{
    return ObjectGuid::Create<HighGuid::Player>(lowGuid);
}

Player* FindPlayer(ObjectGuid::LowType lowGuid)
{
    return ObjectAccessor::FindConnectedPlayer(PlayerGuid(lowGuid));
}

std::string RoleKey(Role role)
{
    switch (role)
    {
        case Role::Tank:
            return "tank";
        case Role::Healer:
            return "healer";
        case Role::Damage:
            return "damage";
        default:
            return "unknown";
    }
}

std::string RoleName(Role role)
{
    switch (role)
    {
        case Role::Tank:
            return "Tank";
        case Role::Healer:
            return "Healer";
        case Role::Damage:
            return "DPS";
        default:
            return "Unassigned";
    }
}

constexpr uint32 RoleMaskTank = 0x1;
constexpr uint32 RoleMaskHealer = 0x2;
constexpr uint32 RoleMaskDamage = 0x4;

uint32 GetAllowedRoleMaskForClass(uint8 playerClass)
{
    switch (playerClass)
    {
        case CLASS_WARRIOR:
        case CLASS_DEATH_KNIGHT:
            return RoleMaskTank | RoleMaskDamage;
        case CLASS_PALADIN:
        case CLASS_DRUID:
            return RoleMaskTank | RoleMaskHealer | RoleMaskDamage;
        case CLASS_PRIEST:
        case CLASS_SHAMAN:
            return RoleMaskHealer | RoleMaskDamage;
        case CLASS_HUNTER:
        case CLASS_ROGUE:
        case CLASS_MAGE:
        case CLASS_WARLOCK:
            return RoleMaskDamage;
        default:
            return RoleMaskDamage;
    }
}

uint32 GetRoleMask(Role role)
{
    switch (role)
    {
        case Role::Tank:
            return RoleMaskTank;
        case Role::Healer:
            return RoleMaskHealer;
        case Role::Damage:
            return RoleMaskDamage;
        default:
            return 0;
    }
}

bool IsRoleAllowedForClass(Player const* player, Role role)
{
    return player && (GetAllowedRoleMaskForClass(player->GetClass()) & GetRoleMask(role));
}

Role ParseRole(std::string role)
{
    std::transform(role.begin(), role.end(), role.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    if (role == "tank")
        return Role::Tank;
    if (role == "healer")
        return Role::Healer;
    if (role == "damage" || role == "dps")
        return Role::Damage;
    return Role::Unknown;
}

bool CharacterTableExists(std::string const& tableName)
{
    auto itr = CharacterTableCache.find(tableName);
    if (itr != CharacterTableCache.end())
        return itr->second;

    std::string escaped = tableName;
    CharacterDatabase.EscapeString(escaped);
    bool const exists = CharacterDatabase.PQuery("SHOW TABLES LIKE '{}'", escaped) != nullptr;
    CharacterTableCache[tableName] = exists;
    return exists;
}

void SaveCharacterRolePreference(Player* player, Role role, char const* source)
{
    if (!player || role == Role::Unknown || !CharacterTableExists("dl_character_role_preferences"))
        return;

    std::string escapedRole = RoleKey(role);
    std::string escapedSource = source ? source : "matchmaking";
    CharacterDatabase.EscapeString(escapedRole);
    CharacterDatabase.EscapeString(escapedSource);

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_character_role_preferences "
        "(character_guid, account_id, class, role, source, updated_at) "
        "VALUES ({}, {}, {}, '{}', '{}', NOW()) "
        "ON DUPLICATE KEY UPDATE account_id = VALUES(account_id), class = VALUES(class), role = VALUES(role), source = VALUES(source), updated_at = NOW()",
        player->GetGUID().GetCounter(), player->GetSession()->GetAccountId(), uint32(player->GetClass()), escapedRole, escapedSource);

    PSXLoadouts::EnsureDefaultLoadout(player, RoleKey(role), source ? source : "matchmaking");
}

Role GetSavedCharacterRolePreference(Player* player)
{
    if (!player)
        return Role::Unknown;

    uint32 const mask = GetAllowedRoleMaskForClass(player->GetClass());
    if (mask == RoleMaskTank)
        return Role::Tank;
    if (mask == RoleMaskHealer)
        return Role::Healer;
    if (mask == RoleMaskDamage)
        return Role::Damage;

    if (!CharacterTableExists("dl_character_role_preferences"))
        return Role::Unknown;

    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT role FROM dl_character_role_preferences WHERE character_guid = {} LIMIT 1",
        player->GetGUID().GetCounter()))
    {
        Role const role = ParseRole(result->Fetch()[0].GetString());
        if (IsRoleAllowedForClass(player, role))
            return role;
    }

    return Role::Unknown;
}

uint32 GetGameTime()
{
    return uint32(::time(nullptr));
}

void SendMatchmakingMessage(Player* player, std::string const& payload)
{
    if (!player)
        return;

    WorldPackets::Chat::Chat packet;
    packet.Initialize(CHAT_MSG_WHISPER, LANG_ADDON, player, player, payload, 0, "", DEFAULT_LOCALE, MatchmakingPrefix);
    player->SendDirectMessage(packet.Write());
}

void SendError(Player* player, std::string const& message)
{
    SendMatchmakingMessage(player, "ERROR|" + EscapeField(message));
    if (player)
        player->GetSession()->SendNotification("%s", message.c_str());
}

std::string GetLeagueName(uint32 seasonId, uint32 leagueId)
{
    if (QueryResult result = WorldDatabase.PQuery(
        "SELECT name FROM dl_leagues WHERE season_id = {} AND league_id = {} LIMIT 1",
        seasonId, leagueId))
        return result->Fetch()[0].GetString();

    return "League " + std::to_string(leagueId);
}

uint64 GetPlayerProposalId(ObjectGuid::LowType guid);

bool LoadDungeonSelection(uint32 requestedDungeonId, DungeonSelection& selection, std::string& error)
{
    selection = {};

    if (requestedDungeonId && requestedDungeonId != MatchmakingDungeonId)
    {
        error = "Season 1 matchmaking is currently limited to Ragefire Chasm.";
        return false;
    }

    QueryResult result = WorldDatabase.PQuery(
        "SELECT d.season_id, d.dungeon_id, d.map_id, d.display_name, d.mode "
        "FROM dl_dungeons d "
        "WHERE d.season_id = {} AND d.dungeon_id = {} AND d.enabled = 1 LIMIT 1",
        MatchmakingSeasonId, MatchmakingDungeonId);

    if (!result)
    {
        error = "Season 1 Ragefire Chasm is not available for matchmaking.";
        return false;
    }

    Field* fields = result->Fetch();
    selection.SeasonId = fields[0].GetUInt32();
    selection.DungeonId = fields[1].GetUInt32();
    selection.MapId = fields[2].GetUInt32();
    selection.Name = fields[3].GetString();
    selection.Mode = fields[4].GetString();
    return selection.SeasonId && selection.DungeonId && selection.MapId;
}

DungeonSelection GetPlayerMatchmakingDungeon(ObjectGuid::LowType guid)
{
    DungeonSelection selection;
    for (QueueUnit const& unit : Queue)
    {
        auto memberItr = std::find_if(unit.Members.begin(), unit.Members.end(), [guid](QueuedMember const& member) { return member.Guid == guid; });
        if (memberItr != unit.Members.end())
        {
            std::string error;
            LoadDungeonSelection(unit.DungeonId, selection, error);
            return selection;
        }
    }

    if (auto listingItr = ManualListings.find(guid); listingItr != ManualListings.end())
    {
        std::string error;
        LoadDungeonSelection(listingItr->second.DungeonId, selection, error);
        return selection;
    }

    if (uint64 proposalId = GetPlayerProposalId(guid))
    {
        if (auto proposalItr = Proposals.find(proposalId); proposalItr != Proposals.end())
        {
            std::string error;
            LoadDungeonSelection(proposalItr->second.DungeonId, selection, error);
            return selection;
        }
    }

    std::string error;
    LoadDungeonSelection(0, selection, error);
    return selection;
}

uint32 GetMaxCapstoneTier(uint32 seasonId, uint32 dungeonId)
{
    if (QueryResult result = WorldDatabase.PQuery(
        "SELECT COALESCE(MAX(tier), 0) FROM dl_capstones WHERE season_id = {} AND dungeon_id = {} AND enabled = 1",
        seasonId, dungeonId))
        return result->Fetch()[0].GetUInt32();

    return 0;
}

uint32 GetCapstoneItemForTier(uint32 seasonId, uint32 dungeonId, uint32 tier)
{
    if (!tier)
        return 0;

    if (QueryResult result = WorldDatabase.PQuery(
        "SELECT item_entry FROM dl_capstones WHERE season_id = {} AND dungeon_id = {} AND tier = {} AND enabled = 1 LIMIT 1",
        seasonId, dungeonId, tier))
        return result->Fetch()[0].GetUInt32();

    return 0;
}

std::string GetCapstoneName(uint32 seasonId, uint32 dungeonId, uint32 tier)
{
    if (!tier)
        return "Core";

    if (QueryResult result = WorldDatabase.PQuery(
        "SELECT display_name FROM dl_capstones WHERE season_id = {} AND dungeon_id = {} AND tier = {} AND enabled = 1 LIMIT 1",
        seasonId, dungeonId, tier))
        return result->Fetch()[0].GetString();

    return "Capstone +" + std::to_string(tier);
}

uint32 GetHighestUnlockedCapstoneTier(Player* player, uint32 seasonId, uint32 dungeonId)
{
    if (!player)
        return 0;

    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT COALESCE(MAX(capstone_tier), 0) FROM dl_capstone_unlocks WHERE account_id = {} AND season_id = {} AND capstone_dungeon_id = {}",
        player->GetSession()->GetAccountId(), seasonId, dungeonId))
        return result->Fetch()[0].GetUInt32();

    return 0;
}

uint32 GetHighestCarriedCapstoneTier(Player* player, uint32 seasonId, uint32 dungeonId)
{
    if (!player)
        return 0;

    if (QueryResult result = WorldDatabase.PQuery(
        "SELECT tier, item_entry FROM dl_capstones WHERE season_id = {} AND dungeon_id = {} AND enabled = 1 ORDER BY tier DESC",
        seasonId, dungeonId))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 const tier = fields[0].GetUInt32();
            uint32 const itemEntry = fields[1].GetUInt32();
            if (itemEntry && player->HasItemCount(itemEntry, 1, false))
                return tier;
        } while (result->NextRow());
    }

    return 0;
}

AccountProgress GetProgress(Player* player)
{
    AccountProgress progress;
    if (!player)
        return progress;

    uint32 const seasonId = MatchmakingSeasonId;
    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT current_league_id, rating, best_score FROM dl_account_season_progress WHERE account_id = {} AND season_id = {}",
        player->GetSession()->GetAccountId(), seasonId))
    {
        Field* fields = result->Fetch();
        progress.LeagueId = std::max<uint32>(1, fields[0].GetUInt32());
        progress.Rating = fields[1].GetUInt32();
        progress.BestScore = fields[2].GetUInt32();
    }

    progress.LeagueName = GetLeagueName(seasonId, progress.LeagueId);
    return progress;
}

bool HasCapstoneKeyForTier(Player* player, uint32 seasonId, uint32 dungeonId, uint32 tier, std::string& error)
{
    if (!tier)
        return true;

    uint32 const itemEntry = GetCapstoneItemForTier(seasonId, dungeonId, tier);
    if (!itemEntry)
    {
        error = "Capstone +" + std::to_string(tier) + " is not available this season.";
        return false;
    }

    if (!player || !player->HasItemCount(itemEntry, 1, false))
        return false;

    return true;
}

bool HasAnyQueuedCapstoneKey(QueueUnit const& unit, std::string& error)
{
    if (!unit.CapstoneTier)
        return true;

    uint32 const itemEntry = GetCapstoneItemForTier(unit.SeasonId, unit.DungeonId, unit.CapstoneTier);
    if (!itemEntry)
    {
        error = "Capstone +" + std::to_string(unit.CapstoneTier) + " is not available this season.";
        return false;
    }

    for (QueuedMember const& member : unit.Members)
    {
        Player* queuedPlayer = FindPlayer(member.Guid);
        if (queuedPlayer && queuedPlayer->HasItemCount(itemEntry, 1, false))
            return true;
    }

    error = "At least one queued player must have the selected capstone key in their bags.";
    return false;
}

bool IsPlayerQueued(ObjectGuid::LowType guid)
{
    return std::any_of(Queue.begin(), Queue.end(), [guid](QueueUnit const& unit)
    {
        return std::any_of(unit.Members.begin(), unit.Members.end(), [guid](QueuedMember const& member) { return member.Guid == guid; });
    });
}

uint64 GetPlayerProposalId(ObjectGuid::LowType guid)
{
    auto itr = ProposalByPlayer.find(guid);
    return itr != ProposalByPlayer.end() ? itr->second : 0;
}

Role GetPlayerRole(ObjectGuid::LowType guid)
{
    auto itr = PlayerRoles.find(guid);
    return itr != PlayerRoles.end() ? itr->second : Role::Unknown;
}

Role EnsurePlayerRoleLoaded(Player* player)
{
    if (!player)
        return Role::Unknown;

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    Role role = GetPlayerRole(guid);
    if (role != Role::Unknown)
        return role;

    role = GetSavedCharacterRolePreference(player);
    if (role != Role::Unknown)
    {
        PlayerRoles[guid] = role;
        SaveCharacterRolePreference(player, role, "matchmaking_loaded");
    }

    return role;
}

struct RoleCounts
{
    uint32 Tanks = 0;
    uint32 Healers = 0;
    uint32 Damage = 0;
    uint32 Unknown = 0;
};

void AddRole(RoleCounts& counts, Role role)
{
    switch (role)
    {
        case Role::Tank:
            ++counts.Tanks;
            break;
        case Role::Healer:
            ++counts.Healers;
            break;
        case Role::Damage:
            ++counts.Damage;
            break;
        default:
            ++counts.Unknown;
            break;
    }
}

RoleCounts CountRoles(std::vector<QueuedMember> const& members)
{
    RoleCounts counts;
    for (QueuedMember const& member : members)
        AddRole(counts, member.PlayerRole);
    return counts;
}

bool FitsRoles(RoleCounts const& current, RoleCounts const& add)
{
    return current.Tanks + add.Tanks <= RequiredTanks &&
        current.Healers + add.Healers <= RequiredHealers &&
        current.Damage + add.Damage <= RequiredDamage &&
        current.Unknown + add.Unknown == 0;
}

bool IsComplete(RoleCounts const& counts, uint32 total)
{
    return total == RequiredPartySize &&
        counts.Tanks == RequiredTanks &&
        counts.Healers == RequiredHealers &&
        counts.Damage == RequiredDamage &&
        counts.Unknown == 0;
}

bool IsLaunchablePremade(RoleCounts const& counts, uint32 total)
{
    return total >= 1 && total <= RequiredPartySize &&
        counts.Tanks <= RequiredTanks &&
        counts.Healers <= RequiredHealers &&
        counts.Damage <= RequiredDamage &&
        counts.Unknown == 0;
}

void RemoveQueuedPlayer(ObjectGuid::LowType guid)
{
    Queue.erase(std::remove_if(Queue.begin(), Queue.end(), [guid](QueueUnit const& unit)
    {
        return std::any_of(unit.Members.begin(), unit.Members.end(), [guid](QueuedMember const& member) { return member.Guid == guid; });
    }), Queue.end());
}

void ClearProposal(uint64 proposalId)
{
    auto itr = Proposals.find(proposalId);
    if (itr == Proposals.end())
        return;

    for (QueuedMember const& member : itr->second.Members)
        ProposalByPlayer.erase(member.Guid);

    Proposals.erase(itr);
}

bool ValidateQueueUnit(QueueUnit const& unit, std::string& error)
{
    DungeonSelection selection;
    if (!LoadDungeonSelection(unit.DungeonId, selection, error) || selection.SeasonId != unit.SeasonId)
        return false;

    if (unit.Members.empty())
    {
        error = "No players were found for this queue.";
        return false;
    }

    if (unit.Members.size() > RequiredPartySize)
    {
        error = "Dungeon groups are limited to five players.";
        return false;
    }

    RoleCounts counts = CountRoles(unit.Members);
    if (counts.Unknown)
    {
        error = "Every player must select Tank, Healer, or DPS before queueing.";
        return false;
    }

    if (counts.Tanks > RequiredTanks || counts.Healers > RequiredHealers || counts.Damage > RequiredDamage)
    {
        error = "Role composition cannot exceed 1 Tank, 1 Healer, and 3 DPS.";
        return false;
    }

    for (QueuedMember const& member : unit.Members)
    {
        Player* queuedPlayer = FindPlayer(member.Guid);
        if (!queuedPlayer)
        {
            error = "All queued players must be online.";
            return false;
        }

        if (!IsRoleAllowedForClass(queuedPlayer, member.PlayerRole))
        {
            error = queuedPlayer->GetName() + " selected a role that is not available for their class.";
            return false;
        }

        PSXLoadouts::LoadoutInfo loadout;
        std::string loadoutError;
        if (!PSXLoadouts::ValidateDefaultLoadout(queuedPlayer, loadoutError, &loadout))
        {
            error = queuedPlayer->GetName() + ": " + loadoutError;
            return false;
        }

        if (loadout.Role != RoleKey(member.PlayerRole))
        {
            error = queuedPlayer->GetName() + " queued as " + RoleName(member.PlayerRole) +
                " but their default loadout is " + PSXLoadouts::RoleDisplayName(loadout.Role) + ".";
            return false;
        }

        if (IsPlayerQueued(member.Guid) || GetPlayerProposalId(member.Guid))
        {
            error = "One or more players are already queued or reviewing a ready check.";
            return false;
        }
    }

    if (!HasAnyQueuedCapstoneKey(unit, error))
        return false;

    return true;
}

QueueUnit BuildSoloUnit(Player* player, DungeonSelection const& selection, uint32 tier)
{
    Role const role = EnsurePlayerRoleLoaded(player);
    QueueUnit unit;
    unit.Id = NextQueueUnitId++;
    unit.LeaderGuid = player->GetGUID().GetCounter();
    unit.SeasonId = selection.SeasonId;
    unit.DungeonId = selection.DungeonId;
    unit.CapstoneTier = tier;
    unit.EnqueuedAt = GetGameTime();
    unit.GroupQueue = false;
    unit.Members.push_back({ player->GetGUID().GetCounter(), role });
    return unit;
}

QueueUnit BuildGroupUnit(Player* player, DungeonSelection const& selection, uint32 tier, std::string& error)
{
    QueueUnit unit;
    unit.Id = NextQueueUnitId++;
    unit.LeaderGuid = player->GetGUID().GetCounter();
    unit.SeasonId = selection.SeasonId;
    unit.DungeonId = selection.DungeonId;
    unit.CapstoneTier = tier;
    unit.EnqueuedAt = GetGameTime();
    unit.GroupQueue = true;

    Group* group = player->GetGroup();
    if (!group)
    {
        error = "You are not in a group. Use solo queue instead.";
        return unit;
    }

    if (!group->IsLeader(player->GetGUID()))
    {
        error = "Only the group leader can queue the group.";
        return unit;
    }

    if (group->GetMembersCount() > RequiredPartySize)
    {
        error = "Dungeon groups are limited to five players.";
        return unit;
    }

    for (GroupReference const* ref = group->GetFirstMember(); ref != nullptr; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!member)
        {
            error = "All group members must be online to queue.";
            unit.Members.clear();
            return unit;
        }

        ObjectGuid::LowType const guid = member->GetGUID().GetCounter();
        unit.Members.push_back({ guid, EnsurePlayerRoleLoaded(member) });
    }

    return unit;
}

void SendRoster(Player* player)
{
    uint32 tanks = 0;
    uint32 healers = 0;
    uint32 damage = 0;
    uint32 units = 0;
    for (QueueUnit const& unit : Queue)
    {
        if (unit.SeasonId != MatchmakingSeasonId || unit.DungeonId != MatchmakingDungeonId)
            continue;

        ++units;
        RoleCounts counts = CountRoles(unit.Members);
        tanks += counts.Tanks;
        healers += counts.Healers;
        damage += counts.Damage;
    }

    SendMatchmakingMessage(player, "QUEUE|" + std::to_string(units) + "|" + std::to_string(tanks) + "|" + std::to_string(healers) + "|" + std::to_string(damage));
}

void SendStatus(Player* player)
{
    if (!player)
        return;

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    AccountProgress progress = GetProgress(player);
    bool queued = false;
    bool groupQueue = false;
    uint32 tier = 0;
    uint32 queuedSeconds = 0;
    DungeonSelection selection = GetPlayerMatchmakingDungeon(guid);

    for (QueueUnit const& unit : Queue)
    {
        auto memberItr = std::find_if(unit.Members.begin(), unit.Members.end(), [guid](QueuedMember const& member) { return member.Guid == guid; });
        if (memberItr != unit.Members.end())
        {
            queued = true;
            groupQueue = unit.GroupQueue;
            tier = unit.CapstoneTier;
            queuedSeconds = GetGameTime() - unit.EnqueuedAt;
            break;
        }
    }

    uint64 const proposalId = GetPlayerProposalId(guid);
    std::ostringstream payload;
    payload << "STATUS|" << RoleKey(GetPlayerRole(guid)) << '|'
            << progress.Rating << '|' << EscapeField(progress.LeagueName) << '|'
            << (queued ? 1 : 0) << '|' << (groupQueue ? "group" : "solo") << '|'
            << tier << '|' << queuedSeconds << '|'
            << (ManualListings.count(guid) ? 1 : 0) << '|'
            << proposalId << '|'
            << selection.SeasonId << '|' << selection.DungeonId << '|'
            << EscapeField(selection.Name);
    SendMatchmakingMessage(player, payload.str());
}

void SendCapstoneStatus(Player* player)
{
    if (!player)
        return;

    DungeonSelection selection = GetPlayerMatchmakingDungeon(player->GetGUID().GetCounter());
    if (!selection.SeasonId || !selection.DungeonId)
    {
        SendMatchmakingMessage(player, "CAPSTONE|0|0|0|Core");
        return;
    }

    uint32 const maxTier = GetMaxCapstoneTier(selection.SeasonId, selection.DungeonId);
    uint32 const carriedTier = GetHighestCarriedCapstoneTier(player, selection.SeasonId, selection.DungeonId);
    uint32 const unlockedTier = GetHighestUnlockedCapstoneTier(player, selection.SeasonId, selection.DungeonId);
    std::ostringstream payload;
    payload << "CAPSTONE|" << carriedTier << '|'
            << unlockedTier << '|'
            << maxTier << '|'
            << EscapeField(GetCapstoneName(selection.SeasonId, selection.DungeonId, carriedTier ? carriedTier : unlockedTier)) << '|'
            << selection.SeasonId << '|' << selection.DungeonId << '|'
            << EscapeField(selection.Name);
    SendMatchmakingMessage(player, payload.str());
}

void SendManualListings(Player* player)
{
    bool sentListing = false;
    for (auto const& pair : ManualListings)
    {
        Player* listed = FindPlayer(pair.first);
        if (!listed)
            continue;

        ManualListing const& listing = pair.second;
        if (listing.SeasonId != MatchmakingSeasonId || listing.DungeonId != MatchmakingDungeonId)
            continue;

        AccountProgress progress = GetProgress(listed);
        uint32 partySize = listed->GetGroup() ? listed->GetGroup()->GetMembersCount() : 1;

        std::ostringstream payload;
        payload << "LISTING|" << EscapeField(listed->GetName()) << '|'
                << RoleKey(listing.PlayerRole) << '|'
                << progress.Rating << '|'
                << listing.CapstoneTier << '|'
                << EscapeField(progress.LeagueName) << '|'
                << partySize << '|'
                << EscapeField(listing.Note) << '|'
                << listing.SeasonId << '|' << listing.DungeonId;
        SendMatchmakingMessage(player, payload.str());
        sentListing = true;
    }

    if (!sentListing)
        SendMatchmakingMessage(player, "LISTING_EMPTY");
}

std::string ProposalMembersText(MatchProposal const& proposal)
{
    std::ostringstream text;
    bool first = true;
    for (QueuedMember const& member : proposal.Members)
    {
        Player* player = FindPlayer(member.Guid);
        if (!player)
            continue;

        if (!first)
            text << ", ";
        first = false;
        text << player->GetName() << " " << RoleName(member.PlayerRole);
    }
    return text.str();
}

void SendProposal(Player* player, MatchProposal const& proposal)
{
    uint32 const expiresIn = proposal.CreatedAt + ProposalLifetimeSeconds > GetGameTime()
        ? proposal.CreatedAt + ProposalLifetimeSeconds - GetGameTime()
        : 0;

    DungeonSelection selection;
    std::string error;
    LoadDungeonSelection(proposal.DungeonId, selection, error);

    SendMatchmakingMessage(player, "PROPOSAL|" + std::to_string(proposal.Id) + "|" + std::to_string(expiresIn) + "|" +
        EscapeField(ProposalMembersText(proposal)) + "|" + std::to_string(proposal.SeasonId) + "|" +
        std::to_string(proposal.DungeonId) + "|" + EscapeField(selection.Name));
    for (QueuedMember const& member : proposal.Members)
    {
        Player* listed = FindPlayer(member.Guid);
        if (!listed)
            continue;

        AccountProgress progress = GetProgress(listed);
        std::ostringstream payload;
        payload << "PROPOSAL_MEMBER|" << EscapeField(listed->GetName()) << '|'
                << RoleKey(member.PlayerRole) << '|'
                << progress.Rating << '|'
                << proposal.CapstoneTier;
        SendMatchmakingMessage(player, payload.str());
    }
}

void SendPayload(Player* player)
{
    if (!player)
        return;

    EnsurePlayerRoleLoaded(player);
    SendMatchmakingMessage(player, "RESET");
    SendStatus(player);
    SendCapstoneStatus(player);
    SendRoster(player);
    SendManualListings(player);

    if (uint64 const proposalId = GetPlayerProposalId(player->GetGUID().GetCounter()))
        if (auto proposalItr = Proposals.find(proposalId); proposalItr != Proposals.end())
            SendProposal(player, proposalItr->second);

    SendMatchmakingMessage(player, "END");
}

void BroadcastPayloadToQueuedAndListed()
{
    std::set<ObjectGuid::LowType> recipients;
    for (QueueUnit const& unit : Queue)
        for (QueuedMember const& member : unit.Members)
            recipients.insert(member.Guid);
    for (auto const& pair : ManualListings)
        recipients.insert(pair.first);
    for (auto const& pair : ProposalByPlayer)
        recipients.insert(pair.first);

    for (ObjectGuid::LowType guid : recipients)
        if (Player* player = FindPlayer(guid))
            SendPayload(player);
}

void NotifyProposal(MatchProposal const& proposal, std::string const& message)
{
    for (QueuedMember const& member : proposal.Members)
        if (Player* player = FindPlayer(member.Guid))
        {
            SendMatchmakingMessage(player, "NOTICE|" + EscapeField(message));
            SendPayload(player);
        }
}

bool CreateMatchedGroup(MatchProposal const& proposal)
{
    std::vector<Player*> players;
    players.reserve(proposal.Members.size());
    for (QueuedMember const& member : proposal.Members)
    {
        Player* player = FindPlayer(member.Guid);
        if (!player)
            return false;
        players.push_back(player);
    }

    if (players.empty() || players.size() > RequiredPartySize)
        return false;

    Player* leader = players.front();
    Group* group = leader->GetGroup();

    if (players.size() == 1)
        return true;

    if (!group)
    {
        group = new Group();
        if (!group->Create(leader))
        {
            delete group;
            return false;
        }
        sGroupMgr->AddGroup(group);
    }

    if (!group->IsLeader(leader->GetGUID()))
        group->ChangeLeader(leader->GetGUID());

    for (Player* player : players)
    {
        if (player == leader)
            continue;

        if (player->GetGroup() == group)
            continue;

        if (player->GetGroup())
            return false;

        if (group->IsFull() || !group->AddMember(player))
            return false;
    }

    group->BroadcastGroupUpdate();
    return true;
}

bool LaunchMatchedDungeon(MatchProposal const& proposal, std::string& error)
{
    std::vector<Player*> players;
    players.reserve(proposal.Members.size());
    std::vector<DungeonMatchmakingLaunchMember> launchMembers;
    launchMembers.reserve(proposal.Members.size());

    for (QueuedMember const& member : proposal.Members)
    {
        Player* player = FindPlayer(member.Guid);
        if (!player)
        {
            error = "A matched player went offline before dungeon launch.";
            return false;
        }

        players.push_back(player);
        launchMembers.push_back({ member.Guid, RoleKey(member.PlayerRole) });
    }

    if (players.empty() || players.size() > RequiredPartySize)
    {
        error = "Matched party size changed before dungeon launch.";
        return false;
    }

    Group* group = players.front()->GetGroup();
    if (!group && players.size() > 1)
    {
        error = "Matched group was not available for dungeon launch.";
        return false;
    }

    for (Player* player : players)
    {
        if (!player)
        {
            error = "A matched player went offline before dungeon launch.";
            return false;
        }

        if (players.size() > 1 && player->GetGroup() != group)
        {
            error = "A matched player left the group before dungeon launch.";
            return false;
        }
    }

    uint32 seasonId = proposal.SeasonId;
    uint32 dungeonId = proposal.DungeonId;
    if (!seasonId || !dungeonId)
    {
        DungeonSelection selection;
        if (!LoadDungeonSelection(0, selection, error))
            return false;

        seasonId = selection.SeasonId;
        dungeonId = selection.DungeonId;
    }

    DungeonMatchmakingLaunchDestination destination;
    if (!PrepareDungeonMatchmakingLaunch(launchMembers, seasonId, dungeonId, proposal.CapstoneTier, destination, error))
        return false;

    for (Player* player : players)
    {
        SendMatchmakingMessage(player, "NOTICE|Launching " + EscapeField(destination.Name) + ".");
        if (!player->TeleportTo(destination.MapId, destination.X, destination.Y, destination.Z, destination.O))
        {
            error = "Teleport failed for " + player->GetName() + ".";
            return false;
        }
    }

    return true;
}

void CreateProposal(std::vector<size_t> const& selectedIndexes, uint32 capstoneTier)
{
    MatchProposal proposal;
    proposal.Id = NextProposalId++;
    proposal.CapstoneTier = capstoneTier;
    proposal.CreatedAt = GetGameTime();
    if (!selectedIndexes.empty())
    {
        DungeonSelection selection;
        std::string selectionError;
        if (LoadDungeonSelection(Queue[selectedIndexes.front()].DungeonId, selection, selectionError))
        {
            proposal.SeasonId = selection.SeasonId;
            proposal.DungeonId = selection.DungeonId;
        }
    }

    for (size_t index : selectedIndexes)
    {
        proposal.Units.push_back(Queue[index]);
        for (QueuedMember const& member : Queue[index].Members)
        {
            proposal.Members.push_back(member);
            ProposalByPlayer[member.Guid] = proposal.Id;
        }
    }

    std::vector<QueueUnit> remaining;
    for (size_t i = 0; i < Queue.size(); ++i)
        if (std::find(selectedIndexes.begin(), selectedIndexes.end(), i) == selectedIndexes.end())
            remaining.push_back(Queue[i]);
    Queue.swap(remaining);

    Proposals[proposal.Id] = proposal;
    NotifyProposal(Proposals[proposal.Id], "Dungeon party found. Accept the ready check to form your group.");
}

void TryCreateMatch()
{
    if (Queue.empty())
        return;

    for (size_t i = 0; i < Queue.size(); ++i)
    {
        QueueUnit const& unit = Queue[i];
        if (!unit.GroupQueue)
            continue;

        bool online = true;
        for (QueuedMember const& member : unit.Members)
            if (!FindPlayer(member.Guid))
                online = false;

        RoleCounts const counts = CountRoles(unit.Members);
        if (online && IsLaunchablePremade(counts, unit.Members.size()))
        {
            CreateProposal({ i }, unit.CapstoneTier);
            return;
        }
    }

    std::vector<size_t> selected;
    std::vector<QueuedMember> members;
    RoleCounts current;
    uint32 capstoneTier = 0;
    uint32 selectedSeasonId = 0;
    uint32 selectedDungeonId = 0;

    for (size_t i = 0; i < Queue.size(); ++i)
    {
        QueueUnit const& unit = Queue[i];
        bool online = true;
        for (QueuedMember const& member : unit.Members)
            if (!FindPlayer(member.Guid))
                online = false;

        if (!online)
            continue;

        RoleCounts unitCounts = CountRoles(unit.Members);
        if (!FitsRoles(current, unitCounts))
            continue;

        if (!selectedDungeonId)
        {
            selectedSeasonId = unit.SeasonId;
            selectedDungeonId = unit.DungeonId;
        }
        else if (unit.SeasonId != selectedSeasonId || unit.DungeonId != selectedDungeonId)
            continue;

        selected.push_back(i);
        members.insert(members.end(), unit.Members.begin(), unit.Members.end());
        current.Tanks += unitCounts.Tanks;
        current.Healers += unitCounts.Healers;
        current.Damage += unitCounts.Damage;
        current.Unknown += unitCounts.Unknown;
        capstoneTier = std::max(capstoneTier, unit.CapstoneTier);

        if (IsComplete(current, members.size()))
        {
            CreateProposal(selected, capstoneTier);
            return;
        }
    }
}

void CheckProposalTimeouts()
{
    uint32 const now = GetGameTime();
    std::vector<uint64> expired;
    for (auto const& pair : Proposals)
        if (pair.second.CreatedAt + ProposalLifetimeSeconds <= now)
            expired.push_back(pair.first);

    for (uint64 proposalId : expired)
    {
        auto proposalItr = Proposals.find(proposalId);
        if (proposalItr == Proposals.end())
            continue;

        MatchProposal proposal = proposalItr->second;
        NotifyProposal(proposal, "Ready check expired.");
        ClearProposal(proposalId);
    }
}

void LeaveAll(Player* player)
{
    if (!player)
        return;

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    RemoveQueuedPlayer(guid);
    ManualListings.erase(guid);

    if (uint64 proposalId = GetPlayerProposalId(guid))
    {
        auto proposalItr = Proposals.find(proposalId);
        if (proposalItr != Proposals.end())
            NotifyProposal(proposalItr->second, player->GetName() + " left the ready check.");
        ClearProposal(proposalId);
    }
}

uint32 ParseTier(std::string const& value)
{
    try
    {
        return std::min<uint32>(10, std::max<uint32>(0, uint32(std::stoul(value))));
    }
    catch (...)
    {
        return 0;
    }
}

uint32 ParseUInt(std::string const& value)
{
    try
    {
        return uint32(std::stoul(value));
    }
    catch (...)
    {
        return 0;
    }
}

std::string TrimNote(std::string note);

bool ResolveQueueCommand(std::string const& command, DungeonSelection& selection, uint32& tier, std::string& error)
{
    std::vector<std::string> parts = Split(command);
    uint32 requestedDungeonId = 0;
    tier = 0;

    if (parts.size() > 2)
    {
        requestedDungeonId = ParseUInt(parts[1]);
        tier = ParseTier(parts[2]);
    }
    else if (parts.size() > 1)
        tier = ParseTier(parts[1]);

    return LoadDungeonSelection(requestedDungeonId, selection, error);
}

bool ResolveListingCommand(std::string const& command, DungeonSelection& selection, uint32& tier, std::string& note, std::string& error)
{
    std::vector<std::string> parts = Split(command);
    uint32 requestedDungeonId = 0;
    tier = 0;
    note.clear();

    if (parts.size() > 3)
    {
        requestedDungeonId = ParseUInt(parts[1]);
        tier = ParseTier(parts[2]);
        note = TrimNote(parts[3]);
    }
    else
    {
        if (parts.size() > 1)
            tier = ParseTier(parts[1]);
        if (parts.size() > 2)
            note = TrimNote(parts[2]);
    }

    return LoadDungeonSelection(requestedDungeonId, selection, error);
}

std::string TrimNote(std::string note)
{
    note = EscapeField(note);
    if (note.size() > 90)
        note.resize(90);
    return note;
}

bool IsMatchmakingRequest(std::string const& msg)
{
    if (msg == "REQ")
        return true;

    std::string const prefix = std::string(MatchmakingPrefix) + '\t';
    if (msg.rfind(prefix, 0) == 0 && msg.substr(prefix.size()) == "REQ")
        return true;

    return msg == std::string(MatchmakingPrefix) + "REQ";
}

std::string StripPrefix(std::string const& msg)
{
    std::string const prefix = std::string(MatchmakingPrefix) + '\t';
    if (msg.rfind(prefix, 0) == 0)
        return msg.substr(prefix.size());

    return msg;
}
}

class custom_dungeon_matchmaking_world : public WorldScript
{
public:
    custom_dungeon_matchmaking_world() : WorldScript("custom_dungeon_matchmaking_world") { }

    void OnUpdate(uint32 diff) override
    {
        MatchmakingTimer += diff;
        if (MatchmakingTimer < MatchmakingUpdateMs)
            return;

        MatchmakingTimer = 0;
        CheckProposalTimeouts();
        TryCreateMatch();
    }
};

class custom_dungeon_matchmaking_player : public PlayerScript
{
public:
    custom_dungeon_matchmaking_player() : PlayerScript("custom_dungeon_matchmaking_player") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (player)
        {
            Role const savedRole = GetSavedCharacterRolePreference(player);
            if (savedRole != Role::Unknown)
            {
                PlayerRoles[player->GetGUID().GetCounter()] = savedRole;
                SaveCharacterRolePreference(player, savedRole, "matchmaking_login");
            }
            SendPayload(player);
        }
    }

    void OnLogout(Player* player) override
    {
        LeaveAll(player);
    }

    void OnChat(Player* player, uint32 type, uint32 lang, std::string& msg, Player* /*receiver*/) override
    {
        if (type != CHAT_MSG_WHISPER || lang != LANG_ADDON || !player)
            return;

        // Gameplay matchmaking control is server-owned now; use .match commands.
        return;

        std::string command = StripPrefix(msg);
        if (IsMatchmakingRequest(command))
        {
            SendPayload(player);
            return;
        }

        if (command.rfind("ROLE|", 0) == 0)
        {
            Role const role = ParseRole(command.substr(5));
            if (role == Role::Unknown)
            {
                SendError(player, "Select Tank, Healer, or DPS.");
                return;
            }

            if (!IsRoleAllowedForClass(player, role))
            {
                SendError(player, "That role is not available for your class.");
                return;
            }

            PlayerRoles[player->GetGUID().GetCounter()] = role;
            SaveCharacterRolePreference(player, role, "matchmaking");
            SendPayload(player);
            return;
        }

        if (command.rfind("QUEUE_SOLO|", 0) == 0)
        {
            if (player->GetGroup())
            {
                SendError(player, "You are already in a group. Use group queue or leave the group first.");
                return;
            }

            std::string error;
            DungeonSelection selection;
            uint32 tier = 0;
            if (!ResolveQueueCommand(command, selection, tier, error))
            {
                SendError(player, error);
                return;
            }

            QueueUnit unit = BuildSoloUnit(player, selection, tier);
            if (!ValidateQueueUnit(unit, error))
            {
                SendError(player, error);
                return;
            }

            ManualListings.erase(player->GetGUID().GetCounter());
            Queue.push_back(unit);
            SendPayload(player);
            TryCreateMatch();
            return;
        }

        if (command.rfind("QUEUE_GROUP|", 0) == 0)
        {
            std::string error;
            DungeonSelection selection;
            uint32 tier = 0;
            if (!ResolveQueueCommand(command, selection, tier, error))
            {
                SendError(player, error);
                return;
            }

            QueueUnit unit = BuildGroupUnit(player, selection, tier, error);
            if (!error.empty() || !ValidateQueueUnit(unit, error))
            {
                SendError(player, error.empty() ? "Unable to queue group." : error);
                return;
            }

            for (QueuedMember const& member : unit.Members)
                ManualListings.erase(member.Guid);

            Queue.push_back(unit);
            for (QueuedMember const& member : unit.Members)
                if (Player* memberPlayer = FindPlayer(member.Guid))
                    SendPayload(memberPlayer);

            TryCreateMatch();
            return;
        }

        if (command == "LEAVE")
        {
            LeaveAll(player);
            SendPayload(player);
            BroadcastPayloadToQueuedAndListed();
            return;
        }

        if (command.rfind("ACCEPT|", 0) == 0)
        {
            uint64 proposalId = 0;
            try
            {
                proposalId = std::stoull(command.substr(7));
            }
            catch (...)
            {
                SendError(player, "Invalid ready check.");
                return;
            }

            auto proposalItr = Proposals.find(proposalId);
            if (proposalItr == Proposals.end() || GetPlayerProposalId(player->GetGUID().GetCounter()) != proposalId)
            {
                SendError(player, "That ready check is no longer active.");
                return;
            }

            proposalItr->second.Accepted.insert(player->GetGUID().GetCounter());
            if (proposalItr->second.Accepted.size() == proposalItr->second.Members.size())
            {
                MatchProposal proposal = proposalItr->second;
                if (CreateMatchedGroup(proposal))
                {
                    std::string error;
                    if (LaunchMatchedDungeon(proposal, error))
                        NotifyProposal(proposal, "Group formed. Launching your dungeon run.");
                    else
                        NotifyProposal(proposal, error.empty() ? "Group formed, but dungeon launch failed." : error);
                }
                else
                    NotifyProposal(proposal, "Group formation failed because a player joined another group or went offline.");
                ClearProposal(proposalId);
            }
            else
                NotifyProposal(proposalItr->second, "Ready check updated.");

            return;
        }

        if (command.rfind("DECLINE|", 0) == 0)
        {
            uint64 proposalId = 0;
            try
            {
                proposalId = std::stoull(command.substr(8));
            }
            catch (...)
            {
                SendError(player, "Invalid ready check.");
                return;
            }

            auto proposalItr = Proposals.find(proposalId);
            if (proposalItr != Proposals.end())
            {
                MatchProposal proposal = proposalItr->second;
                NotifyProposal(proposal, player->GetName() + " declined the ready check.");
                ClearProposal(proposalId);
            }
            return;
        }

        if (command.rfind("LIST|", 0) == 0)
        {
            if (IsPlayerQueued(player->GetGUID().GetCounter()) || GetPlayerProposalId(player->GetGUID().GetCounter()))
            {
                SendError(player, "Leave the matchmaking queue before creating a manual listing.");
                return;
            }

            DungeonSelection selection;
            uint32 tier = 0;
            std::string note;
            std::string selectionError;
            if (!ResolveListingCommand(command, selection, tier, note, selectionError))
            {
                SendError(player, selectionError);
                return;
            }

            if (tier)
            {
                std::string capstoneError;
                if (!HasCapstoneKeyForTier(player, selection.SeasonId, selection.DungeonId, tier, capstoneError))
                {
                    SendError(player, capstoneError.empty() ? "You need that capstone key in your bags before listing it." : capstoneError);
                    return;
                }
            }

            Role role = GetPlayerRole(player->GetGUID().GetCounter());
            if (role == Role::Unknown)
            {
                SendError(player, "Select a role before listing yourself.");
                return;
            }

            ManualListings[player->GetGUID().GetCounter()] = ManualListing{
                player->GetGUID().GetCounter(), role, selection.SeasonId, selection.DungeonId, tier, GetGameTime(), note };
            BroadcastPayloadToQueuedAndListed();
            SendPayload(player);
            return;
        }

        if (command == "DELIST")
        {
            ManualListings.erase(player->GetGUID().GetCounter());
            BroadcastPayloadToQueuedAndListed();
            SendPayload(player);
            return;
        }
    }
};

class custom_dungeon_matchmaking_commandscript : public CommandScript
{
public:
    custom_dungeon_matchmaking_commandscript() : CommandScript("custom_dungeon_matchmaking_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable queueCommandTable =
        {
            { "solo",  HandleQueueSoloCommand,  rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "group", HandleQueueGroupCommand, rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No }
        };

        static ChatCommandTable matchCommandTable =
        {
            { "role",    HandleRoleCommand,    rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "status",  HandleStatusCommand,  rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "queue",   queueCommandTable },
            { "leave",   HandleLeaveCommand,   rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "list",    HandleListCommand,    rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "delist",  HandleDelistCommand,  rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "accept",  HandleAcceptCommand,  rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "decline", HandleDeclineCommand, rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No }
        };

        static ChatCommandTable commandTable =
        {
            { "match", matchCommandTable }
        };

        return commandTable;
    }

private:
    static std::string Trim(std::string value)
    {
        value.erase(value.begin(), std::find_if(value.begin(), value.end(), [](unsigned char c) { return !std::isspace(c); }));
        value.erase(std::find_if(value.rbegin(), value.rend(), [](unsigned char c) { return !std::isspace(c); }).base(), value.end());
        return value;
    }

    static bool IsUnsignedNumber(std::string const& value)
    {
        return !value.empty() && std::all_of(value.begin(), value.end(), [](unsigned char c) { return std::isdigit(c); });
    }

    static uint32 ParseTierArg(Tail args, std::string* rest = nullptr)
    {
        std::string value = Trim(std::string(args));
        if (rest)
            rest->clear();
        if (value.empty())
            return 0;

        std::istringstream stream(value);
        std::string first;
        stream >> first;
        if (!IsUnsignedNumber(first))
        {
            if (rest)
                *rest = value;
            return 0;
        }

        std::string trailing;
        std::getline(stream, trailing);
        if (rest)
            *rest = Trim(trailing);
        return ParseTier(first);
    }

    static uint64 ParseProposalArg(Tail args, Player* player)
    {
        std::string value = Trim(std::string(args));
        if (value.empty())
            return player ? GetPlayerProposalId(player->GetGUID().GetCounter()) : 0;

        try
        {
            return std::stoull(value);
        }
        catch (...) { }

        return 0;
    }

    static void SendCommandStatus(ChatHandler* handler, Player* player)
    {
        if (!player)
            return;

        ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
        Role const role = EnsurePlayerRoleLoaded(player);
        AccountProgress progress = GetProgress(player);
        handler->PSendSysMessage("Matchmaking role: %s. League: %s, rating %u.",
            RoleName(role).c_str(), progress.LeagueName.c_str(), progress.Rating);

        bool foundQueue = false;
        for (QueueUnit const& unit : Queue)
        {
            auto memberItr = std::find_if(unit.Members.begin(), unit.Members.end(), [guid](QueuedMember const& member) { return member.Guid == guid; });
            if (memberItr == unit.Members.end())
                continue;

            DungeonSelection selection;
            std::string error;
            LoadDungeonSelection(unit.DungeonId, selection, error);
            handler->PSendSysMessage("Queued for %s %s%s for %u seconds.",
                selection.Name.c_str(), unit.GroupQueue ? "as group" : "solo",
                unit.CapstoneTier ? (" +" + std::to_string(unit.CapstoneTier)).c_str() : "",
                GetGameTime() - unit.EnqueuedAt);
            foundQueue = true;
            break;
        }

        if (!foundQueue)
            handler->SendSysMessage("You are not in the matchmaking queue.");

        if (ManualListings.count(guid))
            handler->SendSysMessage("You have an active manual listing.");

        if (uint64 const proposalId = GetPlayerProposalId(guid))
        {
            auto proposalItr = Proposals.find(proposalId);
            if (proposalItr != Proposals.end())
            {
                uint32 const expiresIn = proposalItr->second.CreatedAt + ProposalLifetimeSeconds > GetGameTime()
                    ? proposalItr->second.CreatedAt + ProposalLifetimeSeconds - GetGameTime()
                    : 0;
                handler->PSendSysMessage("Ready check %llu: %s. Expires in %u seconds. Use .match accept or .match decline.",
                    static_cast<unsigned long long>(proposalId), ProposalMembersText(proposalItr->second).c_str(), expiresIn);
            }
        }
    }

    static bool QueuePlayer(ChatHandler* handler, bool group, Tail args)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return true;

        if (!group && player->GetGroup())
        {
            handler->SendSysMessage("You are already in a group. Use .match queue group or leave the group first.");
            return true;
        }

        uint32 const tier = ParseTierArg(args);
        DungeonSelection selection;
        std::string error;
        if (!LoadDungeonSelection(0, selection, error))
        {
            handler->SendSysMessage(error.c_str());
            return true;
        }

        QueueUnit unit = group ? BuildGroupUnit(player, selection, tier, error) : BuildSoloUnit(player, selection, tier);
        if (!error.empty() || !ValidateQueueUnit(unit, error))
        {
            handler->SendSysMessage(error.empty() ? "Unable to queue for matchmaking." : error.c_str());
            return true;
        }

        for (QueuedMember const& member : unit.Members)
            ManualListings.erase(member.Guid);

        Queue.push_back(unit);
        handler->PSendSysMessage("Queued for %s%s%s.",
            selection.Name.c_str(), tier ? " +" : "", tier ? std::to_string(tier).c_str() : "");

        for (QueuedMember const& member : unit.Members)
            if (Player* memberPlayer = FindPlayer(member.Guid))
                SendPayload(memberPlayer);

        TryCreateMatch();
        return true;
    }

    static bool HandleRoleCommand(ChatHandler* handler, Tail args)
    {
        Player* player = handler->GetSession()->GetPlayer();
        std::string roleText = Trim(std::string(args));
        Role const role = ParseRole(roleText);
        if (role == Role::Unknown)
        {
            handler->SendSysMessage("Use .match role tank, .match role healer, or .match role dps.");
            return true;
        }

        if (!IsRoleAllowedForClass(player, role))
        {
            handler->SendSysMessage("That role is not available for your class.");
            return true;
        }

        PlayerRoles[player->GetGUID().GetCounter()] = role;
        SaveCharacterRolePreference(player, role, "match_command");
        handler->PSendSysMessage("Matchmaking role saved: %s.", RoleName(role).c_str());
        return true;
    }

    static bool HandleStatusCommand(ChatHandler* handler)
    {
        SendCommandStatus(handler, handler->GetSession()->GetPlayer());
        return true;
    }

    static bool HandleQueueSoloCommand(ChatHandler* handler, Tail args)
    {
        return QueuePlayer(handler, false, args);
    }

    static bool HandleQueueGroupCommand(ChatHandler* handler, Tail args)
    {
        return QueuePlayer(handler, true, args);
    }

    static bool HandleLeaveCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        LeaveAll(player);
        BroadcastPayloadToQueuedAndListed();
        handler->SendSysMessage("Left matchmaking queue, listings, and ready checks.");
        return true;
    }

    static bool HandleListCommand(ChatHandler* handler, Tail args)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return true;

        if (IsPlayerQueued(player->GetGUID().GetCounter()) || GetPlayerProposalId(player->GetGUID().GetCounter()))
        {
            handler->SendSysMessage("Leave the matchmaking queue before creating a manual listing.");
            return true;
        }

        std::string note;
        uint32 const tier = ParseTierArg(args, &note);
        DungeonSelection selection;
        std::string error;
        if (!LoadDungeonSelection(0, selection, error))
        {
            handler->SendSysMessage(error.c_str());
            return true;
        }

        if (tier)
        {
            std::string capstoneError;
            if (!HasCapstoneKeyForTier(player, selection.SeasonId, selection.DungeonId, tier, capstoneError))
            {
                handler->SendSysMessage(capstoneError.empty() ? "You need that capstone key in your bags before listing it." : capstoneError.c_str());
                return true;
            }
        }

        Role const role = EnsurePlayerRoleLoaded(player);
        if (role == Role::Unknown)
        {
            handler->SendSysMessage("Select a role before listing yourself.");
            return true;
        }

        ManualListings[player->GetGUID().GetCounter()] = ManualListing{
            player->GetGUID().GetCounter(), role, selection.SeasonId, selection.DungeonId, tier, GetGameTime(), TrimNote(note) };
        BroadcastPayloadToQueuedAndListed();
        handler->PSendSysMessage("Listed for %s%s%s.", selection.Name.c_str(), tier ? " +" : "", tier ? std::to_string(tier).c_str() : "");
        return true;
    }

    static bool HandleDelistCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (player)
            ManualListings.erase(player->GetGUID().GetCounter());
        BroadcastPayloadToQueuedAndListed();
        handler->SendSysMessage("Manual listing removed.");
        return true;
    }

    static bool HandleAcceptCommand(ChatHandler* handler, Tail args)
    {
        Player* player = handler->GetSession()->GetPlayer();
        uint64 const proposalId = ParseProposalArg(args, player);
        auto proposalItr = Proposals.find(proposalId);
        if (!proposalId || proposalItr == Proposals.end() || GetPlayerProposalId(player->GetGUID().GetCounter()) != proposalId)
        {
            handler->SendSysMessage("That ready check is no longer active.");
            return true;
        }

        proposalItr->second.Accepted.insert(player->GetGUID().GetCounter());
        if (proposalItr->second.Accepted.size() == proposalItr->second.Members.size())
        {
            MatchProposal proposal = proposalItr->second;
            if (CreateMatchedGroup(proposal))
            {
                std::string error;
                if (LaunchMatchedDungeon(proposal, error))
                    NotifyProposal(proposal, "Group formed. Launching your dungeon run.");
                else
                    NotifyProposal(proposal, error.empty() ? "Group formed, but dungeon launch failed." : error);
            }
            else
                NotifyProposal(proposal, "Group formation failed because a player joined another group or went offline.");
            ClearProposal(proposalId);
        }
        else
            NotifyProposal(proposalItr->second, "Ready check updated.");

        handler->SendSysMessage("Ready check accepted.");
        return true;
    }

    static bool HandleDeclineCommand(ChatHandler* handler, Tail args)
    {
        Player* player = handler->GetSession()->GetPlayer();
        uint64 const proposalId = ParseProposalArg(args, player);
        auto proposalItr = Proposals.find(proposalId);
        if (proposalId && proposalItr != Proposals.end())
        {
            MatchProposal proposal = proposalItr->second;
            NotifyProposal(proposal, player->GetName() + " declined the ready check.");
            ClearProposal(proposalId);
        }

        handler->SendSysMessage("Ready check declined.");
        return true;
    }
};

void AddSC_custom_dungeon_matchmaking()
{
    new custom_dungeon_matchmaking_world();
    new custom_dungeon_matchmaking_player();
    new custom_dungeon_matchmaking_commandscript();
}
