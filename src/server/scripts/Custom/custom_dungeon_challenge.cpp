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
#include "custom_dungeon_challenge_api.h"
#include "custom_dungeon_loadouts.h"
#include "Chat.h"
#include "ChatPackets.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "GameObjectAI.h"
#include "GameObject.h"
#include "Group.h"
#include "Item.h"
#include "Log.h"
#include "Mail.h"
#include "Map.h"
#include "MapManager.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "RBAC.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"
#include "WorldSession.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace Trinity::ChatCommands;

namespace
{
enum class RunState : uint8
{
    WaitingReady,
    Countdown,
    InProgress,
    Completed,
    Failed,
    Abandoned
};

struct DungeonRewardInfo
{
    std::string CompletionKey = "rfc_completion_cache";
    std::string FirstClearKey = "rfc_first_clear_bonus";
    std::string CapstoneKey = "rfc_capstone_bonus";
    std::string FailureKey = "rfc_failure_practice";
    uint32 CompletionQuantity = 10;
    uint32 FirstClearQuantity = 25;
    uint32 CapstoneBonusPerTier = 5;
    uint32 FailureQuantity = 2;
};

struct DungeonPlacementInfo
{
    bool HasStaging = false;
    bool HasGate = false;
    bool HasKeystone = false;
    bool HasCache = false;
    ObjectGuid::LowType GateSpawnId = 0;
    ObjectGuid::LowType KeystoneSpawnId = 0;
    uint32 GateObjectEntry = 0;
    uint32 KeystoneObjectEntry = 0;
    uint32 CacheObjectEntry = 0;
    float GateX = 0.0f;
    float GateY = 0.0f;
    float GateZ = 0.0f;
    float GateO = 0.0f;
    float KeystoneX = 0.0f;
    float KeystoneY = 0.0f;
    float KeystoneZ = 0.0f;
    float KeystoneO = 0.0f;
    float StagingX = 0.0f;
    float StagingY = 0.0f;
    float StagingZ = 0.0f;
    float StagingO = 0.0f;
    float CacheX = 0.0f;
    float CacheY = 0.0f;
    float CacheZ = 0.0f;
    float CacheO = 0.0f;
};

struct DungeonInfo
{
    uint32 DungeonId = 0;
    uint32 SeasonId = 0;
    uint32 LeagueId = 0;
    uint32 MapId = 0;
    std::string Name;
    std::string Mode;
    uint32 TimeLimitSeconds = 0;
    uint32 ThreeStarSeconds = 0;
    uint32 TwoStarSeconds = 0;
    uint32 OneStarSeconds = 0;
    uint32 CreatureKillTarget = 0;
    DungeonRewardInfo Rewards;
    DungeonPlacementInfo Placements;
};

struct CapstoneInfo
{
    uint32 SeasonId = 0;
    uint32 DungeonId = 0;
    uint32 ItemEntry = 0;
    uint32 Tier = 0;
    std::string DisplayName;
    float HealthMultiplier = 1.0f;
    float DamageMultiplier = 1.0f;
    uint32 CreatureKillTarget = 0;
    uint32 ThreeStarSeconds = 0;
    uint32 TwoStarSeconds = 0;
    uint32 OneStarSeconds = 0;
};

struct AffixInfo
{
    uint32 AffixId = 0;
    uint32 SeasonId = 0;
    std::string Slug;
    std::string Name;
    std::string Description;
    uint32 SpellId = 0;
    uint32 VisualSpellId = 0;
    uint32 MinCapstoneTier = 0;
    uint32 MaxCapstoneTier = 0;
    float HealthMultiplier = 1.0f;
    float DamageMultiplier = 1.0f;
};

struct LeaderboardConfig
{
    float ScoreWeight = 1.0f;
    float TimeWeight = 1.0f;
    uint32 DeathPenalty = 250;
};

struct DungeonRunMemberSnapshot
{
    ObjectGuid::LowType CharacterGuid = 0;
    uint32 AccountId = 0;
    uint8 Class = 0;
    std::string Name;
    std::string Role = "unknown";
    uint64 LoadoutId = 0;
    uint64 LoadoutSnapshotId = 0;
    uint64 GearTemplateId = 0;
    std::string SpecKey = "role_default";
    std::string GearHash;
    std::string TalentHash;
    std::string GlyphHash;
    std::string LoadoutHash;
    ObjectGuid::LowType GroupGuid = 0;
    uint32 JoinedAt = 0;
};

struct DungeonRun
{
    uint32 SeasonId = 0;
    uint32 DungeonId = 0;
    std::string Mode;
    uint32 MapId = 0;
    uint32 InstanceId = 0;
    RunState State = RunState::WaitingReady;
    uint32 StartTime = 0;
    uint32 EndTime = 0;
    uint32 LastAnnounceTime = 0;
    uint32 CountdownEndTime = 0;
    uint32 LastCountdownSecond = 0;
    uint32 LastGateCheckTime = 0;
    uint32 Deaths = 0;
    uint32 FinalScore = 0;
    std::string ResultReason;
    std::string InvalidReason;
    bool InvalidationAnnounced = false;
    uint32 CreatureKills = 0;
    uint8 Stars = 0;
    uint32 CapstoneTier = 0;
    uint32 CapstoneItemEntry = 0;
    std::string CapstoneDisplayName;
    float CapstoneHealthMultiplier = 1.0f;
    float CapstoneDamageMultiplier = 1.0f;
    uint32 CapstoneCreatureKillTarget = 0;
    uint32 CapstoneThreeStarSeconds = 0;
    uint32 CapstoneTwoStarSeconds = 0;
    uint32 CapstoneOneStarSeconds = 0;
    std::vector<uint32> ActiveAffixIds;
    std::string ActiveAffixNames;
    std::string ActiveAffixDescriptions;
    uint32 LastAffixPulseTime = 0;
    uint32 NextAffixIndicatorRefreshTime = 0;
    uint32 NextCinderwakeTime = 0;
    uint32 NextMoltenCommandTime = 0;
    uint32 NextMoltenCommandGlowTime = 0;
    ObjectGuid::LowType CapstoneOwnerGuid = 0;
    bool CapstoneLocked = false;
    bool CapstoneConsumed = false;
    bool StagingInitialized = false;
    float StagingX = 0.0f;
    float StagingY = 0.0f;
    float StagingZ = 0.0f;
    float StagingO = 0.0f;
    ObjectGuid ControllerGuid;
    ObjectGuid BarrierGuid;
    ObjectGuid KeystoneGuid;
    ObjectGuid RewardChestGuid;
    bool BarrierIsStaticSpawn = false;
    bool RewardChestPositionSet = false;
    float RewardChestX = 0.0f;
    float RewardChestY = 0.0f;
    float RewardChestZ = 0.0f;
    float RewardChestO = 0.0f;
    uint64 CharacterRunId = 0;
    std::map<ObjectGuid::LowType, uint32> PendingMenuOpenTimes;
    std::set<uint32> RequiredBosses;
    std::set<uint32> KilledBosses;
    std::set<ObjectGuid::LowType> KilledCreatureGuids;
    std::set<ObjectGuid::LowType> ScaledCreatureGuids;
    std::set<ObjectGuid::LowType> AffixEmpoweredCreatureGuids;
    std::set<ObjectGuid::LowType> PrestartLockedCreatureGuids;
    std::set<ObjectGuid::LowType> ReadyPlayers;
    std::set<ObjectGuid::LowType> Participants;
    std::set<ObjectGuid::LowType> RewardedPlayers;
    std::map<ObjectGuid::LowType, std::string> PlayerRoles;
    std::vector<DungeonRunMemberSnapshot> RosterSnapshot;
    std::map<ObjectGuid::LowType, uint32> LastDeathCreditTimes;
    std::map<ObjectGuid::LowType, ObjectGuid::LowType> StartingGroupGuids;
    std::map<ObjectGuid::LowType, Position> LastFairPlayPositions;
    std::map<ObjectGuid::LowType, uint32> LastFairPlaySampleTimes;
    std::map<ObjectGuid::LowType, std::string> LockedGearHashes;
    std::map<ObjectGuid::LowType, uint64> DamageDone;
    std::map<ObjectGuid::LowType, uint64> HealingDone;
    std::map<ObjectGuid::LowType, uint64> DamageTaken;
    uint32 LastActiveCheckpointTime = 0;
    bool OutcomePersisted = false;
};

std::map<uint32, DungeonInfo> DungeonsById;
std::map<uint32, std::vector<uint32>> DungeonIdsByMap;
std::map<uint32, CapstoneInfo> CapstonesByItemEntry;
std::map<std::pair<uint32, uint32>, CapstoneInfo> CapstonesByDungeonTier;
std::map<uint32, AffixInfo> AffixesById;
std::map<uint32, std::set<uint32>> RequiredBossesByDungeonId;
std::map<std::pair<uint32, uint32>, uint32> EnemyForceValuesByDungeonEntry;
std::map<std::pair<uint32, uint32>, LeaderboardConfig> LeaderboardConfigByDungeon;
std::set<uint32> ForbiddenAuraIds;
std::set<uint32> ForbiddenItemIds;
std::map<std::pair<uint32, uint32>, DungeonRun> Runs;

struct PendingMatchmakingLaunch
{
    uint64 LaunchId = 0;
    uint32 SeasonId = 0;
    uint32 DungeonId = 0;
    uint32 CapstoneTier = 0;
    uint32 ExpiresAt = 0;
    std::string Role;
};

struct PendingDungeonRespawn
{
    uint32 MapId = 0;
    float X = 0.0f;
    float Y = 0.0f;
    float Z = 0.0f;
    float O = 0.0f;
    uint32 ExpiresAt = 0;
};

std::map<ObjectGuid::LowType, PendingMatchmakingLaunch> PendingMatchmakingLaunches;
std::map<uint64, std::set<ObjectGuid::LowType>> PendingMatchmakingLaunchMembers;
std::map<ObjectGuid::LowType, PendingDungeonRespawn> PendingDungeonRespawns;
uint64 NextMatchmakingLaunchId = 1;
constexpr uint32 MatchmakingLaunchLifetimeSeconds = 120;

constexpr uint32 GameObjectFireBarrier = 186859;
constexpr uint32 GameObjectDungeonChallengeKeystone = 244606;
constexpr uint32 GameObjectDungeonRewardChest = 244607;
constexpr uint32 ItemCinderSigil = 13652;
constexpr uint32 RfcDungeonId = 1001;
constexpr ObjectGuid::LowType RfcChallengeGateSpawnId = 2134531;
constexpr ObjectGuid::LowType RfcChallengeKeystoneSpawnId = 2134532;
constexpr uint32 DungeonChallengeGossipText = 43286;
constexpr uint32 DungeonChallengeTrackerQuestBase = 432870;
constexpr uint32 AffixCinderwakeId = 1001;
constexpr uint32 AffixMoltenCommandId = 1002;
constexpr uint32 SpellCinderwake = 910201;
constexpr uint32 SpellMoltenCommand = 910203;
constexpr uint32 SpellAffixFireVisual = 11970;
constexpr uint32 SpellAffixCinderwakeImpactVisual = 33002;
constexpr uint32 SpellAffixMoltenVisual = 62530;
constexpr uint32 SpellAffixMoltenCommandPulseVisual = 22428;
constexpr uint32 SpellAffixMoltenCommandImpactVisual = 17731;
constexpr uint8 TrackerCompletionCounter = 0;
constexpr uint8 TrackerBossCounter = 1;
constexpr float StagingRadius = 22.0f;
constexpr uint32 CountdownSeconds = 10;
constexpr char const* DungeonPatchPrefix = "NSD";
constexpr char const* RewardCurrencyKey = "cinder_sigil";
constexpr char const* RewardCurrencyName = "Cinder Sigils";
constexpr char const* RewardKeyFirstCapstoneKey = "rfc_first_capstone_key";
constexpr char const* RewardKeyOwnerCapstoneKey = "rfc_owner_capstone_key";
constexpr uint32 RewardPostmasterEntry = 34337;
constexpr uint32 RequiredTanks = 1;
constexpr uint32 RequiredHealers = 1;
constexpr uint32 RequiredDamage = 3;
constexpr uint32 RequiredPartySize = RequiredTanks + RequiredHealers + RequiredDamage;
constexpr float FairPlayMaxMovementYardsPerSecond = 65.0f;
constexpr uint32 FairPlayMinimumMovementSampleSeconds = 1;
constexpr uint32 DungeonRespawnRedirectSeconds = 30;
constexpr uint32 PendingCapstoneRefundGraceSeconds = 120;
constexpr uint32 ActiveRunCheckpointSeconds = 5;
constexpr UnitFlags PrestartCreatureLockFlags = UnitFlags(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_UNINTERACTIBLE);
constexpr float RfcChallengeStartX = 2.144678f;
constexpr float RfcChallengeStartY = -16.337450f;
constexpr float RfcChallengeStartZ = -18.181616f;
constexpr float RfcChallengeStartO = 4.728135f;
constexpr uint32 StartingZoneMap = 0;
constexpr float StartingZoneX = -8225.055664f;
constexpr float StartingZoneY = -138.286469f;
constexpr float StartingZoneZ = 235.702042f;
constexpr float StartingZoneO = 2.003877f;
constexpr uint32 StartingZoneArea = 0;
constexpr uint32 ActionReady = GOSSIP_ACTION_INFO_DEF + 1;
constexpr uint32 ActionStatus = GOSSIP_ACTION_INFO_DEF + 2;
constexpr uint32 ActionAbandon = GOSSIP_ACTION_INFO_DEF + 3;
constexpr uint32 ActionClose = GOSSIP_ACTION_INFO_DEF + 4;
constexpr uint32 ActionRoleTank = GOSSIP_ACTION_INFO_DEF + 5;
constexpr uint32 ActionRoleHealer = GOSSIP_ACTION_INFO_DEF + 6;
constexpr uint32 ActionRoleDamage = GOSSIP_ACTION_INFO_DEF + 7;
constexpr uint32 ActionReset = GOSSIP_ACTION_INFO_DEF + 8;

struct RewardCatalogEntry
{
    uint32 RewardId = 0;
    std::string RewardKey;
    std::string Name;
    std::string CurrencyKey = RewardCurrencyKey;
    uint32 Quantity = 0;
    uint32 ItemEntry = ItemCinderSigil;
    uint32 ItemQuantity = 1;
    bool Found = false;
};

struct RewardComponent
{
    std::string RewardKey;
    std::string Reason;
    uint32 Amount = 0;
};

struct RewardGrantSummary
{
    uint32 TotalAmount = 0;
    uint32 CompletionAmount = 0;
    uint32 FirstClearAmount = 0;
    uint32 CapstoneAmount = 0;
    uint32 PracticeAmount = 0;
    bool AttemptedPhysicalItem = false;
    bool AllPhysicalItemsDelivered = true;
    bool AnyPhysicalItemsMailed = false;
    bool KeyAwarded = false;
    bool KeyMailed = false;
    bool KeyDelivered = true;
    uint32 KeyTier = 0;
    uint32 KeyItemEntry = 0;
    std::string KeyName;
    std::string KeyReason;
    bool GearRollAttempted = false;
    bool GearAwarded = false;
    bool GearMailed = false;
    uint32 GearTier = 0;
    uint32 GearItemEntry = 0;
    std::string GearName;
};

struct AccountSeasonProgress
{
    uint32 CurrentLeagueId = 1;
    uint32 HighestLeagueId = 1;
    uint32 Rating = 0;
    uint32 BestScore = 0;
};

struct LeagueUnlockRule
{
    uint32 FromLeagueId = 0;
    uint32 ToLeagueId = 0;
    uint32 RequiredCoreClears = 0;
    uint32 RequiredRating = 0;
    uint32 RequiredCapstoneDungeonId = 0;
    uint32 RequiredCapstoneTier = 0;
    bool RequireTimedClear = false;
    bool HasMaxDeaths = false;
    uint32 MaxDeaths = 0;
};

DungeonRun* GetRunForPlayer(Player* player);
bool IsChallengeTestPlayer(Player const* player);
std::string GetPlayerRole(DungeonRun const& run, ObjectGuid::LowType guid);
uint64 GetRunStat(std::map<ObjectGuid::LowType, uint64> const& stats, ObjectGuid::LowType guid);

DungeonInfo const* GetDefaultDungeonInfoForMap(uint32 mapId)
{
    auto indexItr = DungeonIdsByMap.find(mapId);
    if (indexItr == DungeonIdsByMap.end() || indexItr->second.empty())
        return nullptr;
    if (indexItr->second.size() != 1)
        return nullptr;

    auto dungeonItr = DungeonsById.find(indexItr->second.front());
    return dungeonItr != DungeonsById.end() ? &dungeonItr->second : nullptr;
}

DungeonInfo const* GetDungeonInfoByDungeonId(uint32 dungeonId)
{
    auto itr = DungeonsById.find(dungeonId);
    return itr != DungeonsById.end() ? &itr->second : nullptr;
}

DungeonInfo const* GetDungeonInfo(uint32 mapId)
{
    return GetDefaultDungeonInfoForMap(mapId);
}

DungeonInfo const* GetDungeonInfo(DungeonRun const& run)
{
    if (run.DungeonId)
        return GetDungeonInfoByDungeonId(run.DungeonId);

    return GetDungeonInfo(run.MapId);
}

std::string FormatDuration(uint32 seconds)
{
    std::ostringstream stream;
    stream << (seconds / MINUTE) << "m " << (seconds % MINUTE) << "s";
    return stream.str();
}

uint32 GetActiveSeasonId()
{
    if (QueryResult result = WorldDatabase.Query("SELECT season_id FROM dl_seasons WHERE status = 'active' ORDER BY season_id DESC LIMIT 1"))
        return result->Fetch()[0].GetUInt32();

    return 1;
}

std::string GetDungeonRewardKeyPrefix(DungeonInfo const& info)
{
    if (QueryResult result = WorldDatabase.PQuery(
        "SELECT internal_name FROM dl_dungeons WHERE season_id = {} AND dungeon_id = {} LIMIT 1",
        info.SeasonId, info.DungeonId))
    {
        std::string prefix = result->Fetch()[0].GetString();
        for (char& c : prefix)
        {
            if (std::isalnum(static_cast<unsigned char>(c)))
                c = char(std::tolower(static_cast<unsigned char>(c)));
            else
                c = '_';
        }

        while (prefix.find("__") != std::string::npos)
            prefix.replace(prefix.find("__"), 2, "_");

        if (!prefix.empty())
            return prefix;
    }

    return "dungeon_" + std::to_string(info.DungeonId);
}

std::string NormalizeRole(std::string role)
{
    role.erase(role.begin(), std::find_if(role.begin(), role.end(), [](unsigned char c) { return !std::isspace(c); }));
    role.erase(std::find_if(role.rbegin(), role.rend(), [](unsigned char c) { return !std::isspace(c); }).base(), role.end());
    std::transform(role.begin(), role.end(), role.begin(), [](unsigned char c) { return char(std::tolower(c)); });

    if (role == "tank")
        return "tank";
    if (role == "heal" || role == "heals" || role == "healer")
        return "healer";
    if (role == "dps" || role == "damage" || role == "damager")
        return "damage";

    return "";
}

char const* GetRoleDisplayName(std::string const& role)
{
    if (role == "tank")
        return "Tank";
    if (role == "healer")
        return "Healer";
    if (role == "damage")
        return "DPS";

    return "Unassigned";
}

void ForEachPlayerInRun(DungeonRun const& run, std::function<void(Player*)> const& callback)
{
    Map* map = sMapMgr->FindMap(run.MapId, run.InstanceId);
    if (!map)
        return;

    Map::PlayerList const& players = map->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        if (Player* player = itr->GetSource())
            callback(player);
}

std::set<ObjectGuid::LowType> GetCurrentPlayerGuids(DungeonRun const& run)
{
    std::set<ObjectGuid::LowType> guids;
    ForEachPlayerInRun(run, [&guids](Player* player)
    {
        guids.insert(player->GetGUID().GetCounter());
    });

    return guids;
}

bool HasPlayersInRun(DungeonRun const& run, ObjectGuid::LowType excludedGuid = 0)
{
    bool hasPlayers = false;
    ForEachPlayerInRun(run, [&hasPlayers, excludedGuid](Player* player)
    {
        if (!player)
            return;

        if (excludedGuid && player->GetGUID().GetCounter() == excludedGuid)
            return;

        hasPlayers = true;
    });

    return hasPlayers;
}

void SendRunMessage(DungeonRun const& run, std::string const& message)
{
    ForEachPlayerInRun(run, [&message](Player* player)
    {
        player->GetSession()->SendNotification("%s", message.c_str());
    });
}

ObjectGuid::LowType GetPlayerGroupGuid(Player const* player)
{
    Group const* group = player ? player->GetGroup() : nullptr;
    return group ? group->GetGUID().GetCounter() : 0;
}

bool IsRunLeaderboardRelevant(DungeonRun const& run)
{
    return run.State == RunState::Countdown || run.State == RunState::InProgress || run.State == RunState::Completed;
}

bool IsRunActiveForFairPlay(DungeonRun const& run)
{
    return run.State == RunState::InProgress;
}

void MarkRunInvalid(DungeonRun& run, std::string const& reason, Player* actor = nullptr)
{
    if (reason.empty() || !IsRunLeaderboardRelevant(run))
        return;

    if (run.InvalidReason.empty())
        run.InvalidReason = reason;

    if (!run.InvalidationAnnounced)
    {
        run.InvalidationAnnounced = true;
        std::string message = "This run is no longer leaderboard-valid: " + run.InvalidReason + ".";
        if (actor)
            message += " Triggered by " + actor->GetName() + ".";
        SendRunMessage(run, message);
    }
}

bool IsForbiddenMovementState(Player const* player)
{
    if (!player)
        return false;

    if (player->IsInFlight() || player->GetVehicle() || player->GetTransport())
        return false;

    return player->HasUnitMovementFlag(MOVEMENTFLAG_CAN_FLY | MOVEMENTFLAG_FLYING | MOVEMENTFLAG_DISABLE_GRAVITY |
        MOVEMENTFLAG_WATERWALKING | MOVEMENTFLAG_FALLING_SLOW | MOVEMENTFLAG_HOVER);
}

bool HasForbiddenAura(Player const* player, uint32& spellId)
{
    if (!player)
        return false;

    for (auto const& auraPair : player->GetAppliedAuras())
    {
        if (ForbiddenAuraIds.count(auraPair.first))
        {
            spellId = auraPair.first;
            return true;
        }
    }

    return false;
}

bool HasForbiddenItem(Player const* player, uint32& itemEntry)
{
    if (!player)
        return false;

    for (uint32 forbiddenItem : ForbiddenItemIds)
    {
        if (player->GetItemCount(forbiddenItem, false))
        {
            itemEntry = forbiddenItem;
            return true;
        }
    }

    return false;
}

bool IsSuspiciousAddonMovementCommand(std::string const& command)
{
    static std::array<char const*, 8> const SuspiciousPrefixes =
    {
        "MOVE|", "MOVEMENT|", "TELEPORT|", "PORT|", "POSITION|", "POS|", "SET_POS|", "WAYPOINT|"
    };

    return std::any_of(SuspiciousPrefixes.begin(), SuspiciousPrefixes.end(), [&command](char const* prefix)
    {
        return command.rfind(prefix, 0) == 0;
    });
}

void CheckChatFairPlay(Player* player, uint32 type, uint32 lang, std::string const& msg)
{
    if (!player)
        return;

    DungeonRun* run = GetRunForPlayer(player);
    if (!run || !IsRunActiveForFairPlay(*run))
        return;

    if (type != CHAT_MSG_WHISPER && !msg.empty() && msg[0] == '.' && IsChallengeTestPlayer(player))
        MarkRunInvalid(*run, "gm_command", player);

    if (type != CHAT_MSG_WHISPER || lang != LANG_ADDON)
        return;

    std::string const prefix = std::string(DungeonPatchPrefix) + '\t';
    std::string command = msg;
    if (command.rfind(prefix, 0) == 0)
        command = command.substr(prefix.size());

    if (IsSuspiciousAddonMovementCommand(command))
        MarkRunInvalid(*run, "addon_triggered_movement", player);
}

void SnapshotRunFairPlayState(DungeonRun& run)
{
    run.StartingGroupGuids.clear();
    run.LastFairPlayPositions.clear();
    run.LastFairPlaySampleTimes.clear();

    uint32 const now = GameTime::GetGameTime();
    ForEachPlayerInRun(run, [&run, now](Player* player)
    {
        if (!player)
            return;

        ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
        run.StartingGroupGuids[guid] = GetPlayerGroupGuid(player);
        run.LastFairPlayPositions[guid] = player->GetPosition();
        run.LastFairPlaySampleTimes[guid] = now;
    });
}

void SnapshotRunRoster(DungeonRun& run)
{
    run.RosterSnapshot.clear();
    uint32 const joinedAt = run.StartTime ? run.StartTime : GameTime::GetGameTime();

    ForEachPlayerInRun(run, [&run, joinedAt](Player* player)
    {
        if (!player)
            return;

        ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
        std::string role = GetPlayerRole(run, guid);
        DungeonRunMemberSnapshot member;
        member.CharacterGuid = guid;
        member.AccountId = player->GetSession()->GetAccountId();
        member.Class = player->GetClass();
        member.Name = player->GetName();
        member.Role = role.empty() ? "unknown" : role;
        PSXLoadouts::LoadoutInfo loadout;
        PSXLoadouts::SnapshotDefaultLoadout(player, run.CharacterRunId, "run_start", &loadout);
        member.LoadoutId = loadout.LoadoutId;
        member.LoadoutSnapshotId = loadout.SnapshotId;
        member.GearTemplateId = loadout.GearTemplateId;
        member.SpecKey = loadout.SpecKey;
        member.GearHash = loadout.GearHash;
        member.TalentHash = loadout.TalentHash;
        member.GlyphHash = loadout.GlyphHash;
        member.LoadoutHash = loadout.SnapshotHash;
        if (!member.GearHash.empty())
            run.LockedGearHashes[guid] = member.GearHash;
        member.GroupGuid = GetPlayerGroupGuid(player);
        member.JoinedAt = joinedAt;
        run.RosterSnapshot.push_back(member);
        run.Participants.insert(guid);
    });
}

std::vector<DungeonRunMemberSnapshot> GetRunRosterForPersistence(DungeonRun const& run)
{
    if (!run.RosterSnapshot.empty())
        return run.RosterSnapshot;

    std::vector<DungeonRunMemberSnapshot> roster;
    ForEachPlayerInRun(run, [&run, &roster](Player* player)
    {
        if (!player)
            return;

        ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
        DungeonRunMemberSnapshot member;
        member.CharacterGuid = guid;
        member.AccountId = player->GetSession()->GetAccountId();
        member.Class = player->GetClass();
        member.Name = player->GetName();
        member.Role = GetPlayerRole(run, guid);
        if (member.Role.empty())
            member.Role = "unknown";
        PSXLoadouts::LoadoutInfo loadout;
        PSXLoadouts::SnapshotDefaultLoadout(player, run.CharacterRunId, "persistence_fallback", &loadout);
        member.LoadoutId = loadout.LoadoutId;
        member.LoadoutSnapshotId = loadout.SnapshotId;
        member.GearTemplateId = loadout.GearTemplateId;
        member.SpecKey = loadout.SpecKey;
        member.GearHash = loadout.GearHash;
        member.TalentHash = loadout.TalentHash;
        member.GlyphHash = loadout.GlyphHash;
        member.LoadoutHash = loadout.SnapshotHash;
        member.GroupGuid = GetPlayerGroupGuid(player);
        member.JoinedAt = run.StartTime ? run.StartTime : run.EndTime;
        roster.push_back(member);
    });

    return roster;
}

void CheckPlayerFairPlay(DungeonRun& run, Player* player, uint32 now)
{
    if (!player || !IsRunActiveForFairPlay(run))
        return;

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    if (!run.Participants.count(guid))
    {
        MarkRunInvalid(run, "late_join", player);
        return;
    }

    if (IsChallengeTestPlayer(player))
    {
        MarkRunInvalid(run, "gm_mode_or_security", player);
        return;
    }

    auto groupItr = run.StartingGroupGuids.find(guid);
    ObjectGuid::LowType const currentGroupGuid = GetPlayerGroupGuid(player);
    if (groupItr == run.StartingGroupGuids.end() || groupItr->second != currentGroupGuid)
    {
        MarkRunInvalid(run, "party_changed", player);
        return;
    }

    if (IsForbiddenMovementState(player))
    {
        MarkRunInvalid(run, "forbidden_movement_state", player);
        return;
    }

    uint32 forbiddenAura = 0;
    if (HasForbiddenAura(player, forbiddenAura))
    {
        MarkRunInvalid(run, "forbidden_aura_" + std::to_string(forbiddenAura), player);
        return;
    }

    uint32 forbiddenItem = 0;
    if (HasForbiddenItem(player, forbiddenItem))
    {
        MarkRunInvalid(run, "forbidden_item_" + std::to_string(forbiddenItem), player);
        return;
    }

    auto gearItr = run.LockedGearHashes.find(guid);
    if (gearItr != run.LockedGearHashes.end() && !gearItr->second.empty())
    {
        std::string currentGearHash = PSXLoadouts::CurrentGearHash(player);
        if (currentGearHash != gearItr->second)
        {
            MarkRunInvalid(run, "gear_changed", player);
            return;
        }
    }

    auto positionItr = run.LastFairPlayPositions.find(guid);
    auto timeItr = run.LastFairPlaySampleTimes.find(guid);
    if (positionItr != run.LastFairPlayPositions.end() && timeItr != run.LastFairPlaySampleTimes.end())
    {
        uint32 const elapsed = now > timeItr->second ? now - timeItr->second : 0;
        if (elapsed >= FairPlayMinimumMovementSampleSeconds)
        {
            float const distance = player->GetPosition().GetExactDist(&positionItr->second);
            float const yardsPerSecond = distance / float(elapsed);
            if (yardsPerSecond > FairPlayMaxMovementYardsPerSecond)
            {
                MarkRunInvalid(run, "abnormal_movement", player);
                return;
            }
        }
    }

    run.LastFairPlayPositions[guid] = player->GetPosition();
    run.LastFairPlaySampleTimes[guid] = now;
}

void CheckRunFairPlay(DungeonRun& run, uint32 now)
{
    if (!IsRunActiveForFairPlay(run))
        return;

    std::set<ObjectGuid::LowType> currentPlayers = GetCurrentPlayerGuids(run);
    for (ObjectGuid::LowType guid : currentPlayers)
        if (!run.Participants.count(guid))
            MarkRunInvalid(run, "late_join");

    for (ObjectGuid::LowType guid : run.Participants)
        if (!currentPlayers.count(guid))
            MarkRunInvalid(run, "party_member_left_or_teleported");

    ForEachPlayerInRun(run, [&run, now](Player* player)
    {
        CheckPlayerFairPlay(run, player, now);
    });
}

std::string EscapeAddonField(std::string value)
{
    for (char& c : value)
        if (c == '|' || c == '\t' || c == '\n' || c == '\r')
            c = ' ';

    return value;
}

std::string EscapeSqlString(std::string value)
{
    WorldDatabase.EscapeString(value);
    return value;
}

std::string EscapeJsonString(std::string const& value)
{
    std::string escaped;
    escaped.reserve(value.size() + 8);
    for (char c : value)
    {
        switch (c)
        {
            case '\\':
                escaped += "\\\\";
                break;
            case '"':
                escaped += "\\\"";
                break;
            case '\n':
                escaped += "\\n";
                break;
            case '\r':
                escaped += "\\r";
                break;
            case '\t':
                escaped += "\\t";
                break;
            default:
                escaped += c;
                break;
        }
    }

    return escaped;
}

std::string JsonStringArray(std::vector<std::string> const& values)
{
    std::ostringstream stream;
    stream << '[';
    for (size_t i = 0; i < values.size(); ++i)
    {
        if (i)
            stream << ',';
        stream << '"' << EscapeJsonString(values[i]) << '"';
    }
    stream << ']';
    return stream.str();
}

std::string JsonNumberArray(std::vector<uint32> const& values)
{
    std::ostringstream stream;
    stream << '[';
    for (size_t i = 0; i < values.size(); ++i)
    {
        if (i)
            stream << ',';
        stream << values[i];
    }
    stream << ']';
    return stream.str();
}

std::string JoinDisplayNames(std::vector<std::string> const& values)
{
    std::ostringstream stream;
    for (size_t i = 0; i < values.size(); ++i)
    {
        if (i)
            stream << ", ";
        stream << values[i];
    }

    return stream.str();
}

std::string JoinActiveAffixNames(DungeonRun const& run)
{
    std::ostringstream stream;
    bool first = true;

    for (uint32 affixId : run.ActiveAffixIds)
    {
        auto itr = AffixesById.find(affixId);
        if (itr == AffixesById.end())
            continue;

        if (!first)
            stream << ", ";

        stream << itr->second.Name;
        first = false;
    }

    return stream.str();
}

std::string JoinActiveAffixDescriptions(DungeonRun const& run)
{
    std::ostringstream stream;
    bool first = true;

    for (uint32 affixId : run.ActiveAffixIds)
    {
        auto itr = AffixesById.find(affixId);
        if (itr == AffixesById.end())
            continue;

        if (!first)
            stream << "  ";

        stream << itr->second.Name << ": " << itr->second.Description;
        first = false;
    }

    return stream.str();
}

std::string GetActiveAffixJson(DungeonRun const& run)
{
    if (run.ActiveAffixIds.empty())
        return "[]";

    std::ostringstream stream;
    stream << '[';
    bool first = true;

    for (uint32 affixId : run.ActiveAffixIds)
    {
        auto itr = AffixesById.find(affixId);
        if (itr == AffixesById.end())
            continue;

        AffixInfo const& affix = itr->second;
        if (!first)
            stream << ',';

        stream << "{\\\"id\\\":" << affix.AffixId
               << ",\\\"slug\\\":\\\"" << EscapeJsonString(affix.Slug) << "\\\""
               << ",\\\"name\\\":\\\"" << EscapeJsonString(affix.Name) << "\\\""
               << ",\\\"spell_id\\\":" << affix.SpellId
               << "}";
        first = false;
    }

    stream << ']';
    return stream.str();
}

bool IsAffixActive(DungeonRun const& run, uint32 affixId)
{
    return std::find(run.ActiveAffixIds.begin(), run.ActiveAffixIds.end(), affixId) != run.ActiveAffixIds.end();
}

bool WorldTableExists(std::string tableName)
{
    WorldDatabase.EscapeString(tableName);
    return bool(WorldDatabase.PQuery(
        "SELECT 1 FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = '{}' LIMIT 1",
        tableName));
}

bool WorldColumnExists(std::string tableName, std::string columnName)
{
    WorldDatabase.EscapeString(tableName);
    WorldDatabase.EscapeString(columnName);
    return bool(WorldDatabase.PQuery(
        "SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = '{}' AND COLUMN_NAME = '{}' LIMIT 1",
        tableName, columnName));
}

bool CharacterColumnExists(std::string tableName, std::string columnName)
{
    CharacterDatabase.EscapeString(tableName);
    CharacterDatabase.EscapeString(columnName);
    return bool(CharacterDatabase.PQuery(
        "SELECT 1 FROM INFORMATION_SCHEMA.COLUMNS WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = '{}' AND COLUMN_NAME = '{}' LIMIT 1",
        tableName, columnName));
}

bool CharacterTableExists(std::string tableName)
{
    CharacterDatabase.EscapeString(tableName);
    return bool(CharacterDatabase.PQuery(
        "SELECT 1 FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = '{}' LIMIT 1",
        tableName));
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

uint32 GetRoleMask(std::string const& role)
{
    if (role == "tank")
        return RoleMaskTank;
    if (role == "healer")
        return RoleMaskHealer;
    if (role == "damage")
        return RoleMaskDamage;

    return 0;
}

bool IsRoleAllowedForClass(Player const* player, std::string const& role)
{
    return player && (GetAllowedRoleMaskForClass(player->GetClass()) & GetRoleMask(role));
}

std::string GetOnlyAllowedRoleForClass(uint8 playerClass)
{
    uint32 const mask = GetAllowedRoleMaskForClass(playerClass);
    if (mask == RoleMaskTank)
        return "tank";
    if (mask == RoleMaskHealer)
        return "healer";
    if (mask == RoleMaskDamage)
        return "damage";

    return "";
}

void SaveCharacterRolePreference(Player* player, std::string const& role, char const* source)
{
    if (!player || role.empty() || !CharacterTableExists("dl_character_role_preferences"))
        return;

    std::string escapedRole = role;
    std::string escapedSource = source ? source : "manual";
    CharacterDatabase.EscapeString(escapedRole);
    CharacterDatabase.EscapeString(escapedSource);

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_character_role_preferences "
        "(character_guid, account_id, class, role, source, updated_at) "
        "VALUES ({}, {}, {}, '{}', '{}', NOW()) "
        "ON DUPLICATE KEY UPDATE account_id = VALUES(account_id), class = VALUES(class), role = VALUES(role), source = VALUES(source), updated_at = NOW()",
        player->GetGUID().GetCounter(), player->GetSession()->GetAccountId(), uint32(player->GetClass()), escapedRole, escapedSource);
}

std::string GetSavedCharacterRolePreference(Player* player, std::string* source = nullptr)
{
    if (!player)
        return "";

    if (std::string onlyRole = GetOnlyAllowedRoleForClass(player->GetClass()); !onlyRole.empty())
    {
        SaveCharacterRolePreference(player, onlyRole, "class_default");
        if (source)
            *source = "class_default";
        return onlyRole;
    }

    if (!CharacterTableExists("dl_character_role_preferences"))
        return "";

    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT role, source FROM dl_character_role_preferences WHERE character_guid = {} LIMIT 1",
        player->GetGUID().GetCounter()))
    {
        Field* fields = result->Fetch();
        std::string role = NormalizeRole(fields[0].GetString());
        if (source)
            *source = fields[1].GetString();

        if (!role.empty() && IsRoleAllowedForClass(player, role))
            return role;
    }

    return "";
}

std::string GetPlayerRole(DungeonRun const& run, ObjectGuid::LowType guid);

bool ApplySavedCharacterRole(Player* player, DungeonRun& run)
{
    if (!player || run.State != RunState::WaitingReady)
        return false;

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    if (GetPlayerRole(run, guid) != "unknown")
        return false;

    std::string role = GetSavedCharacterRolePreference(player);
    if (role.empty())
        return false;

    run.PlayerRoles[guid] = role;
    run.Participants.insert(guid);
    return true;
}

std::string FirstExistingWorldColumn(std::string const& tableName, std::vector<std::string> const& columnNames)
{
    for (std::string const& columnName : columnNames)
        if (WorldColumnExists(tableName, columnName))
            return columnName;

    return "";
}

std::string FirstExistingCharacterColumn(std::string const& tableName, std::vector<std::string> const& columnNames)
{
    for (std::string const& columnName : columnNames)
        if (CharacterColumnExists(tableName, columnName))
            return columnName;

    return "";
}

char const* GetRunStateName(RunState state)
{
    switch (state)
    {
        case RunState::WaitingReady:
            return "waiting";
        case RunState::Countdown:
            return "countdown";
        case RunState::InProgress:
            return "active";
        case RunState::Completed:
            return "complete";
        case RunState::Failed:
            return "failed";
        case RunState::Abandoned:
            return "abandoned";
    }

    return "waiting";
}

char const* GetRunStateDbName(RunState state)
{
    switch (state)
    {
        case RunState::Completed:
            return "completed";
        case RunState::Failed:
            return "failed";
        case RunState::Abandoned:
            return "abandoned";
        case RunState::WaitingReady:
        case RunState::Countdown:
        case RunState::InProgress:
            return "invalid";
    }

    return "invalid";
}

void SendPatchMessage(Player* player, std::string const& payload)
{
    if (!player)
        return;

    WorldPackets::Chat::Chat packet;
    packet.Initialize(CHAT_MSG_WHISPER, LANG_ADDON, player, player, payload, 0, "", DEFAULT_LOCALE, DungeonPatchPrefix);
    player->SendDirectMessage(packet.Write());
}

std::string GetPlayerRole(DungeonRun const& run, ObjectGuid::LowType guid)
{
    auto itr = run.PlayerRoles.find(guid);
    return itr != run.PlayerRoles.end() ? itr->second : "unknown";
}

struct RoleCounts
{
    uint32 Tanks = 0;
    uint32 Healers = 0;
    uint32 Damage = 0;
    uint32 Unknown = 0;
};

RoleCounts GetRoleCounts(DungeonRun const& run, std::set<ObjectGuid::LowType> const& players)
{
    RoleCounts counts;
    for (ObjectGuid::LowType guid : players)
    {
        std::string role = GetPlayerRole(run, guid);
        if (role == "tank")
            ++counts.Tanks;
        else if (role == "healer")
            ++counts.Healers;
        else if (role == "damage")
            ++counts.Damage;
        else
            ++counts.Unknown;
    }

    return counts;
}

std::string GetRoleSummary(DungeonRun const& run)
{
    std::set<ObjectGuid::LowType> players = GetCurrentPlayerGuids(run);
    RoleCounts const counts = GetRoleCounts(run, players);

    std::ostringstream stream;
    stream << "Roles: Tank " << counts.Tanks << "/" << RequiredTanks << ", Healer " << counts.Healers << "/" << RequiredHealers
           << ", DPS " << counts.Damage << "/" << RequiredDamage;
    if (counts.Unknown)
        stream << ", Unassigned " << counts.Unknown;

    return stream.str();
}

bool IsChallengeTestPlayer(Player const* player)
{
    return player && (player->IsGameMaster() || player->GetSession()->GetSecurity() > SEC_PLAYER);
}

bool IsChallengeTestGroup(DungeonRun const& run, std::set<ObjectGuid::LowType> const& players)
{
    if (players.empty())
        return false;

    bool allTestPlayers = true;
    ForEachPlayerInRun(run, [&players, &allTestPlayers](Player* player)
    {
        if (!players.count(player->GetGUID().GetCounter()))
            return;

        if (!IsChallengeTestPlayer(player))
            allTestPlayers = false;
    });

    return allTestPlayers;
}

std::string GetCompletedRunInvalidReason(DungeonRun const& run)
{
    if (run.State != RunState::Completed)
        return "";

    if (!run.InvalidReason.empty())
        return run.InvalidReason;

    uint32 const duration = run.EndTime > run.StartTime ? run.EndTime - run.StartTime : 0;
    if (duration && duration < 180)
        return "duration_sanity_failed";

    if (IsChallengeTestGroup(run, run.Participants))
        return "test_or_gm_run";

    if (run.Participants.size() != RequiredPartySize)
        return "non_standard_party_size";

    RoleCounts const counts = GetRoleCounts(run, run.Participants);
    if (counts.Unknown)
        return "missing_role_selection";

    if (counts.Tanks != RequiredTanks || counts.Healers != RequiredHealers || counts.Damage != RequiredDamage)
        return "invalid_role_composition";

    return "";
}

uint32 GetOneStarSeconds(DungeonInfo const& info)
{
    return info.OneStarSeconds ? info.OneStarSeconds : info.TimeLimitSeconds;
}

uint32 GetTwoStarSeconds(DungeonInfo const& info)
{
    if (info.TwoStarSeconds)
        return info.TwoStarSeconds;

    uint32 const oneStar = GetOneStarSeconds(info);
    return oneStar > 1 ? std::max<uint32>(1, oneStar * 4 / 5) : oneStar;
}

uint32 GetThreeStarSeconds(DungeonInfo const& info)
{
    if (info.ThreeStarSeconds)
        return info.ThreeStarSeconds;

    uint32 const oneStar = GetOneStarSeconds(info);
    return oneStar > 1 ? std::max<uint32>(1, oneStar * 3 / 5) : oneStar;
}

uint32 GetRunCreatureKillTarget(DungeonRun const& run)
{
    if (run.CapstoneCreatureKillTarget)
        return run.CapstoneCreatureKillTarget;

    DungeonInfo const* info = GetDungeonInfo(run);
    return info ? info->CreatureKillTarget : 0;
}

uint32 GetRunOneStarSeconds(DungeonRun const& run, DungeonInfo const& info)
{
    return run.CapstoneOneStarSeconds ? run.CapstoneOneStarSeconds : GetOneStarSeconds(info);
}

uint32 GetRunTwoStarSeconds(DungeonRun const& run, DungeonInfo const& info)
{
    return run.CapstoneTwoStarSeconds ? run.CapstoneTwoStarSeconds : GetTwoStarSeconds(info);
}

uint32 GetRunThreeStarSeconds(DungeonRun const& run, DungeonInfo const& info)
{
    return run.CapstoneThreeStarSeconds ? run.CapstoneThreeStarSeconds : GetThreeStarSeconds(info);
}

uint32 GetRunCompletionPercent(DungeonRun const& run)
{
    uint32 const target = GetRunCreatureKillTarget(run);
    if (!target)
        return 0;

    return std::min<uint32>(100, run.CreatureKills * 100 / target);
}

uint32 GetDisplayedCreatureKills(DungeonRun const& run)
{
    uint32 const target = GetRunCreatureKillTarget(run);
    if (!target)
        return run.CreatureKills;

    return std::min<uint32>(run.CreatureKills, target);
}

bool HasKilledAllBosses(DungeonRun const& run)
{
    return !run.RequiredBosses.empty() && run.KilledBosses.size() >= run.RequiredBosses.size();
}

bool HasCompletedDungeonObjectives(DungeonRun const& run)
{
    if (!run.CapstoneTier)
        return HasKilledAllBosses(run);

    return GetRunCompletionPercent(run) >= 100 && HasKilledAllBosses(run);
}

bool CountsForCreatureProgress(Creature const* creature)
{
    return creature && !creature->IsPet() && !creature->IsTotem() && !creature->IsCritter() && !creature->IsSummon() && !creature->IsTrigger();
}

uint32 GetCreatureEnemyForceValue(DungeonRun const& run, Creature const* creature)
{
    if (!CountsForCreatureProgress(creature))
        return 0;

    if (run.RequiredBosses.count(creature->GetEntry()))
        return 0;

    auto itr = EnemyForceValuesByDungeonEntry.find({ run.DungeonId, creature->GetEntry() });
    if (itr != EnemyForceValuesByDungeonEntry.end())
        return itr->second;

    return 1;
}

bool IsPrestartLockedChallengeCreature(DungeonRun const& run, Creature const* creature)
{
    if (!run.CapstoneTier && !run.CapstoneItemEntry)
        return false;

    if (!creature || !creature->IsAlive() || !CountsForCreatureProgress(creature))
        return false;

    if (run.RequiredBosses.count(creature->GetEntry()))
        return true;

    return GetCreatureEnemyForceValue(run, creature) > 0;
}

void LockPrestartCreature(Creature* creature)
{
    if (!creature)
        return;

    creature->AttackStop();
    creature->CombatStop(true);
    creature->SetReactState(REACT_PASSIVE);
    creature->SetUnitFlag(PrestartCreatureLockFlags);
    creature->SetVisible(false);
}

void ReleasePrestartCreature(Creature* creature)
{
    if (!creature)
        return;

    creature->SetVisible(true);
    creature->RemoveUnitFlag(PrestartCreatureLockFlags);
    creature->SetReactState(REACT_AGGRESSIVE);
    creature->CombatStop(true);
}

void ApplyPrestartCreatureLock(DungeonRun& run)
{
    if (run.State != RunState::WaitingReady && run.State != RunState::Countdown)
        return;

    Map* map = sMapMgr->FindMap(run.MapId, run.InstanceId);
    if (!map)
        return;

    for (auto const& pair : map->GetCreatureBySpawnIdStore())
    {
        Creature* creature = pair.second;
        if (!IsPrestartLockedChallengeCreature(run, creature))
            continue;

        run.PrestartLockedCreatureGuids.insert(creature->GetGUID().GetCounter());
        LockPrestartCreature(creature);
    }
}

void ReleasePrestartCreatureLock(DungeonRun& run)
{
    if (run.PrestartLockedCreatureGuids.empty())
        return;

    Map* map = sMapMgr->FindMap(run.MapId, run.InstanceId);
    if (!map)
    {
        run.PrestartLockedCreatureGuids.clear();
        return;
    }

    for (auto const& pair : map->GetCreatureBySpawnIdStore())
    {
        Creature* creature = pair.second;
        if (!creature || !run.PrestartLockedCreatureGuids.count(creature->GetGUID().GetCounter()))
            continue;

        ReleasePrestartCreature(creature);
    }

    run.PrestartLockedCreatureGuids.clear();
}

uint32 GetDeathPenalty(DungeonInfo const& info)
{
    auto itr = LeaderboardConfigByDungeon.find({ info.SeasonId, info.DungeonId });
    return itr != LeaderboardConfigByDungeon.end() ? itr->second.DeathPenalty : 250;
}

LeaderboardConfig GetLeaderboardConfig(DungeonInfo const& info)
{
    auto itr = LeaderboardConfigByDungeon.find({ info.SeasonId, info.DungeonId });
    return itr != LeaderboardConfigByDungeon.end() ? itr->second : LeaderboardConfig();
}

uint8 CalculateStars(uint32 elapsed, DungeonInfo const& info)
{
    if (elapsed <= GetThreeStarSeconds(info))
        return 3;

    if (elapsed <= GetTwoStarSeconds(info))
        return 2;

    if (elapsed <= GetOneStarSeconds(info))
        return 1;

    return 0;
}

uint8 CalculateRunStars(DungeonRun const& run, uint32 elapsed, DungeonInfo const& info)
{
    if (!run.CapstoneTier)
        return 0;

    if (elapsed <= GetRunThreeStarSeconds(run, info))
        return 3;

    if (elapsed <= GetRunTwoStarSeconds(run, info))
        return 2;

    if (elapsed <= GetRunOneStarSeconds(run, info))
        return 1;

    return 0;
}

uint32 GetDungeonTrackerQuestId(DungeonInfo const& info)
{
    return DungeonChallengeTrackerQuestBase + info.DungeonId;
}

std::set<uint32> GetKnownDungeonTrackerQuestIds()
{
    std::set<uint32> questIds;
    questIds.insert(DungeonChallengeTrackerQuestBase);

    for (auto const& dungeonPair : DungeonsById)
        if (dungeonPair.second.DungeonId)
            questIds.insert(GetDungeonTrackerQuestId(dungeonPair.second));

    return questIds;
}

void RemoveDungeonTracker(Player* player, uint32 questId)
{
    if (!player)
        return;

    uint16 slot = player->FindQuestSlot(questId);
    if (slot < MAX_QUEST_LOG_SIZE)
        player->SetQuestSlot(slot, 0);

    player->RemoveTimedQuest(questId);

    if (player->GetQuestStatus(questId) != QUEST_STATUS_NONE)
        player->RemoveActiveQuest(questId);
}

void RemoveDungeonTrackers(Player* player)
{
    for (uint32 questId : GetKnownDungeonTrackerQuestIds())
        RemoveDungeonTracker(player, questId);
}

void UpdateDungeonTrackerForPlayer(Player* player, DungeonRun const& run, DungeonInfo const& info)
{
    (void)run;
    (void)info;

    if (!player)
        return;

    RemoveDungeonTrackers(player);
}

void UpdateDungeonTracker(DungeonRun const& run)
{
    DungeonInfo const* info = GetDungeonInfo(run);
    if (!info)
        return;

    ForEachPlayerInRun(run, [&run, info](Player* player)
    {
        UpdateDungeonTrackerForPlayer(player, run, *info);
    });
}

void ClearDungeonTracker(DungeonRun const& run)
{
    ForEachPlayerInRun(run, [](Player* player)
    {
        RemoveDungeonTrackers(player);
    });
}

uint32 CalculateScoreForElapsed(DungeonRun const& run, DungeonInfo const& info, uint32 elapsed)
{
    uint8 const stars = CalculateRunStars(run, elapsed, info);
    if (!stars)
        return 0;

    LeaderboardConfig const config = GetLeaderboardConfig(info);
    int32 scoreComponent = int32(stars) * 25000;
    scoreComponent += int32(run.CapstoneTier) * 5000;
    scoreComponent += int32(GetRunCompletionPercent(run)) * 100;
    scoreComponent += int32(run.KilledBosses.size()) * 1000;
    scoreComponent -= int32(run.Deaths) * int32(config.DeathPenalty);

    int32 timeComponent = int32(GetRunOneStarSeconds(run, info) > elapsed ? GetRunOneStarSeconds(run, info) - elapsed : 0) * 15;
    int32 const score = int32(std::round(float(scoreComponent) * config.ScoreWeight + float(timeComponent) * config.TimeWeight));

    return score > 0 ? uint32(score) : 0;
}

uint32 CalculateRatingForElapsed(DungeonRun const& run, DungeonInfo const& info, uint32 elapsed)
{
    return CalculateScoreForElapsed(run, info, elapsed);
}

uint32 CalculateRating(DungeonRun const& run, DungeonInfo const& info)
{
    uint32 const elapsed = run.EndTime > run.StartTime ? run.EndTime - run.StartTime : 0;
    return CalculateRatingForElapsed(run, info, elapsed);
}

uint32 CalculateScore(DungeonRun const& run, DungeonInfo const& info)
{
    uint32 const elapsed = run.EndTime > run.StartTime ? run.EndTime - run.StartTime : 0;
    return CalculateScoreForElapsed(run, info, elapsed);
}

uint32 CalculateLiveScore(DungeonRun const& run, DungeonInfo const& info)
{
    uint32 const elapsed = run.State == RunState::InProgress && run.StartTime ? GameTime::GetGameTime() - run.StartTime : 0;
    return CalculateScoreForElapsed(run, info, elapsed);
}

std::string JoinGuids(std::set<ObjectGuid::LowType> const& guids)
{
    std::ostringstream stream;
    bool first = true;

    for (ObjectGuid::LowType guid : guids)
    {
        if (!first)
            stream << ',';

        stream << guid;
        first = false;
    }

    return stream.str();
}

uint64 GenerateRunId(DungeonRun const& run)
{
    uint64 const msPart = uint64(GameTime::GetGameTimeMS() % 1000) * 1000000ULL;
    return uint64(run.StartTime) * 1000000000ULL + msPart + uint64(run.MapId) * 1000ULL + uint64(run.InstanceId % 1000);
}

std::string GetActiveRunStateDbName(RunState state)
{
    switch (state)
    {
        case RunState::Countdown:
            return "countdown";
        case RunState::InProgress:
            return "in_progress";
        case RunState::Completed:
            return "completed";
        case RunState::Failed:
            return "failed";
        case RunState::Abandoned:
            return "abandoned";
        default:
            return "stale";
    }
}

std::string BuildActiveRunRosterJson(DungeonRun const& run)
{
    std::vector<uint32> accountIds;
    std::vector<uint32> characterGuids;
    std::vector<std::string> roles;
    std::vector<uint32> classes;

    for (DungeonRunMemberSnapshot const& member : GetRunRosterForPersistence(run))
    {
        accountIds.push_back(member.AccountId);
        characterGuids.push_back(member.CharacterGuid);
        roles.push_back(member.Role.empty() ? "unknown" : member.Role);
        classes.push_back(uint32(member.Class));
    }

    return "{\\\"accounts\\\":" + JsonNumberArray(accountIds) +
        ",\\\"characters\\\":" + JsonNumberArray(characterGuids) +
        ",\\\"roles\\\":" + JsonStringArray(roles) +
        ",\\\"classes\\\":" + JsonNumberArray(classes) + "}";
}

std::string BuildActiveRunCheckpointJson(DungeonRun const& run, DungeonInfo const& info, uint32 now)
{
    uint32 const elapsed = run.StartTime && now > run.StartTime ? now - run.StartTime : 0;
    return "{\\\"elapsed_seconds\\\":" + std::to_string(elapsed) +
        ",\\\"time_limit_seconds\\\":" + std::to_string(GetRunOneStarSeconds(run, info)) +
        ",\\\"creature_kills\\\":" + std::to_string(run.CreatureKills) +
        ",\\\"creature_kill_target\\\":" + std::to_string(GetRunCreatureKillTarget(run)) +
        ",\\\"completion_percent\\\":" + std::to_string(GetRunCompletionPercent(run)) +
        ",\\\"bosses_killed\\\":" + std::to_string(run.KilledBosses.size()) +
        ",\\\"bosses_required\\\":" + std::to_string(run.RequiredBosses.size()) +
        ",\\\"deaths\\\":" + std::to_string(run.Deaths) +
        ",\\\"capstone_tier\\\":" + std::to_string(run.CapstoneTier) +
        ",\\\"is_valid\\\":" + std::to_string(GetCompletedRunInvalidReason(run).empty() ? 1 : 0) +
        ",\\\"invalid_reason\\\":\\\"" + EscapeAddonField(GetCompletedRunInvalidReason(run)) + "\\\"}";
}

void CheckpointActiveRun(DungeonRun& run, DungeonInfo const& info, bool force = false)
{
    if (!CharacterTableExists("dl_active_runs") || !run.CharacterRunId || !run.StartTime)
        return;

    uint32 const now = GameTime::GetGameTime();
    if (!force && run.LastActiveCheckpointTime && now < run.LastActiveCheckpointTime + ActiveRunCheckpointSeconds)
        return;

    run.LastActiveCheckpointTime = now;
    std::string state = GetActiveRunStateDbName(run.State);
    std::string mode = info.Mode;
    std::string rosterJson = BuildActiveRunRosterJson(run);
    std::string checkpointJson = BuildActiveRunCheckpointJson(run, info, now);
    std::string invalidReason = GetCompletedRunInvalidReason(run);
    CharacterDatabase.EscapeString(state);
    CharacterDatabase.EscapeString(mode);
    CharacterDatabase.EscapeString(rosterJson);
    CharacterDatabase.EscapeString(checkpointJson);
    CharacterDatabase.EscapeString(invalidReason);

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_active_runs "
        "(run_id, season_id, league_id, dungeon_id, map_id, instance_id, mode, state, capstone_tier, capstone_item_entry, capstone_owner_guid, "
        "started_at, last_heartbeat_at, last_checkpoint_at, creature_kills, creature_kill_target, completion_percent, bosses_killed, bosses_required, "
        "deaths, is_valid, invalid_reason, roster_json, checkpoint_json) "
        "VALUES ({}, {}, {}, {}, {}, {}, '{}', '{}', {}, {}, {}, FROM_UNIXTIME({}), NOW(), NOW(), {}, {}, {}, {}, {}, {}, {}, '{}', '{}', '{}') "
        "ON DUPLICATE KEY UPDATE state = VALUES(state), last_heartbeat_at = NOW(), last_checkpoint_at = NOW(), capstone_tier = VALUES(capstone_tier), "
        "capstone_item_entry = VALUES(capstone_item_entry), capstone_owner_guid = VALUES(capstone_owner_guid), creature_kills = VALUES(creature_kills), "
        "creature_kill_target = VALUES(creature_kill_target), completion_percent = VALUES(completion_percent), bosses_killed = VALUES(bosses_killed), "
        "bosses_required = VALUES(bosses_required), deaths = VALUES(deaths), is_valid = VALUES(is_valid), invalid_reason = VALUES(invalid_reason), "
        "roster_json = VALUES(roster_json), checkpoint_json = VALUES(checkpoint_json)",
        run.CharacterRunId, info.SeasonId, info.LeagueId, info.DungeonId, run.MapId, run.InstanceId, mode, state, run.CapstoneTier, run.CapstoneItemEntry,
        run.CapstoneOwnerGuid, run.StartTime, run.CreatureKills, GetRunCreatureKillTarget(run), GetRunCompletionPercent(run), uint32(run.KilledBosses.size()),
        uint32(run.RequiredBosses.size()), run.Deaths, GetCompletedRunInvalidReason(run).empty() ? 1 : 0, invalidReason, rosterJson, checkpointJson);
}

void CloseActiveRun(DungeonRun const& run, char const* state)
{
    if (!CharacterTableExists("dl_active_runs") || !run.CharacterRunId)
        return;

    std::string dbState = state ? state : "stale";
    CharacterDatabase.EscapeString(dbState);
    CharacterDatabase.DirectPExecute(
        "UPDATE dl_active_runs SET state = '{}', last_heartbeat_at = NOW(), last_checkpoint_at = NOW() WHERE run_id = {}",
        dbState, run.CharacterRunId);
}

void ReconcileCrashedActiveRuns()
{
    if (!CharacterTableExists("dl_active_runs"))
        return;

    char const* stalePredicate = "state IN ('countdown','in_progress') AND last_heartbeat_at < DATE_SUB(NOW(), INTERVAL 15 SECOND)";
    if (CharacterTableExists("dl_runs"))
    {
        CharacterDatabase.DirectPExecute(
            "INSERT INTO dl_runs "
            "(run_id, legacy_run_id, season_id, league_id, dungeon_id, map_id, instance_id, mode, capstone_tier, capstone_item_entry, health_multiplier, damage_multiplier, "
            "state, started_at, completed_at, duration_seconds, time_limit_seconds, deaths, creature_kills, creature_kill_target, completion_percent, bosses_killed, "
            "bosses_required, stars, score, is_valid, invalid_reason, affixes) "
            "SELECT run_id, NULL, season_id, league_id, dungeon_id, map_id, instance_id, mode, capstone_tier, capstone_item_entry, 1.000, 1.000, "
            "'crashed', started_at, last_checkpoint_at, GREATEST(0, TIMESTAMPDIFF(SECOND, started_at, last_checkpoint_at)), 0, deaths, creature_kills, creature_kill_target, "
            "completion_percent, bosses_killed, bosses_required, 0, 0, 0, 'server_crash', NULL "
            "FROM dl_active_runs WHERE {} "
            "ON DUPLICATE KEY UPDATE state = 'crashed', completed_at = VALUES(completed_at), duration_seconds = VALUES(duration_seconds), "
            "deaths = VALUES(deaths), creature_kills = VALUES(creature_kills), creature_kill_target = VALUES(creature_kill_target), "
            "completion_percent = VALUES(completion_percent), bosses_killed = VALUES(bosses_killed), bosses_required = VALUES(bosses_required), "
            "is_valid = 0, invalid_reason = 'server_crash'",
            stalePredicate);
    }

    if (CharacterTableExists("dl_run_events"))
    {
        CharacterDatabase.DirectPExecute(
            "INSERT INTO dl_run_events "
            "(run_id, event_type, account_id, character_guid, map_id, instance_id, payload) "
            "SELECT run_id, 'run_crashed', NULL, NULL, map_id, instance_id, "
            "CONCAT('{{\"state\":\"', state, '\",\"capstone_tier\":', capstone_tier, ',\"completion_percent\":', completion_percent, "
            "',\"deaths\":', deaths, ',\"last_heartbeat_at\":\"', DATE_FORMAT(last_heartbeat_at, '%Y-%m-%d %H:%i:%s'), '\"}}') "
            "FROM dl_active_runs WHERE {}",
            stalePredicate);
    }

    CharacterDatabase.DirectPExecute(
        "UPDATE dl_active_runs SET state = 'crashed', last_checkpoint_at = NOW() "
        "WHERE {}",
        stalePredicate);
}

std::string GetLeagueName(uint32 seasonId, uint32 leagueId)
{
    if (QueryResult result = WorldDatabase.PQuery(
        "SELECT name FROM dl_leagues WHERE season_id = {} AND league_id = {} LIMIT 1",
        seasonId, leagueId))
        return result->Fetch()[0].GetString();

    return "League " + std::to_string(leagueId);
}

void EnsureAccountSeasonProgress(uint32 accountId, uint32 seasonId)
{
    CharacterDatabase.DirectPExecute(
        "INSERT IGNORE INTO dl_account_season_progress "
        "(account_id, season_id, current_league_id, highest_league_id, last_progress_at) "
        "VALUES ({}, {}, 1, 1, NOW())",
        accountId, seasonId);

    CharacterDatabase.DirectPExecute(
        "INSERT IGNORE INTO dl_account_league_progress "
        "(account_id, season_id, league_id, unlocked_at) VALUES ({}, {}, 1, NOW())",
        accountId, seasonId);
}

AccountSeasonProgress GetAccountSeasonProgress(uint32 accountId, uint32 seasonId)
{
    EnsureAccountSeasonProgress(accountId, seasonId);

    AccountSeasonProgress progress;
    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT current_league_id, highest_league_id, rating, best_score "
        "FROM dl_account_season_progress WHERE account_id = {} AND season_id = {} LIMIT 1",
        accountId, seasonId))
    {
        Field* fields = result->Fetch();
        progress.CurrentLeagueId = std::max<uint32>(1, fields[0].GetUInt32());
        progress.HighestLeagueId = std::max<uint32>(progress.CurrentLeagueId, fields[1].GetUInt32());
        progress.Rating = fields[2].GetUInt32();
        progress.BestScore = fields[3].GetUInt32();
    }

    return progress;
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

    AccountSeasonProgress const progress = GetAccountSeasonProgress(accountId, seasonId);
    return progress.Rating;
}

bool GetNextLeagueUnlockRule(uint32 seasonId, uint32 fromLeagueId, LeagueUnlockRule& rule)
{
    if (!WorldTableExists("dl_league_unlock_rules"))
        return false;

    QueryResult result = WorldDatabase.PQuery(
        "SELECT from_league_id, to_league_id, required_core_clears, required_rating, "
        "COALESCE(required_capstone_dungeon_id, 0), required_capstone_tier, require_timed_clear, COALESCE(max_deaths, 4294967295) "
        "FROM dl_league_unlock_rules "
        "WHERE season_id = {} AND from_league_id = {} AND enabled = 1 "
        "ORDER BY to_league_id LIMIT 1",
        seasonId, fromLeagueId);

    if (!result)
        return false;

    Field* fields = result->Fetch();
    rule.FromLeagueId = fields[0].GetUInt32();
    rule.ToLeagueId = fields[1].GetUInt32();
    rule.RequiredCoreClears = fields[2].GetUInt32();
    rule.RequiredRating = fields[3].GetUInt32();
    rule.RequiredCapstoneDungeonId = fields[4].GetUInt32();
    rule.RequiredCapstoneTier = fields[5].GetUInt32();
    rule.RequireTimedClear = fields[6].GetBool();
    rule.MaxDeaths = fields[7].GetUInt32();
    rule.HasMaxDeaths = rule.MaxDeaths != 4294967295U;
    return rule.ToLeagueId > rule.FromLeagueId;
}

bool HasCapstoneUnlockForRule(uint32 accountId, uint32 seasonId, LeagueUnlockRule const& rule)
{
    if (!rule.RequiredCapstoneDungeonId || !rule.RequiredCapstoneTier)
        return true;

    std::ostringstream query;
    query << "SELECT 1 FROM dl_capstone_unlocks "
          << "WHERE account_id = " << accountId
          << " AND season_id = " << seasonId
          << " AND league_id = " << rule.FromLeagueId
          << " AND capstone_dungeon_id = " << rule.RequiredCapstoneDungeonId
          << " AND capstone_tier >= " << rule.RequiredCapstoneTier;

    if (rule.RequireTimedClear)
        query << " AND timed = 1";
    if (rule.HasMaxDeaths)
        query << " AND deaths <= " << rule.MaxDeaths;

    query << " LIMIT 1";
    return bool(CharacterDatabase.Query(query.str().c_str()));
}

bool HasAccountCapstoneTierClear(uint32 accountId, uint32 seasonId, uint32 leagueId, uint32 dungeonId, uint32 tier)
{
    if (!tier)
        return true;

    return bool(CharacterDatabase.PQuery(
        "SELECT 1 FROM dl_capstone_unlocks "
        "WHERE account_id = {} AND season_id = {} AND league_id = {} AND capstone_dungeon_id = {} AND capstone_tier >= {} LIMIT 1",
        accountId, seasonId, leagueId, dungeonId, tier));
}

bool IsLeagueUnlockRuleSatisfied(uint32 accountId, uint32 seasonId, LeagueUnlockRule const& rule)
{
    if (GetAccountLeagueCoreClears(accountId, seasonId, rule.FromLeagueId) < rule.RequiredCoreClears)
        return false;

    if (GetAccountLeagueRating(accountId, seasonId, rule.FromLeagueId) < rule.RequiredRating)
        return false;

    return HasCapstoneUnlockForRule(accountId, seasonId, rule);
}

void EvaluateLeagueUnlocks(Player* player, uint32 seasonId)
{
    if (!player)
        return;

    uint32 const accountId = player->GetSession()->GetAccountId();

    for (uint8 step = 0; step < 4; ++step)
    {
        AccountSeasonProgress const progress = GetAccountSeasonProgress(accountId, seasonId);
        LeagueUnlockRule rule;
        if (!GetNextLeagueUnlockRule(seasonId, progress.CurrentLeagueId, rule))
            return;

        if (!IsLeagueUnlockRuleSatisfied(accountId, seasonId, rule))
            return;

        CharacterDatabase.DirectPExecute(
            "UPDATE dl_account_season_progress "
            "SET current_league_id = GREATEST(current_league_id, {}), highest_league_id = GREATEST(highest_league_id, {}), last_progress_at = NOW() "
            "WHERE account_id = {} AND season_id = {}",
            rule.ToLeagueId, rule.ToLeagueId, accountId, seasonId);
        CharacterDatabase.DirectPExecute(
            "INSERT INTO dl_account_league_progress (account_id, season_id, league_id, unlocked_at) "
            "VALUES ({}, {}, {}, NOW()) "
            "ON DUPLICATE KEY UPDATE unlocked_at = COALESCE(unlocked_at, VALUES(unlocked_at))",
            accountId, seasonId, rule.ToLeagueId);
        CharacterDatabase.DirectPExecute(
            "UPDATE dl_capstone_unlocks SET unlocked_league_id = {} "
            "WHERE account_id = {} AND season_id = {} AND league_id = {} AND capstone_dungeon_id = {} AND capstone_tier >= {}",
            rule.ToLeagueId, accountId, seasonId, rule.FromLeagueId, rule.RequiredCapstoneDungeonId, rule.RequiredCapstoneTier);

        player->GetSession()->SendNotification("League unlocked: %s.", GetLeagueName(seasonId, rule.ToLeagueId).c_str());
    }
}

void UpdateAccountProgressForRunMember(DungeonRunMemberSnapshot const& member, Player* onlinePlayer, DungeonRun const& run, DungeonInfo const& info,
    uint64 characterRunId, RunState persistedState, uint32 score, uint32 rating, uint32 duration, uint8 stars)
{
    if (!member.AccountId || !member.CharacterGuid)
        return;

    uint32 const accountId = member.AccountId;
    uint32 const guid = member.CharacterGuid;
    EnsureAccountSeasonProgress(accountId, info.SeasonId);
    AccountSeasonProgress const progress = GetAccountSeasonProgress(accountId, info.SeasonId);
    uint32 const progressLeagueId = std::max<uint32>(1, progress.CurrentLeagueId);

    if (persistedState == RunState::Failed || persistedState == RunState::Abandoned)
    {
        char const* counter = persistedState == RunState::Failed ? "failed_runs" : "abandoned_runs";
        CharacterDatabase.DirectPExecute(
            "UPDATE dl_account_season_progress SET {} = {} + 1, last_run_at = FROM_UNIXTIME({}) "
            "WHERE account_id = {} AND season_id = {}",
            counter, counter, run.EndTime, accountId, info.SeasonId);
        CharacterDatabase.DirectPExecute(
            "INSERT INTO dl_account_league_progress (account_id, season_id, league_id, {}, last_run_at) "
            "VALUES ({}, {}, {}, 1, FROM_UNIXTIME({})) "
            "ON DUPLICATE KEY UPDATE {} = {} + 1, last_run_at = VALUES(last_run_at)",
            counter, accountId, info.SeasonId, progressLeagueId, run.EndTime, counter, counter);
        return;
    }

    if (persistedState != RunState::Completed)
        return;

    bool const capstoneClear = run.CapstoneTier != 0;
    CharacterDatabase.DirectPExecute(
        "UPDATE dl_account_season_progress "
        "SET rating = GREATEST(rating, {}), best_score = GREATEST(best_score, {}), "
        "core_clears = core_clears + {}, capstone_clears = capstone_clears + {}, highest_capstone_tier = GREATEST(highest_capstone_tier, {}), "
        "last_run_at = FROM_UNIXTIME({}), last_progress_at = FROM_UNIXTIME({}) "
        "WHERE account_id = {} AND season_id = {}",
        rating, score, capstoneClear ? 0 : 1, capstoneClear ? 1 : 0, run.CapstoneTier,
        run.EndTime, run.EndTime, accountId, info.SeasonId);

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_account_league_progress "
        "(account_id, season_id, league_id, core_clears, capstone_clears, highest_capstone_tier, rating, best_score, runs_completed, unlocked_at, last_run_at) "
        "VALUES ({}, {}, {}, {}, {}, {}, {}, {}, 1, NOW(), FROM_UNIXTIME({})) "
        "ON DUPLICATE KEY UPDATE core_clears = core_clears + VALUES(core_clears), capstone_clears = capstone_clears + VALUES(capstone_clears), "
        "highest_capstone_tier = GREATEST(highest_capstone_tier, VALUES(highest_capstone_tier)), rating = GREATEST(rating, VALUES(rating)), "
        "best_score = GREATEST(best_score, VALUES(best_score)), runs_completed = runs_completed + 1, unlocked_at = COALESCE(unlocked_at, VALUES(unlocked_at)), "
        "last_run_at = VALUES(last_run_at)",
        accountId, info.SeasonId, progressLeagueId, capstoneClear ? 0 : 1, capstoneClear ? 1 : 0, run.CapstoneTier, rating, score, run.EndTime);

    if (capstoneClear)
    {
        CharacterDatabase.DirectPExecute(
            "INSERT INTO dl_capstone_unlocks "
            "(account_id, character_guid, season_id, league_id, capstone_dungeon_id, capstone_tier, source_run_id, clear_time_seconds, deaths, stars, score, timed, completed_at) "
            "VALUES ({}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, FROM_UNIXTIME({})) "
            "ON DUPLICATE KEY UPDATE character_guid = VALUES(character_guid), source_run_id = VALUES(source_run_id), clear_time_seconds = LEAST(clear_time_seconds, VALUES(clear_time_seconds)), "
            "deaths = LEAST(deaths, VALUES(deaths)), stars = GREATEST(stars, VALUES(stars)), score = GREATEST(score, VALUES(score)), timed = GREATEST(timed, VALUES(timed)), completed_at = LEAST(completed_at, VALUES(completed_at))",
            accountId, guid, info.SeasonId, progressLeagueId, info.DungeonId, run.CapstoneTier, characterRunId, duration, run.Deaths, uint32(stars), score, stars ? 1 : 0, run.EndTime);
    }

    if (onlinePlayer)
        EvaluateLeagueUnlocks(onlinePlayer, info.SeasonId);
}

void UpdateAccountProgressForRun(Player* player, DungeonRun const& run, DungeonInfo const& info, uint64 characterRunId, RunState persistedState, uint32 score, uint32 rating, uint32 duration, uint8 stars)
{
    if (!player)
        return;

    DungeonRunMemberSnapshot member;
    member.CharacterGuid = player->GetGUID().GetCounter();
    member.AccountId = player->GetSession()->GetAccountId();
    member.Class = player->GetClass();
    member.Name = player->GetName();
    member.Role = GetPlayerRole(run, member.CharacterGuid);
    member.GroupGuid = GetPlayerGroupGuid(player);
    member.JoinedAt = run.StartTime ? run.StartTime : run.EndTime;
    UpdateAccountProgressForRunMember(member, player, run, info, characterRunId, persistedState, score, rating, duration, stars);
}

struct CapstonePersistenceColumns
{
    bool Checked = false;
    bool WorldColumnsReady = false;
    bool CharacterColumnsReady = false;
    std::string WorldHealthMultiplierColumn;
    std::string WorldDamageMultiplierColumn;
    std::string CharacterHealthMultiplierColumn;
    std::string CharacterDamageMultiplierColumn;
};

CapstonePersistenceColumns PersistenceColumns;

void EnsureCapstonePersistenceColumns()
{
    if (PersistenceColumns.Checked)
        return;

    PersistenceColumns.Checked = true;
    PersistenceColumns.WorldHealthMultiplierColumn = FirstExistingWorldColumn("custom_dungeon_runs", { "capstone_health_multiplier", "health_multiplier", "hp_multiplier" });
    PersistenceColumns.WorldDamageMultiplierColumn = FirstExistingWorldColumn("custom_dungeon_runs", { "capstone_damage_multiplier", "damage_multiplier" });
    PersistenceColumns.WorldColumnsReady =
        WorldColumnExists("custom_dungeon_runs", "capstone_tier") &&
        WorldColumnExists("custom_dungeon_runs", "capstone_item_entry") &&
        !PersistenceColumns.WorldHealthMultiplierColumn.empty() &&
        !PersistenceColumns.WorldDamageMultiplierColumn.empty();

    PersistenceColumns.CharacterHealthMultiplierColumn = FirstExistingCharacterColumn("dl_runs", { "capstone_health_multiplier", "health_multiplier", "hp_multiplier" });
    PersistenceColumns.CharacterDamageMultiplierColumn = FirstExistingCharacterColumn("dl_runs", { "capstone_damage_multiplier", "damage_multiplier" });
    PersistenceColumns.CharacterColumnsReady =
        CharacterColumnExists("dl_runs", "capstone_tier") &&
        CharacterColumnExists("dl_runs", "capstone_item_entry") &&
        !PersistenceColumns.CharacterHealthMultiplierColumn.empty() &&
        !PersistenceColumns.CharacterDamageMultiplierColumn.empty();
}

void PersistLeaderboardEntry(DungeonRun const& run, DungeonInfo const& info, uint64 characterRunId, RunState persistedState,
    std::string invalidReason, uint32 score, uint32 duration, uint8 stars, uint32 startedAt, uint32 completedAt, uint32 isValid)
{
    std::vector<uint32> accountIds;
    std::vector<uint32> characterGuids;
    std::vector<std::string> names;
    std::vector<std::string> roles;
    std::vector<uint32> classes;
    std::vector<uint32> specs;
    RoleCounts roleCounts;

    std::vector<DungeonRunMemberSnapshot> const roster = GetRunRosterForPersistence(run);
    for (DungeonRunMemberSnapshot const& member : roster)
    {
        std::string role = member.Role.empty() ? "unknown" : member.Role;
        if (role == "tank")
            ++roleCounts.Tanks;
        else if (role == "healer")
            ++roleCounts.Healers;
        else if (role == "damage")
            ++roleCounts.Damage;
        else
            ++roleCounts.Unknown;

        accountIds.push_back(member.AccountId);
        characterGuids.push_back(member.CharacterGuid);
        names.push_back(member.Name.empty() ? "Unknown" : member.Name);
        roles.push_back(role);
        classes.push_back(uint32(member.Class));
        specs.push_back(0);
    }

    if (names.empty())
    {
        TC_LOG_WARN("server.loading", "Skipping leaderboard entry for dungeon run {} because no roster snapshot was available.", characterRunId);
        return;
    }

    std::ostringstream composition;
    composition << "Tank " << roleCounts.Tanks << "/" << RequiredTanks
                << ", Healer " << roleCounts.Healers << "/" << RequiredHealers
                << ", DPS " << roleCounts.Damage << "/" << RequiredDamage;
    if (roleCounts.Unknown)
        composition << ", Unassigned " << roleCounts.Unknown;

    std::string mode = info.Mode;
    CharacterDatabase.EscapeString(mode);
    CharacterDatabase.EscapeString(invalidReason);
    std::string partyComposition = composition.str();
    CharacterDatabase.EscapeString(partyComposition);
    std::string partyDisplay = JoinDisplayNames(names);
    CharacterDatabase.EscapeString(partyDisplay);
    std::string partyAccounts = JsonNumberArray(accountIds);
    CharacterDatabase.EscapeString(partyAccounts);
    std::string partyCharacters = JsonNumberArray(characterGuids);
    CharacterDatabase.EscapeString(partyCharacters);
    std::string partyNames = JsonStringArray(names);
    CharacterDatabase.EscapeString(partyNames);
    std::string partyRoles = JsonStringArray(roles);
    CharacterDatabase.EscapeString(partyRoles);
    std::string partyClasses = JsonNumberArray(classes);
    CharacterDatabase.EscapeString(partyClasses);
    std::string partySpecs = JsonNumberArray(specs);
    CharacterDatabase.EscapeString(partySpecs);
    std::string affixesJson = GetActiveAffixJson(run);
    CharacterDatabase.EscapeString(affixesJson);

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_leaderboard_entries "
        "(run_id, season_id, league_id, dungeon_id, map_id, instance_id, mode, state, score, duration_seconds, time_limit_seconds, deaths, "
        "creature_kills, creature_kill_target, completion_percent, bosses_killed, bosses_required, stars, capstone_tier, capstone_item_entry, affixes, "
        "party_size, party_composition, party_display, party_accounts_json, party_characters_json, party_names_json, party_roles_json, party_classes_json, "
        "party_specs_json, is_valid, invalid_reason, started_at, completed_at) "
        "VALUES ({}, {}, {}, {}, {}, {}, '{}', '{}', {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, '{}', {}, '{}', '{}', '{}', '{}', '{}', '{}', '{}', '{}', {}, '{}', FROM_UNIXTIME({}), FROM_UNIXTIME({})) "
        "ON DUPLICATE KEY UPDATE season_id = VALUES(season_id), league_id = VALUES(league_id), dungeon_id = VALUES(dungeon_id), map_id = VALUES(map_id), "
        "instance_id = VALUES(instance_id), mode = VALUES(mode), state = VALUES(state), score = VALUES(score), duration_seconds = VALUES(duration_seconds), "
        "time_limit_seconds = VALUES(time_limit_seconds), deaths = VALUES(deaths), creature_kills = VALUES(creature_kills), creature_kill_target = VALUES(creature_kill_target), "
        "completion_percent = VALUES(completion_percent), bosses_killed = VALUES(bosses_killed), bosses_required = VALUES(bosses_required), stars = VALUES(stars), "
        "capstone_tier = VALUES(capstone_tier), capstone_item_entry = VALUES(capstone_item_entry), affixes = VALUES(affixes), party_size = VALUES(party_size), party_composition = VALUES(party_composition), "
        "party_display = VALUES(party_display), party_accounts_json = VALUES(party_accounts_json), party_characters_json = VALUES(party_characters_json), "
        "party_names_json = VALUES(party_names_json), party_roles_json = VALUES(party_roles_json), party_classes_json = VALUES(party_classes_json), "
        "party_specs_json = VALUES(party_specs_json), is_valid = VALUES(is_valid), invalid_reason = VALUES(invalid_reason), started_at = VALUES(started_at), "
        "completed_at = VALUES(completed_at)",
        characterRunId, info.SeasonId, info.LeagueId, info.DungeonId, run.MapId, run.InstanceId, mode, GetRunStateDbName(persistedState),
        score, duration, GetRunOneStarSeconds(run, info), run.Deaths, run.CreatureKills, GetRunCreatureKillTarget(run), GetRunCompletionPercent(run),
        uint32(run.KilledBosses.size()), uint32(run.RequiredBosses.size()), uint32(stars), run.CapstoneTier, run.CapstoneItemEntry, affixesJson, uint32(characterGuids.size()),
        partyComposition, partyDisplay, partyAccounts, partyCharacters, partyNames, partyRoles, partyClasses, partySpecs, isValid, invalidReason, startedAt, completedAt);
}

void PersistRun(DungeonRun const& run, DungeonInfo const& info, RunState persistedState, std::string invalidReason = "")
{
    bool const completed = persistedState == RunState::Completed;
    if (completed && invalidReason.empty())
        invalidReason = GetCompletedRunInvalidReason(run);

    std::string participants = JoinGuids(run.Participants);
    WorldDatabase.EscapeString(participants);
    std::string dungeonName = info.Name;
    WorldDatabase.EscapeString(dungeonName);
    std::string mode = info.Mode;
    WorldDatabase.EscapeString(mode);
    std::string worldInvalidReason = invalidReason;
    WorldDatabase.EscapeString(worldInvalidReason);
    std::string characterInvalidReason = invalidReason;
    CharacterDatabase.EscapeString(characterInvalidReason);
    std::string affixesJson = GetActiveAffixJson(run);
    std::string worldAffixesJson = affixesJson;
    std::string characterAffixesJson = affixesJson;
    WorldDatabase.EscapeString(worldAffixesJson);
    CharacterDatabase.EscapeString(characterAffixesJson);
    char const* dbState = GetRunStateDbName(persistedState);
    uint32 const startedAt = run.StartTime ? run.StartTime : run.EndTime;
    uint32 const completedAt = run.EndTime ? run.EndTime : startedAt;
    uint32 const duration = completedAt > startedAt ? completedAt - startedAt : 0;
    uint32 const score = completed ? run.FinalScore : 0;
    uint32 const rating = completed ? CalculateRating(run, info) : 0;
    uint8 const stars = completed ? run.Stars : 0;
    uint32 const isValid = completed && invalidReason.empty() ? 1 : 0;
    uint32 const completedMember = completed ? 1 : 0;
    std::string eventType = std::string("run_") + dbState;
    CharacterDatabase.EscapeString(eventType);

    WorldDatabase.DirectPExecute(
        "INSERT INTO custom_dungeon_runs "
        "(season_id, league_id, dungeon_id, mode, state, capstone_tier, capstone_item_entry, health_multiplier, damage_multiplier, map_id, instance_id, dungeon_name, "
        "started_at, completed_at, duration_seconds, time_limit_seconds, deaths, creature_kills, creature_kill_target, completion_percent, bosses_killed, "
        "bosses_required, stars, score, is_valid, invalid_reason, affixes, participants) "
        "VALUES ({}, {}, {}, '{}', '{}', {}, {}, {}, {}, {}, {}, '{}', FROM_UNIXTIME({}), FROM_UNIXTIME({}), {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, '{}', '{}', '{}')",
        info.SeasonId, info.LeagueId, info.DungeonId, mode, dbState, run.CapstoneTier, run.CapstoneItemEntry, run.CapstoneHealthMultiplier, run.CapstoneDamageMultiplier,
        run.MapId, run.InstanceId, dungeonName, startedAt, completedAt, duration, GetRunOneStarSeconds(run, info), run.Deaths,
        run.CreatureKills, GetRunCreatureKillTarget(run), GetRunCompletionPercent(run), uint32(run.KilledBosses.size()), uint32(run.RequiredBosses.size()),
        uint32(stars), score, isValid, worldInvalidReason, worldAffixesJson, participants);

    uint64 const characterRunId = run.CharacterRunId ? run.CharacterRunId : GenerateRunId(run);

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_runs "
        "(run_id, legacy_run_id, season_id, league_id, dungeon_id, map_id, instance_id, mode, capstone_tier, capstone_item_entry, health_multiplier, damage_multiplier, "
        "state, started_at, completed_at, duration_seconds, time_limit_seconds, deaths, creature_kills, creature_kill_target, completion_percent, bosses_killed, "
        "bosses_required, stars, score, is_valid, invalid_reason, affixes) "
        "VALUES ({}, NULL, {}, {}, {}, {}, {}, '{}', {}, {}, {}, {}, '{}', FROM_UNIXTIME({}), FROM_UNIXTIME({}), {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, '{}', '{}') "
        "ON DUPLICATE KEY UPDATE state = VALUES(state), completed_at = VALUES(completed_at), duration_seconds = VALUES(duration_seconds), deaths = VALUES(deaths), "
        "creature_kills = VALUES(creature_kills), creature_kill_target = VALUES(creature_kill_target), completion_percent = VALUES(completion_percent), "
        "bosses_killed = VALUES(bosses_killed), bosses_required = VALUES(bosses_required), stars = VALUES(stars), score = VALUES(score), is_valid = VALUES(is_valid), "
        "invalid_reason = VALUES(invalid_reason), affixes = VALUES(affixes)",
        characterRunId, info.SeasonId, info.LeagueId, info.DungeonId, run.MapId, run.InstanceId, mode, run.CapstoneTier, run.CapstoneItemEntry,
        run.CapstoneHealthMultiplier, run.CapstoneDamageMultiplier, dbState, startedAt, completedAt, duration, GetRunOneStarSeconds(run, info),
        run.Deaths, run.CreatureKills, GetRunCreatureKillTarget(run), GetRunCompletionPercent(run), uint32(run.KilledBosses.size()),
        uint32(run.RequiredBosses.size()), uint32(stars), score, isValid, characterInvalidReason, characterAffixesJson);

    std::string payload = "{\\\"state\\\":\\\"" + std::string(dbState) +
        "\\\",\\\"score\\\":" + std::to_string(score) +
        ",\\\"duration_seconds\\\":" + std::to_string(duration) +
        ",\\\"stars\\\":" + std::to_string(stars) +
        ",\\\"creature_kills\\\":" + std::to_string(run.CreatureKills) +
        ",\\\"creature_kill_target\\\":" + std::to_string(GetRunCreatureKillTarget(run)) +
        ",\\\"completion_percent\\\":" + std::to_string(GetRunCompletionPercent(run)) +
        ",\\\"capstone_tier\\\":" + std::to_string(run.CapstoneTier) +
        ",\\\"capstone_item_entry\\\":" + std::to_string(run.CapstoneItemEntry) +
        ",\\\"affixes\\\":" + GetActiveAffixJson(run) +
        ",\\\"invalid_reason\\\":\\\"" + invalidReason +
        "\\\"" +
        ",\\\"deaths\\\":" + std::to_string(run.Deaths) + "}";
    CharacterDatabase.EscapeString(payload);

    std::vector<DungeonRunMemberSnapshot> const roster = GetRunRosterForPersistence(run);
    for (DungeonRunMemberSnapshot const& member : roster)
    {
        uint32 const guid = member.CharacterGuid;
        uint32 const accountId = member.AccountId;
        std::string const role = member.Role.empty() ? "unknown" : member.Role;
        Player* onlinePlayer = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(guid));

        CharacterDatabase.DirectPExecute(
            "INSERT INTO dl_run_members "
            "(run_id, character_guid, account_id, class, role, joined_at, completed, rewarded) "
            "VALUES ({}, {}, {}, {}, '{}', FROM_UNIXTIME({}), {}, 0) "
            "ON DUPLICATE KEY UPDATE completed = VALUES(completed), account_id = VALUES(account_id), class = VALUES(class), role = VALUES(role)",
            characterRunId, guid, accountId, uint32(member.Class), role, member.JoinedAt ? member.JoinedAt : (run.StartTime ? run.StartTime : run.EndTime), completedMember);

        if (CharacterColumnExists("dl_run_members", "damage_done") &&
            CharacterColumnExists("dl_run_members", "healing_done") &&
            CharacterColumnExists("dl_run_members", "damage_taken"))
        {
            CharacterDatabase.DirectPExecute(
                "UPDATE dl_run_members SET damage_done = {}, healing_done = {}, damage_taken = {} WHERE run_id = {} AND character_guid = {}",
                GetRunStat(run.DamageDone, guid), GetRunStat(run.HealingDone, guid), GetRunStat(run.DamageTaken, guid), characterRunId, guid);
        }

        if (!member.LoadoutHash.empty() && CharacterTableExists("dl_run_member_loadouts"))
        {
            std::string specKey = member.SpecKey;
            std::string gearHash = member.GearHash;
            std::string talentHash = member.TalentHash;
            std::string glyphHash = member.GlyphHash;
            std::string loadoutHash = member.LoadoutHash;
            CharacterDatabase.EscapeString(specKey);
            CharacterDatabase.EscapeString(gearHash);
            CharacterDatabase.EscapeString(talentHash);
            CharacterDatabase.EscapeString(glyphHash);
            CharacterDatabase.EscapeString(loadoutHash);
            CharacterDatabase.DirectPExecute(
                "INSERT INTO dl_run_member_loadouts "
                "(run_id, character_guid, account_id, loadout_id, snapshot_id, role, spec_key, gear_hash, talent_hash, glyph_hash, snapshot_hash, locked_at) "
                "VALUES ({}, {}, {}, {}, {}, '{}', '{}', '{}', '{}', '{}', '{}', FROM_UNIXTIME({})) "
                "ON DUPLICATE KEY UPDATE loadout_id = VALUES(loadout_id), snapshot_id = VALUES(snapshot_id), role = VALUES(role), "
                "spec_key = VALUES(spec_key), gear_hash = VALUES(gear_hash), talent_hash = VALUES(talent_hash), glyph_hash = VALUES(glyph_hash), snapshot_hash = VALUES(snapshot_hash)",
                characterRunId, guid, accountId, member.LoadoutId ? std::to_string(member.LoadoutId) : "NULL",
                member.LoadoutSnapshotId ? std::to_string(member.LoadoutSnapshotId) : "NULL", role, specKey, gearHash, talentHash, glyphHash,
                loadoutHash, run.StartTime ? run.StartTime : run.EndTime);
        }

        CharacterDatabase.DirectPExecute(
            "INSERT INTO dl_run_events "
            "(run_id, event_type, account_id, character_guid, map_id, instance_id, payload) "
            "VALUES ({}, '{}', {}, {}, {}, {}, '{}')",
            characterRunId, eventType, accountId, guid, run.MapId, run.InstanceId, payload);

        if (!completed || isValid)
            UpdateAccountProgressForRunMember(member, onlinePlayer, run, info, characterRunId, persistedState, score, rating, duration, stars);

        if (!completed)
            continue;

        if (!isValid)
            continue;

        CharacterDatabase.DirectPExecute(
            "INSERT INTO dl_player_season_progress "
            "(season_id, character_guid, account_id, league_id, rating, best_score, runs_completed, last_run_at) "
            "VALUES ({}, {}, {}, {}, {}, {}, 1, FROM_UNIXTIME({})) "
            "ON DUPLICATE KEY UPDATE account_id = VALUES(account_id), league_id = VALUES(league_id), "
            "rating = GREATEST(rating, VALUES(rating)), best_score = GREATEST(best_score, VALUES(best_score)), "
            "runs_completed = runs_completed + 1, last_run_at = VALUES(last_run_at)",
            info.SeasonId, guid, accountId, info.LeagueId, rating, score, run.EndTime);
    }

    PersistLeaderboardEntry(run, info, characterRunId, persistedState, invalidReason, score, duration, stars, startedAt, completedAt, isValid);
}

DungeonRun& GetOrCreateRun(Map* map)
{
    std::pair<uint32, uint32> key(map->GetId(), map->GetInstanceId());
    DungeonRun& run = Runs[key];

    if (!run.MapId)
    {
        run.MapId = map->GetId();
        run.InstanceId = map->GetInstanceId();
    }

    if (!run.DungeonId)
    {
        if (DungeonInfo const* info = GetDungeonInfo(run.MapId))
        {
            run.SeasonId = info->SeasonId;
            run.DungeonId = info->DungeonId;
            run.Mode = info->Mode;
            run.RequiredBosses = RequiredBossesByDungeonId[run.DungeonId];
        }
    }

    return run;
}

DungeonRun* GetRunForPlayer(Player* player)
{
    Map* map = player->GetMap();
    if (!map || !GetDungeonInfo(map->GetId()) || !map->IsDungeon())
        return nullptr;

    auto itr = Runs.find({ map->GetId(), map->GetInstanceId() });
    return itr != Runs.end() ? &itr->second : nullptr;
}

DungeonRun* GetRunForMap(Map const* map)
{
    if (!map || !GetDungeonInfo(map->GetId()) || !map->IsDungeon())
        return nullptr;

    auto itr = Runs.find({ map->GetId(), map->GetInstanceId() });
    return itr != Runs.end() ? &itr->second : nullptr;
}

uint64 GetRunStat(std::map<ObjectGuid::LowType, uint64> const& stats, ObjectGuid::LowType guid)
{
    auto itr = stats.find(guid);
    return itr != stats.end() ? itr->second : 0;
}

Creature* GetController(DungeonRun const& run)
{
    Map* map = sMapMgr->FindMap(run.MapId, run.InstanceId);
    if (!map || run.ControllerGuid.IsEmpty())
        return nullptr;

    return map->GetCreature(run.ControllerGuid);
}

GameObject* GetBarrier(DungeonRun const& run)
{
    Map* map = sMapMgr->FindMap(run.MapId, run.InstanceId);
    if (!map || run.BarrierGuid.IsEmpty())
        return nullptr;

    return map->GetGameObject(run.BarrierGuid);
}

GameObject* GetRuntimeKeystone(DungeonRun const& run)
{
    Map* map = sMapMgr->FindMap(run.MapId, run.InstanceId);
    if (!map || run.KeystoneGuid.IsEmpty())
        return nullptr;

    return map->GetGameObject(run.KeystoneGuid);
}

GameObject* GetRewardChest(DungeonRun const& run)
{
    Map* map = sMapMgr->FindMap(run.MapId, run.InstanceId);
    if (!map || run.RewardChestGuid.IsEmpty())
        return nullptr;

    return map->GetGameObject(run.RewardChestGuid);
}

uint32 GetRewardCurrencyTier(DungeonRun const& run)
{
    return std::min<uint32>(10, std::max<uint32>(1, run.CapstoneTier ? run.CapstoneTier : 1));
}

uint32 GetCatalogQuantity(uint32 seasonId, char const* rewardKey, uint32 fallback)
{
    std::string escapedKey = rewardKey;
    WorldDatabase.EscapeString(escapedKey);

    if (QueryResult result = WorldDatabase.PQuery(
        "SELECT quantity FROM dl_reward_catalog WHERE season_id = {} AND reward_key = '{}' AND enabled = 1 LIMIT 1",
        seasonId, escapedKey))
        return result->Fetch()[0].GetUInt32();

    return fallback;
}

RewardCatalogEntry GetRewardCatalogEntry(uint32 seasonId, char const* rewardKey, uint32 fallbackQuantity)
{
    RewardCatalogEntry entry;
    entry.RewardKey = rewardKey;
    entry.Quantity = fallbackQuantity;

    std::string escapedKey = rewardKey;
    WorldDatabase.EscapeString(escapedKey);

    if (QueryResult result = WorldDatabase.PQuery(
        "SELECT reward_id, name, quantity, COALESCE(currency_key, '{}'), COALESCE(item_entry, 0) "
        "FROM dl_reward_catalog WHERE season_id = {} AND reward_key = '{}' AND enabled = 1 LIMIT 1",
        RewardCurrencyKey, seasonId, escapedKey))
    {
        Field* fields = result->Fetch();
        entry.RewardId = fields[0].GetUInt32();
        entry.Name = fields[1].GetString();
        entry.Quantity = fields[2].GetUInt32();
        entry.CurrencyKey = fields[3].GetString();
        entry.ItemEntry = fields[4].GetUInt32();
        entry.Found = true;

        if (entry.ItemEntry == 0)
            entry.ItemEntry = ItemCinderSigil;

        if (QueryResult itemResult = WorldDatabase.PQuery(
            "SELECT item_entry, quantity FROM dl_reward_catalog_items WHERE reward_id = {} ORDER BY reward_item_id LIMIT 1",
            entry.RewardId))
        {
            Field* itemFields = itemResult->Fetch();
            entry.ItemEntry = itemFields[0].GetUInt32();
            entry.ItemQuantity = std::max<uint32>(1, itemFields[1].GetUInt32());
        }
    }

    if (entry.Name.empty())
        entry.Name = rewardKey;
    if (entry.CurrencyKey.empty())
        entry.CurrencyKey = RewardCurrencyKey;
    if (!entry.Quantity)
        entry.Quantity = fallbackQuantity;
    if (!entry.ItemEntry)
        entry.ItemEntry = ItemCinderSigil;

    return entry;
}

bool HasPriorAccountRewardClaim(uint32 accountId, uint32 seasonId, char const* rewardKey, uint64 currentRunId)
{
    std::string escapedKey = rewardKey;
    CharacterDatabase.EscapeString(escapedKey);

    return bool(CharacterDatabase.PQuery(
        "SELECT 1 FROM dl_reward_claims "
        "WHERE account_id = {} AND season_id = {} AND reward_key = '{}' "
        "AND status IN ('pending', 'claimed', 'delivered') "
        "AND (source_run_id IS NULL OR source_run_id <> {}) LIMIT 1",
        accountId, seasonId, escapedKey, currentRunId));
}

std::string MakeRewardClaimGuid(uint64 runId, ObjectGuid::LowType characterGuid, std::string const& rewardKey)
{
    uint64 const hash = std::hash<std::string>{}(rewardKey);
    char buffer[37];
    std::snprintf(buffer, sizeof(buffer), "%08x-%04x-%04x-%04x-%012llx",
        uint32(runId & 0xFFFFFFFF),
        uint32((runId >> 32) & 0xFFFF),
        uint32(characterGuid & 0xFFFF),
        uint32(hash & 0xFFFF),
        static_cast<unsigned long long>(((uint64(characterGuid) << 32) ^ hash) & 0xFFFFFFFFFFFFULL));
    return buffer;
}

CapstoneInfo const* GetCapstoneByTier(DungeonInfo const& info, uint32 tier)
{
    auto itr = CapstonesByDungeonTier.find({ info.DungeonId, tier });
    return itr != CapstonesByDungeonTier.end() ? &itr->second : nullptr;
}

uint32 GetCompletedCapstoneTier(DungeonRun const& run)
{
    return std::min<uint32>(10, std::max<uint32>(1, run.CapstoneTier ? run.CapstoneTier : 1));
}

uint32 GetUpgradedCapstoneTier(DungeonRun const& run)
{
    if (run.State != RunState::Completed || !run.CapstoneTier || !run.CapstoneConsumed || !run.Stars)
        return 0;

    return std::min<uint32>(10, run.CapstoneTier + uint32(run.Stars));
}

bool MailRewardItem(Player* player, CharacterDatabaseTransaction trans, uint32 itemEntry, uint32 quantity,
    std::string const& subject, std::string const& body);
Player* FindCapstoneOwner(DungeonRun const& run);

void RemoveExistingDungeonCapstones(Player* player, uint32 dungeonId)
{
    if (!player)
        return;

    for (auto const& pair : CapstonesByItemEntry)
    {
        if (pair.second.DungeonId != dungeonId)
            continue;

        uint32 const itemEntry = pair.first;
        uint32 const itemCount = player->GetItemCount(itemEntry, true);
        if (itemCount)
            player->DestroyItemCount(itemEntry, itemCount, true, false);
    }
}

bool HasDungeonCapstoneInInventory(Player* player, uint32 dungeonId)
{
    if (!player)
        return false;

    for (auto const& pair : CapstonesByItemEntry)
    {
        if (pair.second.DungeonId != dungeonId)
            continue;

        if (player->HasItemCount(pair.first, 1, false))
            return true;
    }

    return false;
}

bool AddCapstoneItemOrMail(Player* player, CapstoneInfo const& capstone, std::string const& subject, std::string const& body, bool& mailed)
{
    mailed = false;
    if (!player || !capstone.ItemEntry)
        return false;

    if (player->AddItem(capstone.ItemEntry, 1))
        return true;

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    bool const delivered = MailRewardItem(player, trans, capstone.ItemEntry, 1, subject, body);
    CharacterDatabase.CommitTransaction(trans);
    mailed = delivered;
    return delivered;
}

bool ReplaceBagCapstoneWithTier(Player* player, DungeonInfo const& info, uint32 sourceTier, uint32 targetTier, std::string& error)
{
    if (!player)
    {
        error = "No player was available for capstone reforging.";
        return false;
    }

    CapstoneInfo const* source = GetCapstoneByTier(info, sourceTier);
    CapstoneInfo const* target = GetCapstoneByTier(info, targetTier);
    if (!source || !target || !source->ItemEntry || !target->ItemEntry)
    {
        error = "The capstone tier definition is missing.";
        return false;
    }

    if (!player->HasItemCount(source->ItemEntry, 1, false))
    {
        error = "You must have " + source->DisplayName + " in your bags.";
        return false;
    }

    if (sourceTier == targetTier)
    {
        error = source->DisplayName + " is already the lowest capstone for this dungeon.";
        return false;
    }

    player->DestroyItemCount(source->ItemEntry, 1, true, false);
    if (player->AddItem(target->ItemEntry, 1))
        return true;

    player->AddItem(source->ItemEntry, 1);
    error = "Make room in your bags before lowering this capstone.";
    return false;
}

CapstoneInfo const* GetHighestBagCapstone(Player* player)
{
    if (!player)
        return nullptr;

    CapstoneInfo const* highest = nullptr;
    for (auto const& pair : CapstonesByItemEntry)
        if (pair.second.ItemEntry && player->HasItemCount(pair.second.ItemEntry, 1, false) && (!highest || pair.second.Tier > highest->Tier))
            highest = &pair.second;

    return highest;
}

bool LowerHighestBagCapstone(Player* player, std::string& error, uint32& fromTier, uint32& toTier)
{
    fromTier = 0;
    toTier = 0;

    CapstoneInfo const* source = GetHighestBagCapstone(player);
    if (!source)
    {
        error = "You do not have a dungeon capstone in your bags.";
        return false;
    }

    fromTier = source->Tier;
    toTier = std::max<uint32>(1, source->Tier - 1);
    DungeonInfo const* info = GetDungeonInfoByDungeonId(source->DungeonId);
    if (!info)
    {
        error = "The dungeon definition for this capstone is missing.";
        return false;
    }

    return ReplaceBagCapstoneWithTier(player, *info, fromTier, toTier, error);
}

std::vector<RewardComponent> BuildRewardComponents(Player* player, DungeonRun const& run, DungeonInfo const& info)
{
    std::vector<RewardComponent> rewards;
    uint64 const runId = run.CharacterRunId ? run.CharacterRunId : GenerateRunId(run);
    uint32 const accountId = player ? player->GetSession()->GetAccountId() : 0;

    bool const validCompletedRun = run.State == RunState::Completed && GetCompletedRunInvalidReason(run).empty();
    if (validCompletedRun)
    {
        uint32 const completionBase = GetCatalogQuantity(info.SeasonId, info.Rewards.CompletionKey.c_str(), info.Rewards.CompletionQuantity);
        rewards.push_back({ info.Rewards.CompletionKey, "Completion cache", completionBase * GetRewardCurrencyTier(run) });

        if (run.CapstoneTier)
        {
            uint32 const capstoneBase = GetCatalogQuantity(info.SeasonId, info.Rewards.CapstoneKey.c_str(), info.Rewards.CapstoneBonusPerTier);
            rewards.push_back({ info.Rewards.CapstoneKey, "Capstone bonus", capstoneBase * run.CapstoneTier });
        }

        if (player && !HasPriorAccountRewardClaim(accountId, info.SeasonId, info.Rewards.FirstClearKey.c_str(), runId))
        {
            uint32 const firstClear = GetCatalogQuantity(info.SeasonId, info.Rewards.FirstClearKey.c_str(), info.Rewards.FirstClearQuantity);
            rewards.push_back({ info.Rewards.FirstClearKey, "First clear bonus", firstClear });
        }
    }
    else if (run.State == RunState::Failed || run.State == RunState::Completed)
    {
        uint32 const practice = GetCatalogQuantity(info.SeasonId, info.Rewards.FailureKey.c_str(), info.Rewards.FailureQuantity);
        rewards.push_back({ info.Rewards.FailureKey, "Practice reward", practice });
    }

    rewards.erase(std::remove_if(rewards.begin(), rewards.end(), [](RewardComponent const& reward)
    {
        return reward.Amount == 0;
    }), rewards.end());

    return rewards;
}

uint32 GetRewardPreviewAmount(Player* player, DungeonRun const& run, DungeonInfo const& info)
{
    uint32 total = 0;
    for (RewardComponent const& reward : BuildRewardComponents(player, run, info))
        total += reward.Amount;
    return total;
}

void RememberRewardChestPosition(DungeonRun& run, WorldObject const* source)
{
    if (!source)
        return;

    run.RewardChestPositionSet = true;
    run.RewardChestX = source->GetPositionX();
    run.RewardChestY = source->GetPositionY();
    run.RewardChestZ = source->GetPositionZ();
    run.RewardChestO = source->GetOrientation();
}

WorldObject* FindRewardChestFallbackAnchor(DungeonRun const& run)
{
    WorldObject* anchor = nullptr;

    ForEachPlayerInRun(run, [&anchor](Player* player)
    {
        if (!anchor && player && player->IsInWorld())
            anchor = player;
    });

    return anchor;
}

void DespawnRewardChest(DungeonRun& run)
{
    if (GameObject* chest = GetRewardChest(run))
        chest->DespawnOrUnsummon();

    run.RewardChestGuid.Clear();
}

void SpawnRewardChest(DungeonRun& run, WorldObject* anchor)
{
    DungeonInfo const* info = GetDungeonInfo(run);
    if (run.State != RunState::Completed || !info)
        return;

    if (GetRewardChest(run))
        return;

    if (!anchor || !anchor->IsInWorld())
        anchor = FindRewardChestFallbackAnchor(run);

    if (!anchor || !anchor->IsInWorld())
        return;

    if (!run.RewardChestPositionSet && info->Placements.HasCache &&
        (info->Placements.CacheX != 0.0f || info->Placements.CacheY != 0.0f || info->Placements.CacheZ != 0.0f))
    {
        run.RewardChestPositionSet = true;
        run.RewardChestX = info->Placements.CacheX;
        run.RewardChestY = info->Placements.CacheY;
        run.RewardChestZ = info->Placements.CacheZ;
        run.RewardChestO = info->Placements.CacheO;
    }
    else if (!run.RewardChestPositionSet)
        RememberRewardChestPosition(run, anchor);

    Position pos(run.RewardChestX, run.RewardChestY, run.RewardChestZ + 0.35f, run.RewardChestO);
    uint32 const cacheEntry = info->Placements.CacheObjectEntry ? info->Placements.CacheObjectEntry : GameObjectDungeonRewardChest;
    if (GameObject* chest = anchor->SummonGameObject(cacheEntry, pos, QuaternionData(), 2h, GO_SUMMON_TIMED_DESPAWN))
    {
        chest->SetGoState(GO_STATE_READY);
        run.RewardChestGuid = chest->GetGUID();
    }
}

int64 GetAccountCurrencyBalance(uint32 accountId, uint32 seasonId, std::string const& currencyKey)
{
    std::string escapedCurrencyKey = currencyKey;
    CharacterDatabase.EscapeString(escapedCurrencyKey);

    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT balance FROM dl_account_currency WHERE account_id = {} AND season_id = {} AND currency_key = '{}'",
        accountId, seasonId, escapedCurrencyKey))
        return result->Fetch()[0].GetInt64();

    return 0;
}

std::string GetRewardSourceType(DungeonRun const& run, DungeonInfo const& info, RewardComponent const& reward)
{
    if (reward.RewardKey == info.Rewards.FirstClearKey)
        return "first_clear";
    if (reward.RewardKey == info.Rewards.FailureKey)
        return "practice";
    if (reward.RewardKey == info.Rewards.CapstoneKey)
        return "capstone";
    if (run.State == RunState::Completed)
        return "completion";

    return "run";
}

std::string GetRewardSourceKey(DungeonRun const& run, DungeonInfo const& info, RewardComponent const& reward, uint64 runId)
{
    if (reward.RewardKey == info.Rewards.FirstClearKey)
        return "season:" + std::to_string(info.SeasonId) + ":account:first-clear:dungeon:" + std::to_string(info.DungeonId);

    return "run:" + std::to_string(runId) + ":" + reward.RewardKey;
}

uint32 GetRewardItemQuantity(RewardCatalogEntry const& catalog, uint32 currencyAmount)
{
    if (!catalog.ItemEntry || !currencyAmount)
        return 0;

    return currencyAmount * std::max<uint32>(1, catalog.ItemQuantity);
}

bool MailRewardItem(Player* player, CharacterDatabaseTransaction trans, uint32 itemEntry, uint32 quantity,
    std::string const& subject = "Dungeon League Reward",
    std::string const& body = "Your bags were full when you claimed a Dungeon League reward. The physical token is attached; your account currency balance was already updated.")
{
    if (!player || !itemEntry || !quantity)
        return false;

    Item* item = Item::CreateItem(itemEntry, quantity, player);
    if (!item)
        return false;

    item->SaveToDB(trans);

    MailDraft draft(subject, body);
    draft.AddItem(item);
    draft.SendMailTo(trans, MailReceiver(player, player->GetGUID().GetCounter()), MailSender(MAIL_CREATURE, RewardPostmasterEntry));
    return true;
}

void GrantCoreBossCinderBadges(DungeonRun const& run)
{
    if (run.CapstoneTier)
        return;

    ForEachPlayerInRun(run, [](Player* player)
    {
        if (!player)
            return;

        if (player->AddItem(ItemCinderSigil, 3))
        {
            player->GetSession()->SendNotification("Core boss defeated: you received 3 Cinder Sigils.");
            return;
        }

        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        bool const mailed = MailRewardItem(player, trans, ItemCinderSigil, 3,
            "Core Boss Cinder Sigils",
            "Your bags were full when a Ragefire Chasm core boss dropped Cinder Sigils. The badges are attached.");
        CharacterDatabase.CommitTransaction(trans);
        player->GetSession()->SendNotification(mailed
            ? "Core boss defeated: 3 Cinder Sigils were mailed because your bags were full."
            : "Core boss defeated: 3 Cinder Sigils could not be delivered. Please make bag space.");
    });
}

bool RecordPendingCapstoneRefund(DungeonRun& run, DungeonInfo const& info, Player* owner)
{
    if (!owner || !run.CapstoneItemEntry || !run.CapstoneTier || !run.CapstoneOwnerGuid)
        return false;

    if (!CharacterTableExists("dl_pending_capstone_refunds"))
        return false;

    if (!run.StartTime)
        run.StartTime = GameTime::GetGameTime();

    if (!run.CharacterRunId)
        run.CharacterRunId = GenerateRunId(run);

    CapstoneInfo const* capstone = GetCapstoneByTier(info, run.CapstoneTier);
    std::string itemName = capstone && !capstone->DisplayName.empty() ? capstone->DisplayName : "Dungeon Capstone";
    CharacterDatabase.EscapeString(itemName);

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_pending_capstone_refunds "
        "(run_id, account_id, character_guid, season_id, dungeon_id, map_id, instance_id, capstone_tier, item_entry, item_name, status, reason, created_at) "
        "VALUES ({}, {}, {}, {}, {}, {}, {}, {}, {}, '{}', 'pending', 'run_started', NOW()) "
        "ON DUPLICATE KEY UPDATE status = 'pending', reason = 'run_started', resolved_at = NULL, delivery_method = NULL",
        run.CharacterRunId, owner->GetSession()->GetAccountId(), owner->GetGUID().GetCounter(), info.SeasonId, info.DungeonId,
        run.MapId, run.InstanceId, run.CapstoneTier, run.CapstoneItemEntry, itemName);
    return true;
}

void ResolvePendingCapstoneRefund(DungeonRun const& run, char const* reason)
{
    if (!run.CapstoneItemEntry || !run.CapstoneOwnerGuid || !CharacterTableExists("dl_pending_capstone_refunds"))
        return;

    std::string resolvedReason = reason ? reason : "resolved";
    CharacterDatabase.EscapeString(resolvedReason);

    uint64 const runId = run.CharacterRunId ? run.CharacterRunId : GenerateRunId(run);
    CharacterDatabase.DirectPExecute(
        "UPDATE dl_pending_capstone_refunds "
        "SET status = 'resolved', reason = '{}', resolved_at = NOW(), delivery_method = 'normal_run_result' "
        "WHERE run_id = {} AND character_guid = {} AND item_entry = {} AND status = 'pending'",
        resolvedReason, runId, run.CapstoneOwnerGuid, run.CapstoneItemEntry);
}

bool MarkPendingCapstoneRefundAsDepleted(DungeonRun const& run, CapstoneInfo const& target, char const* reason)
{
    if (!run.CapstoneItemEntry || !run.CapstoneOwnerGuid || !target.ItemEntry || !CharacterTableExists("dl_pending_capstone_refunds"))
        return false;

    std::string depletedReason = reason ? reason : "failed";
    std::string targetName = target.DisplayName.empty() ? "Depleted Dungeon Capstone" : target.DisplayName;
    CharacterDatabase.EscapeString(depletedReason);
    CharacterDatabase.EscapeString(targetName);

    uint64 const runId = run.CharacterRunId ? run.CharacterRunId : GenerateRunId(run);
    CharacterDatabase.DirectPExecute(
        "UPDATE dl_pending_capstone_refunds "
        "SET capstone_tier = {}, item_entry = {}, item_name = '{}', reason = '{}', delivery_method = 'pending_depleted_key' "
        "WHERE run_id = {} AND character_guid = {} AND item_entry = {} AND status = 'pending'",
        target.Tier, target.ItemEntry, targetName, depletedReason, runId, run.CapstoneOwnerGuid, run.CapstoneItemEntry);

    return bool(CharacterDatabase.PQuery(
        "SELECT 1 FROM dl_pending_capstone_refunds "
        "WHERE run_id = {} AND character_guid = {} AND item_entry = {} AND capstone_tier = {} AND status = 'pending' LIMIT 1",
        runId, run.CapstoneOwnerGuid, target.ItemEntry, target.Tier));
}

bool IsPendingCapstoneRefundRecoverable(uint64 runId, uint32 mapId, uint32 instanceId, uint32 ageSeconds)
{
    auto runItr = Runs.find({ mapId, instanceId });
    if (runItr != Runs.end())
    {
        DungeonRun const& run = runItr->second;
        uint64 const activeRunId = run.CharacterRunId ? run.CharacterRunId : GenerateRunId(run);
        if (activeRunId == runId && (run.State == RunState::Countdown || run.State == RunState::InProgress))
            return false;
    }

    Map* map = sMapMgr->FindMap(mapId, instanceId);
    if (!map)
        return true;

    if (ageSeconds >= PendingCapstoneRefundGraceSeconds)
        return true;

    return false;
}

void RefundPendingCapstonesForPlayer(Player* player)
{
    if (!player || !CharacterTableExists("dl_pending_capstone_refunds"))
        return;

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    QueryResult result = CharacterDatabase.PQuery(
        "SELECT refund_id, run_id, season_id, dungeon_id, map_id, instance_id, capstone_tier, item_entry, item_name, TIMESTAMPDIFF(SECOND, created_at, NOW()), reason "
        "FROM dl_pending_capstone_refunds WHERE character_guid = {} AND status = 'pending' ORDER BY created_at ASC",
        guid);

    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        uint64 const refundId = fields[0].GetUInt64();
        uint64 const runId = fields[1].GetUInt64();
        uint32 const mapId = fields[4].GetUInt32();
        uint32 const instanceId = fields[5].GetUInt32();
        uint32 const tier = fields[6].GetUInt32();
        uint32 const itemEntry = fields[7].GetUInt32();
        std::string itemName = fields[8].GetString();
        uint32 const ageSeconds = fields[9].GetUInt32();
        std::string refundReason = fields[10].GetString();
        std::string displayName = itemName.empty() ? "your consumed capstone" : itemName;

        if (!IsPendingCapstoneRefundRecoverable(runId, mapId, instanceId, ageSeconds))
            continue;

        bool delivered = false;
        bool mailed = false;
        if (player->AddItem(itemEntry, 1))
        {
            delivered = true;
        }
        else
        {
            CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
            delivered = MailRewardItem(player, trans, itemEntry, 1,
                refundReason == "offline_depleted" ? "Dungeon Capstone Depleted" : "Dungeon Capstone Refunded",
                refundReason == "offline_depleted"
                    ? "Your dungeon run failed or was abandoned while you were offline. The depleted replacement capstone key is attached."
                    : "A server restart or crash ended your dungeon run before it could finish. Your consumed capstone key has been restored.");
            mailed = delivered;
            CharacterDatabase.CommitTransaction(trans);
        }

        std::string delivery = delivered ? (mailed ? "mail" : "bag") : "failed";
        std::string resolvedReason = refundReason == "offline_depleted" ? "offline_depleted_delivery" : "server_restart_refund";
        CharacterDatabase.EscapeString(delivery);
        CharacterDatabase.EscapeString(resolvedReason);
        std::string escapedName = displayName;
        CharacterDatabase.EscapeString(escapedName);

        CharacterDatabase.DirectPExecute(
            "UPDATE dl_pending_capstone_refunds "
            "SET status = '{}', reason = '{}', resolved_at = NOW(), delivery_method = '{}' "
            "WHERE refund_id = {}",
            delivered ? "resolved" : "failed", resolvedReason, delivery, refundId);

        CharacterDatabase.DirectPExecute(
            "INSERT INTO dl_run_events "
            "(run_id, event_type, account_id, character_guid, map_id, instance_id, payload) "
            "VALUES ({}, 'capstone_key_refunded', {}, {}, {}, {}, '{{\\\"reason\\\":\\\"{}\\\",\\\"item_entry\\\":{},\\\"item_name\\\":\\\"{}\\\",\\\"tier\\\":{},\\\"delivery\\\":\\\"{}\\\"}}')",
            runId, player->GetSession()->GetAccountId(), guid, mapId, instanceId, resolvedReason, itemEntry, escapedName, tier, delivery);

        if (delivered)
        {
            if (mailed)
                player->GetSession()->SendNotification(refundReason == "offline_depleted" ? "%s was delivered as your depleted replacement key. Your bags were full, so it was mailed by The Postmaster." : "%s was restored. Your bags were full, so it was mailed by The Postmaster.", displayName.c_str());
            else
                player->GetSession()->SendNotification(refundReason == "offline_depleted" ? "%s was delivered as your depleted replacement key." : "%s was restored.", displayName.c_str());
        }
        else
            player->GetSession()->SendNotification("A pending dungeon capstone refund could not be delivered. Please make bag space and contact a GM.");
    } while (result->NextRow());
}

bool ClaimCapstoneKeyReward(Player* player, DungeonRun& run, DungeonInfo const& info, RewardGrantSummary& summary)
{
    if (!player || run.State != RunState::Completed)
        return false;

    if (run.CapstoneTier && !GetCompletedRunInvalidReason(run).empty())
        return false;

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    uint32 const accountId = player->GetSession()->GetAccountId();
    uint64 const runId = run.CharacterRunId ? run.CharacterRunId : GenerateRunId(run);
    bool const needsCoreCapstone = !run.CapstoneTier && !HasDungeonCapstoneInInventory(player, info.DungeonId);

    bool const isCapstoneOwner = run.CapstoneConsumed && run.CapstoneOwnerGuid == guid;
    uint32 const ownerUpgradeTier = isCapstoneOwner ? GetUpgradedCapstoneTier(run) : 0;
    std::string const rewardKeyPrefix = GetDungeonRewardKeyPrefix(info);
    std::string const firstCapstoneRewardKey = rewardKeyPrefix + "_core_capstone_key";
    std::string const ownerCapstoneRewardKey = rewardKeyPrefix + "_owner_capstone_key";

    uint32 awardTier = 0;
    std::string rewardKey;
    std::string sourceType;
    std::string sourceKey;
    std::string reason;

    if (ownerUpgradeTier)
    {
        awardTier = ownerUpgradeTier;
        rewardKey = ownerCapstoneRewardKey;
        sourceType = "capstone_key_upgrade";
        sourceKey = "run:" + std::to_string(runId) + ":owner-key:" + std::to_string(guid);
        reason = "Capstone upgraded";
    }
    else if (needsCoreCapstone)
    {
        awardTier = 1;
        rewardKey = firstCapstoneRewardKey;
        sourceType = "core_capstone_key";
        sourceKey = "run:" + std::to_string(runId) + ":core-key:" + std::to_string(guid);
        reason = "Core dungeon clear key";
    }
    else
        return false;

    CapstoneInfo const* capstone = GetCapstoneByTier(info, awardTier);
    if (!capstone || !capstone->ItemEntry)
    {
        player->GetSession()->SendNotification("A capstone key reward was earned, but the tier definition is missing.");
        return false;
    }

    std::string claimGuid = MakeRewardClaimGuid(runId, guid, rewardKey);
    std::string escapedRewardKey = rewardKey;
    std::string escapedSourceType = sourceType;
    std::string escapedSourceKey = sourceKey;
    CharacterDatabase.EscapeString(escapedRewardKey);
    CharacterDatabase.EscapeString(escapedSourceType);
    CharacterDatabase.EscapeString(escapedSourceKey);

    CharacterDatabase.DirectPExecute(
        "INSERT IGNORE INTO dl_reward_claims "
        "(claim_guid, account_id, character_guid, season_id, reward_id, reward_key, reward_type, currency_key, currency_amount, source_run_id, source_type, source_key, status, claimed_at) "
        "VALUES ('{}', {}, {}, {}, NULL, '{}', 'item', NULL, 0, {}, '{}', '{}', 'pending', NOW())",
        claimGuid, accountId, guid, info.SeasonId, escapedRewardKey, runId, escapedSourceType, escapedSourceKey);

    QueryResult claimResult = CharacterDatabase.PQuery(
        "SELECT claim_id, status FROM dl_reward_claims WHERE account_id = {} AND season_id = {} AND character_guid = {} AND reward_key = '{}' AND source_key = '{}' LIMIT 1",
        accountId, info.SeasonId, guid, escapedRewardKey, escapedSourceKey);

    if (!claimResult)
        return false;

    Field* claimFields = claimResult->Fetch();
    uint64 const claimId = claimFields[0].GetUInt64();
    std::string const claimStatus = claimFields[1].GetString();
    if (claimStatus == "delivered")
        return false;

    bool itemDelivered = false;
    std::string deliveryMethod = "failed";

    if (ownerUpgradeTier)
        RemoveExistingDungeonCapstones(player, info.DungeonId);
    if (player->AddItem(capstone->ItemEntry, 1))
    {
        itemDelivered = true;
        deliveryMethod = "bag";
    }
    else
    {
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        itemDelivered = MailRewardItem(player, trans, capstone->ItemEntry, 1,
            "Dungeon Capstone Reward",
            "Your bags were full when your Dungeon League capstone reward was granted. The replacement capstone key is attached.");
        deliveryMethod = itemDelivered ? "mail" : "failed";
        CharacterDatabase.CommitTransaction(trans);
    }

    std::string escapedDeliveryMethod = deliveryMethod;
    std::string escapedReason = reason;
    std::string escapedKeyName = capstone->DisplayName;
    CharacterDatabase.EscapeString(escapedDeliveryMethod);
    CharacterDatabase.EscapeString(escapedReason);
    CharacterDatabase.EscapeString(escapedKeyName);

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_reward_claim_items "
        "(claim_id, item_entry, quantity, delivery_method, delivered, delivered_at) "
        "VALUES ({}, {}, 1, '{}', {}, {}) "
        "ON DUPLICATE KEY UPDATE quantity = VALUES(quantity), delivery_method = VALUES(delivery_method), "
        "delivered = VALUES(delivered), delivered_at = VALUES(delivered_at)",
        claimId, capstone->ItemEntry, escapedDeliveryMethod, itemDelivered ? 1 : 0, itemDelivered ? "NOW()" : "NULL");
    CharacterDatabase.DirectPExecute(
        "UPDATE dl_reward_claims SET status = '{}', delivered_at = {}, failure_reason = {} WHERE claim_id = {}",
        itemDelivered ? "delivered" : "failed",
        itemDelivered ? "NOW()" : "NULL",
        itemDelivered ? "NULL" : "'capstone_key_delivery_failed'",
        claimId);
    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_run_events "
        "(run_id, event_type, account_id, character_guid, map_id, instance_id, payload) "
        "VALUES ({}, 'capstone_key_awarded', {}, {}, {}, {}, '{{\\\"reward_key\\\":\\\"{}\\\",\\\"reason\\\":\\\"{}\\\",\\\"item_entry\\\":{},\\\"item_name\\\":\\\"{}\\\",\\\"tier\\\":{},\\\"delivery\\\":\\\"{}\\\"}}')",
        runId, accountId, guid, run.MapId, run.InstanceId, escapedRewardKey, escapedReason, capstone->ItemEntry, escapedKeyName, awardTier, escapedDeliveryMethod);

    summary.KeyAwarded = itemDelivered;
    summary.KeyDelivered = itemDelivered;
    summary.KeyMailed = deliveryMethod == "mail";
    summary.KeyTier = awardTier;
    summary.KeyItemEntry = capstone->ItemEntry;
    summary.KeyName = capstone->DisplayName;
    summary.KeyReason = reason;

    if (isCapstoneOwner && itemDelivered)
        ResolvePendingCapstoneRefund(run, "completed");

    return itemDelivered;
}

void GrantCompletionCapstoneKeys(DungeonRun& run, DungeonInfo const& info)
{
    if (run.State != RunState::Completed)
        return;

    ForEachPlayerInRun(run, [&run, &info](Player* player)
    {
        if (!player)
            return;

        RewardGrantSummary summary;
        if (!ClaimCapstoneKeyReward(player, run, info, summary))
            return;

        if (summary.KeyMailed)
            player->GetSession()->SendNotification("You received %s. Your bags were full, so it was mailed by The Postmaster.", summary.KeyName.c_str());
        else
            player->GetSession()->SendNotification("You received %s.", summary.KeyName.c_str());

        std::ostringstream lootPayload;
        lootPayload << "LOOT|0|" << EscapeAddonField(RewardCurrencyName) << '|'
                    << GetAccountCurrencyBalance(player->GetSession()->GetAccountId(), info.SeasonId, RewardCurrencyKey) << "|1|0|0|0|0|"
                    << EscapeAddonField("Dungeon Completion") << '|'
                    << EscapeAddonField(summary.KeyName) << '|'
                    << summary.KeyTier << '|'
                    << (summary.KeyMailed ? 2 : 1) << '|'
                    << EscapeAddonField(summary.KeyReason);
        SendPatchMessage(player, lootPayload.str());
    });
}

Player* FindCapstoneOwner(DungeonRun const& run);

bool DepleteCapstoneForRunFailure(DungeonRun& run, DungeonInfo const& info, char const* failureReason)
{
    if (!run.CapstoneTier || !run.CapstoneItemEntry || !run.CapstoneOwnerGuid)
        return false;

    uint32 const targetTier = std::max<uint32>(1, run.CapstoneTier - 1);
    CapstoneInfo const* source = GetCapstoneByTier(info, run.CapstoneTier);
    CapstoneInfo const* target = GetCapstoneByTier(info, targetTier);
    if (!source || !target || !target->ItemEntry)
    {
        if (Player* owner = FindCapstoneOwner(run))
            owner->GetSession()->SendNotification("A depleted capstone was earned, but the tier definition is missing.");
        else
            SendRunMessage(run, "The inserted capstone could not be depleted because its tier definition is missing.");
        return false;
    }

    Player* owner = FindCapstoneOwner(run);
    bool delivered = false;
    bool mailed = false;
    std::string delivery = "failed";

    if (!owner)
    {
        if (!run.CapstoneConsumed)
        {
            SendRunMessage(run, "The inserted capstone could not be depleted because its owner is no longer in the instance.");
            return false;
        }

        delivered = MarkPendingCapstoneRefundAsDepleted(run, *target, "offline_depleted");
        delivery = delivered ? "pending_depleted_key" : "failed";
    }
    else if (run.CapstoneConsumed)
    {
        RemoveExistingDungeonCapstones(owner, info.DungeonId);
        delivered = AddCapstoneItemOrMail(owner, *target,
            "Dungeon Capstone Depleted",
            "Your dungeon run failed or was abandoned. The depleted replacement capstone key is attached.",
            mailed);
        delivery = delivered ? (mailed ? "mail" : "bag") : "failed";
    }
    else
    {
        if (run.CapstoneTier == targetTier)
        {
            delivered = true;
            delivery = "unchanged";
        }
        else
        {
            std::string error;
            delivered = ReplaceBagCapstoneWithTier(owner, info, run.CapstoneTier, targetTier, error);
            delivery = delivered ? "bag" : "failed";
            if (!delivered && !error.empty())
                owner->GetSession()->SendNotification("%s", error.c_str());
        }
    }

    std::string reason = failureReason ? failureReason : "failed";
    std::string sourceName = source->DisplayName;
    std::string targetName = target->DisplayName;
    CharacterDatabase.EscapeString(reason);
    CharacterDatabase.EscapeString(sourceName);
    CharacterDatabase.EscapeString(targetName);
    CharacterDatabase.EscapeString(delivery);

    uint64 const runId = run.CharacterRunId ? run.CharacterRunId : GenerateRunId(run);
    uint32 accountId = owner ? owner->GetSession()->GetAccountId() : 0;
    if (!accountId && CharacterTableExists("dl_pending_capstone_refunds"))
        if (QueryResult refundOwner = CharacterDatabase.PQuery(
            "SELECT account_id FROM dl_pending_capstone_refunds WHERE run_id = {} AND character_guid = {} AND (item_entry = {} OR item_entry = {}) LIMIT 1",
            runId, run.CapstoneOwnerGuid, run.CapstoneItemEntry, target->ItemEntry))
            accountId = refundOwner->Fetch()[0].GetUInt32();

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_run_events "
        "(run_id, event_type, account_id, character_guid, map_id, instance_id, payload) "
        "VALUES ({}, 'capstone_key_depleted', {}, {}, {}, {}, '{{\\\"reason\\\":\\\"{}\\\",\\\"from_tier\\\":{},\\\"from_item\\\":{},\\\"from_name\\\":\\\"{}\\\",\\\"to_tier\\\":{},\\\"to_item\\\":{},\\\"to_name\\\":\\\"{}\\\",\\\"delivery\\\":\\\"{}\\\"}}')",
        runId, accountId, run.CapstoneOwnerGuid, run.MapId, run.InstanceId,
        reason, run.CapstoneTier, source->ItemEntry, sourceName, targetTier, target->ItemEntry, targetName, delivery);

    if (!delivered)
    {
        if (owner)
            owner->GetSession()->SendNotification("Your %s could not be depleted. Please make bag space and contact a GM if this repeats.", source->DisplayName.c_str());
        else
            SendRunMessage(run, "The inserted capstone could not be depleted because its pending refund record was missing.");
        return false;
    }

    if (!owner)
        SendRunMessage(run, source->DisplayName + " depleted into " + target->DisplayName + ". It will be delivered to the owner on next login.");
    else if (run.CapstoneTier == targetTier)
        owner->GetSession()->SendNotification("%s is already the lowest capstone and remains unchanged.", source->DisplayName.c_str());
    else if (mailed)
        owner->GetSession()->SendNotification("%s depleted into %s. Your bags were full, so it was mailed by The Postmaster.", source->DisplayName.c_str(), target->DisplayName.c_str());
    else
        owner->GetSession()->SendNotification("%s depleted into %s.", source->DisplayName.c_str(), target->DisplayName.c_str());

    if (owner)
        ResolvePendingCapstoneRefund(run, failureReason ? failureReason : "failed");
    return true;
}

bool ClaimCurrencyReward(Player* player, DungeonRun& run, DungeonInfo const& info, RewardComponent const& reward, RewardGrantSummary& summary)
{
    if (!player || !reward.Amount)
        return false;

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    uint32 const accountId = player->GetSession()->GetAccountId();
    uint64 const runId = run.CharacterRunId ? run.CharacterRunId : GenerateRunId(run);
    RewardCatalogEntry catalog = GetRewardCatalogEntry(info.SeasonId, reward.RewardKey.c_str(), reward.Amount);
    std::string claimGuid = MakeRewardClaimGuid(runId, guid, reward.RewardKey);
    std::string sourceType = GetRewardSourceType(run, info, reward);
    std::string sourceKey = GetRewardSourceKey(run, info, reward, runId);
    std::string rewardKey = reward.RewardKey;
    std::string rewardName = catalog.Name;
    std::string currencyKey = catalog.CurrencyKey;
    std::string reason = info.Name + " " + reward.Reason;
    std::string itemDeliveryMethod = "none";
    CharacterDatabase.EscapeString(rewardKey);
    CharacterDatabase.EscapeString(rewardName);
    CharacterDatabase.EscapeString(currencyKey);
    CharacterDatabase.EscapeString(reason);
    CharacterDatabase.EscapeString(sourceType);
    CharacterDatabase.EscapeString(sourceKey);

    CharacterDatabase.DirectPExecute(
        "INSERT IGNORE INTO dl_reward_claims "
        "(claim_guid, account_id, character_guid, season_id, reward_id, reward_key, reward_type, currency_key, currency_amount, source_run_id, source_type, source_key, status, claimed_at) "
        "VALUES ('{}', {}, {}, {}, {}, '{}', 'currency', '{}', {}, {}, '{}', '{}', 'pending', NOW())",
        claimGuid, accountId, guid, info.SeasonId, catalog.RewardId ? std::to_string(catalog.RewardId) : "NULL", rewardKey, currencyKey,
        reward.Amount, runId, sourceType, sourceKey);

    QueryResult claimResult = CharacterDatabase.PQuery(
        "SELECT claim_id, status FROM dl_reward_claims WHERE account_id = {} AND season_id = {} AND character_guid = {} AND reward_key = '{}' AND source_key = '{}' LIMIT 1",
        accountId, info.SeasonId, guid, rewardKey, sourceKey);

    if (!claimResult)
        return false;

    Field* claimFields = claimResult->Fetch();
    uint64 const claimId = claimFields[0].GetUInt64();
    std::string const claimStatus = claimFields[1].GetString();
    if (claimStatus == "delivered")
        return false;

    if (QueryResult ledgerResult = CharacterDatabase.PQuery(
        "SELECT 1 FROM dl_account_currency_ledger WHERE source_type = 'reward_claim' AND source_id = {} LIMIT 1",
        claimId))
    {
        CharacterDatabase.DirectPExecute(
            "UPDATE dl_reward_claims SET status = 'delivered', delivered_at = COALESCE(delivered_at, NOW()) WHERE claim_id = {}",
            claimId);
        return false;
    }

    int64 const balanceAfter = GetAccountCurrencyBalance(accountId, info.SeasonId, catalog.CurrencyKey) + int64(reward.Amount);
    uint32 const itemQuantity = GetRewardItemQuantity(catalog, reward.Amount);
    ItemPosCountVec itemDest;
    bool const canStoreItem = catalog.ItemEntry && itemQuantity &&
        player->CanStoreNewItem(NULL_BAG, NULL_SLOT, itemDest, catalog.ItemEntry, itemQuantity) == EQUIP_ERR_OK && !itemDest.empty();
    bool itemDelivered = canStoreItem;
    summary.AttemptedPhysicalItem = summary.AttemptedPhysicalItem || catalog.ItemEntry != 0;

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    if (catalog.ItemEntry && itemQuantity && !canStoreItem)
    {
        itemDelivered = MailRewardItem(player, trans, catalog.ItemEntry, itemQuantity);
        itemDeliveryMethod = itemDelivered ? "mail" : "failed";
        summary.AnyPhysicalItemsMailed = summary.AnyPhysicalItemsMailed || itemDelivered;
    }
    else if (canStoreItem)
        itemDeliveryMethod = "bag";

    summary.AllPhysicalItemsDelivered = summary.AllPhysicalItemsDelivered && itemDelivered;

    trans->PAppend(
        "INSERT INTO dl_account_currency "
        "(account_id, season_id, currency_key, balance, total_earned, total_spent) "
        "VALUES ({}, {}, '{}', {}, {}, 0) "
        "ON DUPLICATE KEY UPDATE balance = balance + VALUES(balance), total_earned = total_earned + VALUES(total_earned)",
        accountId, info.SeasonId, currencyKey, reward.Amount, reward.Amount);
    trans->PAppend(
        "INSERT INTO dl_account_currency_ledger "
        "(account_id, character_guid, season_id, currency_key, delta_amount, balance_after, source_type, source_id, reason) "
        "VALUES ({}, {}, {}, '{}', {}, {}, 'reward_claim', {}, '{}')",
        accountId, guid, info.SeasonId, currencyKey, int64(reward.Amount), balanceAfter, claimId, reason);
    trans->PAppend(
        "INSERT INTO dl_reward_claim_items "
        "(claim_id, item_entry, quantity, delivery_method, delivered, delivered_at) "
        "VALUES ({}, {}, {}, '{}', {}, {}) "
        "ON DUPLICATE KEY UPDATE quantity = VALUES(quantity), delivery_method = VALUES(delivery_method), "
        "delivered = VALUES(delivered), delivered_at = VALUES(delivered_at)",
        claimId, catalog.ItemEntry, itemQuantity, itemDeliveryMethod, itemDelivered ? 1 : 0, itemDelivered ? "NOW()" : "NULL");
    trans->PAppend(
        "UPDATE dl_reward_claims SET status = 'delivered', currency_amount = {}, delivered_at = NOW(), failure_reason = {} WHERE claim_id = {}",
        reward.Amount,
        itemDelivered ? "NULL" : "'bags_full_physical_item'", claimId);
    trans->PAppend(
        "INSERT INTO dl_run_events "
        "(run_id, event_type, account_id, character_guid, map_id, instance_id, payload) "
        "VALUES ({}, 'reward_claimed', {}, {}, {}, {}, '{{\\\"reward_key\\\":\\\"{}\\\",\\\"source_type\\\":\\\"{}\\\",\\\"currency_key\\\":\\\"{}\\\",\\\"amount\\\":{},\\\"item_entry\\\":{},\\\"item_quantity\\\":{},\\\"item_delivery\\\":\\\"{}\\\"}}')",
        runId, accountId, guid, run.MapId, run.InstanceId, rewardKey, sourceType, currencyKey, reward.Amount, catalog.ItemEntry, itemQuantity, itemDeliveryMethod);
    CharacterDatabase.CommitTransaction(trans);

    if (canStoreItem)
    {
        Item* item = player->StoreNewItem(itemDest, catalog.ItemEntry, true);
        if (item)
            player->SendNewItem(item, itemQuantity, true, false);
        else
        {
            CharacterDatabaseTransaction mailTrans = CharacterDatabase.BeginTransaction();
            bool const mailed = MailRewardItem(player, mailTrans, catalog.ItemEntry, itemQuantity);
            CharacterDatabase.CommitTransaction(mailTrans);

            if (mailed)
            {
                summary.AnyPhysicalItemsMailed = true;
                CharacterDatabase.DirectPExecute(
                    "UPDATE dl_reward_claim_items SET delivered = 1, delivered_at = NOW(), delivery_method = 'mail' WHERE claim_id = {} AND item_entry = {}",
                    claimId, catalog.ItemEntry);
                CharacterDatabase.DirectPExecute(
                    "UPDATE dl_reward_claims SET failure_reason = NULL WHERE claim_id = {}",
                    claimId);
            }
            else
            {
                summary.AllPhysicalItemsDelivered = false;
                CharacterDatabase.DirectPExecute(
                    "UPDATE dl_reward_claim_items SET delivered = 0, delivered_at = NULL, delivery_method = 'failed' WHERE claim_id = {} AND item_entry = {}",
                    claimId, catalog.ItemEntry);
                CharacterDatabase.DirectPExecute(
                    "UPDATE dl_reward_claims SET failure_reason = 'physical_item_store_failed' WHERE claim_id = {}",
                    claimId);
            }
        }
    }

    if (reward.RewardKey == info.Rewards.CompletionKey)
        summary.CompletionAmount += reward.Amount;
    else if (reward.RewardKey == info.Rewards.FirstClearKey)
        summary.FirstClearAmount += reward.Amount;
    else if (reward.RewardKey == info.Rewards.CapstoneKey)
        summary.CapstoneAmount += reward.Amount;
    else if (reward.RewardKey == info.Rewards.FailureKey)
        summary.PracticeAmount += reward.Amount;

    summary.AnyPhysicalItemsMailed = summary.AnyPhysicalItemsMailed || itemDeliveryMethod == "mail";
    summary.TotalAmount += reward.Amount;
    return true;
}

bool GetRandomTier1GearForPlayer(Player* player, uint32 gearRank, uint32& itemEntry, std::string& itemName)
{
    itemEntry = 0;
    itemName.clear();
    if (!player || gearRank < 1 || gearRank > 10)
        return false;

    QueryResult result = WorldDatabase.PQuery(
        "SELECT g.item_entry, it.name "
        "FROM psx_tier1_ranked_gear g "
        "JOIN item_template it ON it.entry = g.item_entry "
        "WHERE g.class_id = {} AND g.gear_rank = {} AND it.class IN (2, 4) "
        "ORDER BY RAND() LIMIT 1",
        uint32(player->GetClass()), gearRank);

    if (!result)
        return false;

    Field* fields = result->Fetch();
    itemEntry = fields[0].GetUInt32();
    itemName = fields[1].GetString();
    return itemEntry != 0;
}

bool ClaimTier1GearRollReward(Player* player, DungeonRun& run, DungeonInfo const& info, RewardGrantSummary& summary)
{
    if (!player || run.State != RunState::Completed || !run.CapstoneTier)
        return false;

    if (!GetCompletedRunInvalidReason(run).empty())
        return false;

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    uint32 const accountId = player->GetSession()->GetAccountId();
    uint64 const runId = run.CharacterRunId ? run.CharacterRunId : GenerateRunId(run);
    uint32 const gearRank = std::min<uint32>(10, std::max<uint32>(1, run.CapstoneTier));
    std::string const rewardKey = GetDungeonRewardKeyPrefix(info) + "_tier1_gear_roll";
    std::string const sourceType = "capstone_tier1_gear_roll";
    std::string const sourceKey = "run:" + std::to_string(runId) + ":tier1-gear:" + std::to_string(guid);
    std::string claimGuid = MakeRewardClaimGuid(runId, guid, rewardKey);
    std::string escapedRewardKey = rewardKey;
    std::string escapedSourceType = sourceType;
    std::string escapedSourceKey = sourceKey;
    CharacterDatabase.EscapeString(escapedRewardKey);
    CharacterDatabase.EscapeString(escapedSourceType);
    CharacterDatabase.EscapeString(escapedSourceKey);

    CharacterDatabase.DirectPExecute(
        "INSERT IGNORE INTO dl_reward_claims "
        "(claim_guid, account_id, character_guid, season_id, reward_id, reward_key, reward_type, currency_key, currency_amount, source_run_id, source_type, source_key, status, claimed_at) "
        "VALUES ('{}', {}, {}, {}, NULL, '{}', 'item', NULL, 0, {}, '{}', '{}', 'pending', NOW())",
        claimGuid, accountId, guid, info.SeasonId, escapedRewardKey, runId, escapedSourceType, escapedSourceKey);

    QueryResult claimResult = CharacterDatabase.PQuery(
        "SELECT claim_id, status FROM dl_reward_claims WHERE account_id = {} AND season_id = {} AND character_guid = {} AND reward_key = '{}' AND source_key = '{}' LIMIT 1",
        accountId, info.SeasonId, guid, escapedRewardKey, escapedSourceKey);

    if (!claimResult)
        return false;

    Field* claimFields = claimResult->Fetch();
    uint64 const claimId = claimFields[0].GetUInt64();
    std::string const claimStatus = claimFields[1].GetString();
    if (claimStatus != "pending")
        return false;

    summary.GearRollAttempted = true;
    summary.GearTier = gearRank;

    if (!roll_chance_i(30))
    {
        CharacterDatabase.DirectPExecute(
            "UPDATE dl_reward_claims SET status = 'delivered', delivered_at = NOW(), failure_reason = 'roll_lost' WHERE claim_id = {}",
            claimId);
        CharacterDatabase.DirectPExecute(
            "INSERT INTO dl_run_events "
            "(run_id, event_type, account_id, character_guid, map_id, instance_id, payload) "
            "VALUES ({}, 'tier1_gear_roll_lost', {}, {}, {}, {}, '{{\\\"chance\\\":30,\\\"gear_rank\\\":{}}}')",
            runId, accountId, guid, run.MapId, run.InstanceId, gearRank);
        return false;
    }

    uint32 itemEntry = 0;
    std::string itemName;
    if (!GetRandomTier1GearForPlayer(player, gearRank, itemEntry, itemName))
    {
        CharacterDatabase.DirectPExecute(
            "UPDATE dl_reward_claims SET status = 'failed', failure_reason = 'no_ranked_tier1_item_for_class' WHERE claim_id = {}",
            claimId);
        player->GetSession()->SendNotification("A Cinderforged gear roll was won, but no class item was configured for rank %u.", gearRank);
        return false;
    }

    bool itemDelivered = false;
    std::string deliveryMethod = "failed";
    if (player->AddItem(itemEntry, 1))
    {
        itemDelivered = true;
        deliveryMethod = "bag";
    }
    else
    {
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        itemDelivered = MailRewardItem(player, trans, itemEntry, 1,
            "Cinderforged Gear Reward",
            "Your bags were full when your capstone gear reward was granted. The Cinderforged item is attached.");
        deliveryMethod = itemDelivered ? "mail" : "failed";
        CharacterDatabase.CommitTransaction(trans);
    }

    std::string escapedDeliveryMethod = deliveryMethod;
    std::string escapedItemName = itemName;
    CharacterDatabase.EscapeString(escapedDeliveryMethod);
    CharacterDatabase.EscapeString(escapedItemName);

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_reward_claim_items "
        "(claim_id, item_entry, quantity, delivery_method, delivered, delivered_at) "
        "VALUES ({}, {}, 1, '{}', {}, {}) "
        "ON DUPLICATE KEY UPDATE quantity = VALUES(quantity), delivery_method = VALUES(delivery_method), "
        "delivered = VALUES(delivered), delivered_at = VALUES(delivered_at)",
        claimId, itemEntry, escapedDeliveryMethod, itemDelivered ? 1 : 0, itemDelivered ? "NOW()" : "NULL");
    CharacterDatabase.DirectPExecute(
        "UPDATE dl_reward_claims SET status = '{}', delivered_at = {}, failure_reason = {} WHERE claim_id = {}",
        itemDelivered ? "delivered" : "failed",
        itemDelivered ? "NOW()" : "NULL",
        itemDelivered ? "NULL" : "'tier1_gear_delivery_failed'",
        claimId);
    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_run_events "
        "(run_id, event_type, account_id, character_guid, map_id, instance_id, payload) "
        "VALUES ({}, 'tier1_gear_awarded', {}, {}, {}, {}, '{{\\\"chance\\\":30,\\\"gear_rank\\\":{},\\\"item_entry\\\":{},\\\"item_name\\\":\\\"{}\\\",\\\"delivery\\\":\\\"{}\\\"}}')",
        runId, accountId, guid, run.MapId, run.InstanceId, gearRank, itemEntry, escapedItemName, escapedDeliveryMethod);

    summary.GearAwarded = itemDelivered;
    summary.GearMailed = deliveryMethod == "mail";
    summary.GearItemEntry = itemEntry;
    summary.GearName = itemName;
    return itemDelivered;
}

bool GrantRunRewards(Player* player, DungeonRun& run, bool chestClaim)
{
    if (!player)
        return false;

    DungeonInfo const* info = GetDungeonInfo(run);
    if (!info)
    {
        player->GetSession()->SendNotification("This reward is not tied to a tracked dungeon run.");
        return false;
    }

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    if (!run.Participants.count(guid))
    {
        player->GetSession()->SendNotification("This reward belongs to the group that ran the dungeon.");
        return false;
    }

    std::vector<RewardComponent> rewards = BuildRewardComponents(player, run, *info);
    RewardGrantSummary summary;
    for (RewardComponent const& reward : rewards)
        ClaimCurrencyReward(player, run, *info, reward, summary);

    if (run.State == RunState::Completed && GetCompletedRunInvalidReason(run).empty())
    {
        ClaimCapstoneKeyReward(player, run, *info, summary);
        ClaimTier1GearRollReward(player, run, *info, summary);
    }

    if (!summary.TotalAmount && !summary.KeyAwarded && !summary.GearRollAttempted)
    {
        if (chestClaim)
            player->GetSession()->SendNotification("You have already claimed this cache.");
        return false;
    }

    uint64 const runId = run.CharacterRunId ? run.CharacterRunId : GenerateRunId(run);
    if (chestClaim)
    {
        run.RewardedPlayers.insert(guid);
        CharacterDatabase.DirectPExecute(
            "UPDATE dl_run_members SET rewarded = 1 WHERE run_id = {} AND character_guid = {}",
            runId, guid);
    }

    int64 const balanceAfter = GetAccountCurrencyBalance(player->GetSession()->GetAccountId(), info->SeasonId, RewardCurrencyKey);
    if (summary.AnyPhysicalItemsMailed)
        player->GetSession()->SendNotification("Your %s balance was updated. Your bags were full, so the physical token was mailed by The Postmaster.", RewardCurrencyName);
    else if (summary.AttemptedPhysicalItem && !summary.AllPhysicalItemsDelivered)
        player->GetSession()->SendNotification("Your %s balance was updated, but one or more physical token items could not be delivered.", RewardCurrencyName);

    if (summary.KeyAwarded)
    {
        if (summary.KeyMailed)
            player->GetSession()->SendNotification("You received %s. Your bags were full, so it was mailed by The Postmaster.", summary.KeyName.c_str());
        else
            player->GetSession()->SendNotification("You received %s.", summary.KeyName.c_str());
    }

    if (summary.GearAwarded)
    {
        if (summary.GearMailed)
            player->GetSession()->SendNotification("Bonus roll: %s dropped. Your bags were full, so it was mailed by The Postmaster.", summary.GearName.c_str());
        else
            player->GetSession()->SendNotification("Bonus roll: %s dropped.", summary.GearName.c_str());
    }
    else if (summary.GearRollAttempted)
        player->GetSession()->SendNotification("Bonus roll: no Cinderforged gear this time.");

    std::ostringstream lootPayload;
    lootPayload << "LOOT|" << summary.TotalAmount << '|' << EscapeAddonField(RewardCurrencyName) << '|' << balanceAfter << '|'
                << (summary.AllPhysicalItemsDelivered ? (summary.AnyPhysicalItemsMailed ? 2 : 1) : 0) << '|'
                << summary.CompletionAmount << '|'
                << summary.FirstClearAmount << '|'
                << summary.CapstoneAmount << '|'
                << summary.PracticeAmount << '|'
                << EscapeAddonField(chestClaim ? "Cinderbound Cache" : "Practice Reward") << '|'
                << EscapeAddonField(summary.KeyName) << '|'
                << summary.KeyTier << '|'
                << (summary.KeyAwarded ? (summary.KeyMailed ? 2 : 1) : 0) << '|'
                << EscapeAddonField(summary.KeyReason) << '|'
                << (summary.GearRollAttempted ? 1 : 0) << '|'
                << (summary.GearAwarded ? 1 : 0) << '|'
                << summary.GearTier << '|'
                << summary.GearItemEntry << '|'
                << EscapeAddonField(summary.GearName) << '|'
                << (summary.GearAwarded ? (summary.GearMailed ? 2 : 1) : 0);
    SendPatchMessage(player, lootPayload.str());
    if (summary.TotalAmount)
        player->GetSession()->SendNotification("You received %u %s.", summary.TotalAmount, RewardCurrencyName);
    return true;
}

void SendPatchState(Player* player, DungeonRun const& run, bool openWindow);
void SendPatchRoleState(Player* player, DungeonRun const& run, bool openWindow);

std::map<uint32, AccountSeasonProgress> CaptureAccountProgressBeforeResult(DungeonRun const& run, DungeonInfo const& info)
{
    std::map<uint32, AccountSeasonProgress> progressByAccount;
    for (DungeonRunMemberSnapshot const& member : GetRunRosterForPersistence(run))
    {
        if (!member.AccountId || progressByAccount.count(member.AccountId))
            continue;

        progressByAccount[member.AccountId] = GetAccountSeasonProgress(member.AccountId, info.SeasonId);
    }

    return progressByAccount;
}

std::string GetPostRunResultLine(DungeonRun const& run, bool valid)
{
    if (run.State == RunState::Completed && valid)
    {
        if (run.Stars >= 3)
            return "Flawless pace. Your group earned a 3-star clear.";
        if (run.Stars >= 2)
            return "Strong clear. Tighten the route to push for 3 stars.";
        return "Clear completed. Push faster next time to improve your rating.";
    }

    if (run.State == RunState::Completed)
        return "The dungeon was finished, but this run did not qualify for leaderboard scoring.";
    if (run.State == RunState::Failed)
        return "The timer expired before every objective was finished.";
    if (run.State == RunState::Abandoned)
        return "The challenge was abandoned before completion.";

    return "Dungeon result recorded.";
}

std::string GetPostRunNextStep(DungeonRun const& run, DungeonInfo const& info, bool valid)
{
    if (run.State == RunState::Completed && valid)
    {
        if (run.Stars >= 3 && run.CapstoneTier < 10)
            return "Open the Cinderbound Cache, equip your upgraded capstone, then try +" + std::to_string(run.CapstoneTier ? run.CapstoneTier + 1 : 1) + ".";
        if (run.Stars >= 1)
            return "Open the Cinderbound Cache, review the League board, and rerun RFC for a faster route.";
        return "Open the Cinderbound Cache, then clean up the route and try again.";
    }

    if (run.State == RunState::Completed && !valid)
    {
        std::string reason = GetCompletedRunInvalidReason(run);
        if (reason.find("creature") != std::string::npos || GetRunCompletionPercent(run) < 100)
            return "You need 100% enemy forces. Clear more trash before finishing the final boss.";
        if (uint32(run.KilledBosses.size()) < uint32(run.RequiredBosses.size()))
            return "Kill every required boss before ending the run.";
        return "Fix the invalid condition, reset the instance, and try another scored RFC run.";
    }

    if (run.State == RunState::Failed)
        return "Lower the capstone if needed, repair, and retry " + info.Name + ".";
    if (run.State == RunState::Abandoned)
        return "Reset the instance and use the Keystone Orb when your group is ready.";

    return "View the League panel for your next seasonal objective.";
}

void SendPostRunResult(DungeonRun const& run, DungeonInfo const& info, std::map<uint32, AccountSeasonProgress> const& beforeProgress)
{
    bool const completed = run.State == RunState::Completed;
    std::string invalidReason = completed ? GetCompletedRunInvalidReason(run) : run.ResultReason;
    bool const valid = completed && invalidReason.empty();
    uint32 const duration = run.EndTime > run.StartTime ? run.EndTime - run.StartTime : 0;
    uint64 const runId = run.CharacterRunId ? run.CharacterRunId : GenerateRunId(run);
    uint32 const score = completed ? run.FinalScore : 0;
    uint32 const stars = completed ? uint32(run.Stars) : 0;
    uint32 const forces = GetDisplayedCreatureKills(run);
    uint32 const forceTarget = GetRunCreatureKillTarget(run);
    uint32 const percent = GetRunCompletionPercent(run);
    std::string resultLine = GetPostRunResultLine(run, valid);
    std::string nextStep = GetPostRunNextStep(run, info, valid);

    ForEachPlayerInRun(run, [&run, &info, &beforeProgress, &invalidReason, valid, duration, runId, score, stars, forces, forceTarget, percent, &resultLine, &nextStep](Player* player)
    {
        if (!player)
            return;

        uint32 const accountId = player->GetSession()->GetAccountId();
        AccountSeasonProgress before;
        auto beforeItr = beforeProgress.find(accountId);
        if (beforeItr != beforeProgress.end())
            before = beforeItr->second;
        else
            before = GetAccountSeasonProgress(accountId, info.SeasonId);

        AccountSeasonProgress const after = GetAccountSeasonProgress(accountId, info.SeasonId);
        uint32 rewardAmount = GetRewardPreviewAmount(player, run, info);
        int64 const currencyBalance = GetAccountCurrencyBalance(accountId, info.SeasonId, RewardCurrencyKey);

        std::ostringstream payload;
        payload << "POST_RUN|"
                << runId << '|'
                << EscapeAddonField(info.Name) << '|'
                << GetRunStateName(run.State) << '|'
                << info.SeasonId << '|'
                << run.CapstoneTier << '|'
                << EscapeAddonField(run.CapstoneDisplayName) << '|'
                << (valid ? 1 : 0) << '|'
                << EscapeAddonField(invalidReason) << '|'
                << stars << '|'
                << score << '|'
                << duration << '|'
                << run.Deaths << '|'
                << run.KilledBosses.size() << '|'
                << run.RequiredBosses.size() << '|'
                << percent << '|'
                << forces << '|'
                << forceTarget << '|'
                << rewardAmount << '|'
                << EscapeAddonField(RewardCurrencyName) << '|'
                << currencyBalance << '|'
                << before.Rating << '|'
                << after.Rating << '|'
                << (after.Rating > before.Rating ? after.Rating - before.Rating : 0) << '|'
                << before.BestScore << '|'
                << after.BestScore << '|'
                << EscapeAddonField(run.ActiveAffixNames) << '|'
                << EscapeAddonField(resultLine) << '|'
                << EscapeAddonField(nextStep);
        SendPatchMessage(player, payload.str());
    });
}

void PrepareChallengeGate(GameObject* gate)
{
    if (!gate)
        return;

    gate->SetGoState(GO_STATE_READY);
    gate->SetFlag(GO_FLAG_NOT_SELECTABLE);
}

GameObject* FindStaticChallengeGate(Map* map, DungeonInfo const& info)
{
    if (!map || map->GetId() != info.MapId)
        return nullptr;

    ObjectGuid::LowType const gateSpawnId = info.Placements.GateSpawnId ? info.Placements.GateSpawnId :
        (info.DungeonId == RfcDungeonId ? RfcChallengeGateSpawnId : 0);
    if (!gateSpawnId)
        return nullptr;

    auto bounds = map->GetGameObjectBySpawnIdStore().equal_range(gateSpawnId);
    for (auto itr = bounds.first; itr != bounds.second; ++itr)
        if (GameObject* gate = itr->second)
            return gate;

    return nullptr;
}

GameObject* FindStaticChallengeKeystone(Map* map, DungeonInfo const& info)
{
    if (!map || map->GetId() != info.MapId)
        return nullptr;

    ObjectGuid::LowType const keystoneSpawnId = info.Placements.KeystoneSpawnId ? info.Placements.KeystoneSpawnId :
        (info.DungeonId == RfcDungeonId ? RfcChallengeKeystoneSpawnId : 0);
    if (!keystoneSpawnId)
        return nullptr;

    auto bounds = map->GetGameObjectBySpawnIdStore().equal_range(keystoneSpawnId);
    for (auto itr = bounds.first; itr != bounds.second; ++itr)
        if (GameObject* keystone = itr->second)
            return keystone;

    return nullptr;
}

std::string GetRunSummary(DungeonRun const& run)
{
    DungeonInfo const* info = GetDungeonInfo(run);
    if (!info)
        return "Dungeon Challenge";

    std::set<ObjectGuid::LowType> currentPlayers = GetCurrentPlayerGuids(run);
    std::ostringstream stream;
    stream << info->Name << " | Ready: " << run.ReadyPlayers.size() << "/" << currentPlayers.size()
           << " | " << GetRoleSummary(run)
           << " | 3/2/1 Star: " << FormatDuration(GetRunThreeStarSeconds(run, *info)) << "/" << FormatDuration(GetRunTwoStarSeconds(run, *info)) << "/" << FormatDuration(GetRunOneStarSeconds(run, *info))
           << " | Enemy Forces: " << GetDisplayedCreatureKills(run) << "/" << GetRunCreatureKillTarget(run)
           << " | Bosses: " << run.KilledBosses.size() << "/" << run.RequiredBosses.size()
           << " | Deaths: " << run.Deaths;

    if (run.CapstoneTier)
        stream << " | Capstone +" << run.CapstoneTier;

    if (run.State == RunState::InProgress)
        stream << " | Score: " << CalculateLiveScore(run, *info);
    else if (run.State == RunState::Completed)
        stream << " | Stars: " << uint32(run.Stars) << " | Score: " << run.FinalScore;
    else if (run.State == RunState::Failed)
        stream << " | Failed: " << (run.ResultReason.empty() ? "failed" : run.ResultReason);
    else if (run.State == RunState::Abandoned)
        stream << " | Abandoned";

    return stream.str();
}

void SendPatchState(Player* player, DungeonRun const& run, bool openWindow)
{
    DungeonInfo const* info = GetDungeonInfo(run);
    if (!info)
        return;

    std::set<ObjectGuid::LowType> currentPlayers = GetCurrentPlayerGuids(run);
    uint32 elapsed = 0;
    uint32 const oneStarSeconds = GetRunOneStarSeconds(run, *info);
    uint32 remaining = oneStarSeconds;
    uint32 liveScore = 0;
    uint32 countdown = 0;

    if (run.State == RunState::InProgress && run.StartTime)
    {
        elapsed = GameTime::GetGameTime() - run.StartTime;
        remaining = elapsed < oneStarSeconds ? oneStarSeconds - elapsed : 0;
        liveScore = CalculateLiveScore(run, *info);
    }
    else if (run.State == RunState::Countdown)
        countdown = run.CountdownEndTime > GameTime::GetGameTime() ? run.CountdownEndTime - GameTime::GetGameTime() : 0;
    else if (run.State == RunState::Completed || run.State == RunState::Failed)
    {
        elapsed = run.EndTime > run.StartTime ? run.EndTime - run.StartTime : 0;
        remaining = 0;
        liveScore = run.FinalScore;
    }

    std::ostringstream payload;
    payload << (openWindow ? "OPEN" : "STATE") << '|'
            << EscapeAddonField(info->Name) << '|'
            << GetRunStateName(run.State) << '|'
            << run.ReadyPlayers.size() << '|'
            << currentPlayers.size() << '|'
            << oneStarSeconds << '|'
            << elapsed << '|'
            << remaining << '|'
            << GetRunCompletionPercent(run) << '|'
            << run.KilledBosses.size() << '|'
            << run.RequiredBosses.size() << '|'
            << run.Deaths << '|'
            << liveScore << '|'
            << countdown << '|'
            << GetDisplayedCreatureKills(run) << '|'
            << GetRunCreatureKillTarget(run) << '|'
            << GetRunThreeStarSeconds(run, *info) << '|'
            << GetRunTwoStarSeconds(run, *info) << '|'
            << oneStarSeconds << '|'
            << uint32(run.Stars) << '|'
            << run.CapstoneTier << '|'
            << run.CapstoneItemEntry << '|'
            << EscapeAddonField(run.CapstoneDisplayName) << '|'
            << run.CapstoneHealthMultiplier << '|'
            << run.CapstoneDamageMultiplier << '|'
            << (run.CapstoneConsumed ? 2 : (run.CapstoneLocked ? 1 : 0)) << '|'
            << (run.CharacterRunId ? run.CharacterRunId : GenerateRunId(run)) << '|'
            << ((run.State == RunState::Completed || run.State == RunState::Failed) ? GetRewardPreviewAmount(player, run, *info) : 0) << '|'
            << EscapeAddonField(run.ResultReason) << '|'
            << EscapeAddonField(run.ActiveAffixNames) << '|'
            << EscapeAddonField(run.ActiveAffixDescriptions) << '|'
            << (run.ReadyPlayers.count(player->GetGUID().GetCounter()) ? 1 : 0);
    SendPatchMessage(player, payload.str());
}

void SendPatchRoleState(Player* player, DungeonRun const& run, bool openWindow)
{
    std::set<ObjectGuid::LowType> currentPlayers = GetCurrentPlayerGuids(run);
    RoleCounts const counts = GetRoleCounts(run, currentPlayers);
    std::string role = player ? GetPlayerRole(run, player->GetGUID().GetCounter()) : "unknown";
    uint32 const allowedMask = player ? GetAllowedRoleMaskForClass(player->GetClass()) : (RoleMaskTank | RoleMaskHealer | RoleMaskDamage);
    bool const canChangeRole = player && run.State == RunState::WaitingReady && (allowedMask != RoleMaskDamage || role == "unknown");

    std::ostringstream payload;
    payload << (openWindow ? "ROLE_OPEN" : "ROLE") << '|'
            << role << '|'
            << counts.Tanks << '|'
            << counts.Healers << '|'
            << counts.Damage << '|'
            << counts.Unknown << '|'
            << currentPlayers.size() << '|'
            << EscapeAddonField(GetRoleSummary(run)) << '|'
            << (canChangeRole ? 1 : 0) << '|'
            << ((allowedMask & RoleMaskTank) ? 1 : 0) << '|'
            << ((allowedMask & RoleMaskHealer) ? 1 : 0) << '|'
            << ((allowedMask & RoleMaskDamage) ? 1 : 0);
    SendPatchMessage(player, payload.str());
}

void BroadcastPatchRoleState(DungeonRun const& run)
{
    ForEachPlayerInRun(run, [&run](Player* player)
    {
        SendPatchRoleState(player, run, false);
    });
}

void BroadcastPatchState(DungeonRun const& run)
{
    ForEachPlayerInRun(run, [&run](Player* player)
    {
        SendPatchState(player, run, false);
        SendPatchRoleState(player, run, false);
    });
}

void CreditDungeonDeath(DungeonRun& run, Player* player, bool force = false)
{
    if (!player || run.State != RunState::InProgress)
        return;

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    uint32 const now = GameTime::GetGameTime();
    auto itr = run.LastDeathCreditTimes.find(guid);
    if (!force && itr != run.LastDeathCreditTimes.end() && itr->second + 5 >= now)
        return;

    run.LastDeathCreditTimes[guid] = now;
    ++run.Deaths;
    SendRunMessage(run, "Dungeon death penalty applied. Deaths: " + std::to_string(run.Deaths) + ".");
    BroadcastPatchState(run);
}

void SendPatchError(Player* player, std::string const& message)
{
    SendPatchMessage(player, "ERROR|" + EscapeAddonField(message));
}

void ShowChallengeMenu(Player* player, ObjectGuid const& guid)
{
    DungeonRun* run = GetRunForPlayer(player);
    if (!run || guid.IsEmpty())
        return;

    ClearGossipMenuFor(player);

    switch (run->State)
    {
        case RunState::WaitingReady:
        {
            uint32 const allowedMask = GetAllowedRoleMaskForClass(player->GetClass());
            std::string currentRole = GetPlayerRole(*run, player->GetGUID().GetCounter());
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Current role: " + std::string(GetRoleDisplayName(currentRole)), GOSSIP_SENDER_MAIN, ActionStatus);
            if (allowedMask & RoleMaskTank)
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Set role: Tank", GOSSIP_SENDER_MAIN, ActionRoleTank);
            if (allowedMask & RoleMaskHealer)
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Set role: Healer", GOSSIP_SENDER_MAIN, ActionRoleHealer);
            if (allowedMask & RoleMaskDamage)
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Set role: DPS", GOSSIP_SENDER_MAIN, ActionRoleDamage);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Ready / Start Challenge", GOSSIP_SENDER_MAIN, ActionReady);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, GetRunSummary(*run), GOSSIP_SENDER_MAIN, ActionStatus);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Abandon this challenge.", GOSSIP_SENDER_MAIN, ActionAbandon);
            break;
        }
        case RunState::Countdown:
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "The gate is opening. Countdown active.", GOSSIP_SENDER_MAIN, ActionStatus);
            break;
        case RunState::InProgress:
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, GetRunSummary(*run), GOSSIP_SENDER_MAIN, ActionStatus);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Abandon this challenge.", GOSSIP_SENDER_MAIN, ActionAbandon);
            break;
        case RunState::Completed:
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, GetRunSummary(*run), GOSSIP_SENDER_MAIN, ActionStatus);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Reset this challenge.", GOSSIP_SENDER_MAIN, ActionReset);
            break;
        case RunState::Failed:
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, GetRunSummary(*run), GOSSIP_SENDER_MAIN, ActionStatus);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Reset this challenge.", GOSSIP_SENDER_MAIN, ActionReset);
            break;
        case RunState::Abandoned:
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "This challenge was abandoned.", GOSSIP_SENDER_MAIN, ActionStatus);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Reset this challenge.", GOSSIP_SENDER_MAIN, ActionReset);
            break;
    }

    AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Close.", GOSSIP_SENDER_MAIN, ActionClose);
    SendGossipMenuFor(player, DungeonChallengeGossipText, guid);
}

void OpenChallengePatchWindow(Player* player, DungeonRun const& run)
{
    if (!player)
        return;

    SendPatchState(player, run, true);
    SendPatchRoleState(player, run, true);
    CloseGossipMenuFor(player);
}

void DespawnGateObjects(DungeonRun& run, bool removeBarrier = true)
{
    if (Creature* controller = GetController(run))
        if (TempSummon* summon = controller->ToTempSummon())
            summon->UnSummon();

    if (GameObject* barrier = GetBarrier(run))
    {
        if (removeBarrier)
        {
            barrier->SetFlag(GO_FLAG_NOT_SELECTABLE);
            barrier->DespawnOrUnsummon();
        }
        else
            PrepareChallengeGate(barrier);
    }

    run.ControllerGuid.Clear();
    run.BarrierGuid.Clear();
    run.BarrierIsStaticSpawn = false;
}

void DespawnManualAbandonDungeonCreatures(DungeonRun& run)
{
    Map* map = sMapMgr->FindMap(run.MapId, run.InstanceId);
    if (!map)
        return;

    std::vector<Creature*> creatures;
    for (auto const& pair : map->GetCreatureBySpawnIdStore())
    {
        Creature* creature = pair.second;
        if (!creature)
            continue;

        if (creature->IsPet() || creature->IsTotem() || creature->IsSummon() || creature->IsTrigger())
            continue;

        creatures.push_back(creature);
    }

    for (Creature* creature : creatures)
    {
        creature->AttackStop();
        creature->CombatStop(true);
        creature->SetVisible(true);
        creature->DespawnOrUnsummon(0s, 24h);
    }
}

void EnsureKeystoneObject(DungeonRun& run, WorldObject* anchor)
{
    if (!run.StagingInitialized || run.State != RunState::WaitingReady)
        return;

    Map* map = sMapMgr->FindMap(run.MapId, run.InstanceId);
    if (!map)
        return;

    DungeonInfo const* info = GetDungeonInfo(run);
    if (!info || !info->Placements.HasKeystone)
        return;

    if (FindStaticChallengeKeystone(map, *info))
    {
        if (GameObject* runtimeKeystone = GetRuntimeKeystone(run))
            runtimeKeystone->DespawnOrUnsummon();

        run.KeystoneGuid.Clear();
        return;
    }

    if (GetRuntimeKeystone(run))
        return;

    if (!anchor || !anchor->IsInWorld())
        anchor = FindRewardChestFallbackAnchor(run);

    if (!anchor || !anchor->IsInWorld())
        return;

    uint32 const keystoneEntry = info->Placements.KeystoneObjectEntry ? info->Placements.KeystoneObjectEntry : GameObjectDungeonChallengeKeystone;
    Position pos(info->Placements.KeystoneX, info->Placements.KeystoneY, info->Placements.KeystoneZ, info->Placements.KeystoneO);
    if (GameObject* keystone = anchor->SummonGameObject(keystoneEntry, pos, QuaternionData(), 2h, GO_SUMMON_TIMED_DESPAWN))
    {
        keystone->SetGoState(GO_STATE_READY);
        run.KeystoneGuid = keystone->GetGUID();
    }
}

void EnsureStagingObjects(DungeonRun& run)
{
    if (!run.StagingInitialized || (run.State != RunState::WaitingReady && run.State != RunState::Countdown))
        return;

    Map* map = sMapMgr->FindMap(run.MapId, run.InstanceId);
    if (!map)
        return;

    DungeonInfo const* info = GetDungeonInfo(run);
    if (!info)
        return;

    if (!GetBarrier(run))
    {
        if (GameObject* staticGate = FindStaticChallengeGate(map, *info))
        {
            PrepareChallengeGate(staticGate);
            run.BarrierGuid = staticGate->GetGUID();
            run.BarrierIsStaticSpawn = true;
            return;
        }

        if (WorldObject* anchor = FindRewardChestFallbackAnchor(run))
        {
            uint32 const gateEntry = info->Placements.GateObjectEntry ? info->Placements.GateObjectEntry : GameObjectFireBarrier;
            Position pos(
                info->Placements.HasGate ? info->Placements.GateX : run.StagingX,
                info->Placements.HasGate ? info->Placements.GateY : run.StagingY,
                info->Placements.HasGate ? info->Placements.GateZ : run.StagingZ,
                info->Placements.HasGate ? info->Placements.GateO : run.StagingO);
            if (GameObject* gate = anchor->SummonGameObject(gateEntry, pos, QuaternionData(), 2h, GO_SUMMON_TIMED_DESPAWN))
            {
                PrepareChallengeGate(gate);
                run.BarrierGuid = gate->GetGUID();
                run.BarrierIsStaticSpawn = false;
                return;
            }
        }
    }

    if (GameObject* barrier = GetBarrier(run))
        PrepareChallengeGate(barrier);
}

void SetupStagingArea(DungeonRun& run, Player* player)
{
    if (!player || run.State != RunState::WaitingReady)
        return;

    if (!run.StagingInitialized)
    {
        DungeonInfo const* info = GetDungeonInfo(run);
        run.StagingInitialized = true;
        if (info && info->Placements.HasStaging)
        {
            run.StagingX = info->Placements.StagingX;
            run.StagingY = info->Placements.StagingY;
            run.StagingZ = info->Placements.StagingZ;
            run.StagingO = info->Placements.StagingO;
        }
        else
        {
            run.StagingX = RfcChallengeStartX;
            run.StagingY = RfcChallengeStartY;
            run.StagingZ = RfcChallengeStartZ;
            run.StagingO = RfcChallengeStartO;
        }
    }

    EnsureKeystoneObject(run, player);

    if (run.CapstoneTier || run.CapstoneItemEntry)
    {
        EnsureStagingObjects(run);
        ApplyPrestartCreatureLock(run);
    }
}

bool IsNearRunStagingPoint(Player* player, DungeonRun const& run)
{
    if (!player || !run.StagingInitialized)
        return true;

    float const dx = player->GetPositionX() - run.StagingX;
    float const dy = player->GetPositionY() - run.StagingY;
    float const dz = player->GetPositionZ() - run.StagingZ;
    return (dx * dx + dy * dy) <= (StagingRadius * StagingRadius) && std::fabs(dz) <= 8.0f;
}

void RecoverPlayerToRunStaging(Player* player, DungeonRun& run)
{
    if (!player || run.State != RunState::WaitingReady)
        return;

    SetupStagingArea(run, player);
    if (IsNearRunStagingPoint(player, run))
        return;

    player->TeleportTo(run.MapId, run.StagingX, run.StagingY, run.StagingZ, run.StagingO, TELE_REVIVE_AT_TELEPORT);
    player->GetSession()->SendNotification("Ragefire Chasm was reset after a restart. You were moved back to the dungeon start.");
}

void AnnounceReadyPrompt(DungeonRun const& run, Player* player)
{
    (void)run;
    (void)player;
}

bool SetPlayerRole(Player* player, std::string const& requestedRole, std::string& error)
{
    DungeonRun* run = GetRunForPlayer(player);
    if (!run)
    {
        error = "You are not in a tracked classic dungeon.";
        return false;
    }

    if (run->State != RunState::WaitingReady)
    {
        error = "Your dungeon role is locked once the countdown begins.";
        return false;
    }

    std::string role = NormalizeRole(requestedRole);
    if (role.empty())
    {
        error = "Choose one role: tank, healer, or dps.";
        return false;
    }

    if (!IsRoleAllowedForClass(player, role))
    {
        error = "That role is not available for your class.";
        return false;
    }

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    run->PlayerRoles[guid] = role;
    run->Participants.insert(guid);
    run->ReadyPlayers.erase(guid);
    SaveCharacterRolePreference(player, role, "manual");
    PSXLoadouts::EnsureDefaultLoadout(player, role, "manual");

    SendRunMessage(*run, player->GetName() + " selected " + GetRoleDisplayName(role) + ". This role will be remembered. " + GetRoleSummary(*run));
    BroadcastPatchRoleState(*run);
    BroadcastPatchState(*run);
    return true;
}

bool ValidateRolesForStart(DungeonRun const& run, std::string& error)
{
    std::set<ObjectGuid::LowType> currentPlayers = GetCurrentPlayerGuids(run);
    if (currentPlayers.empty())
    {
        error = "No players are in the dungeon.";
        return false;
    }

    if (!run.CapstoneTier && !run.CapstoneItemEntry)
        return true;

    bool const testGroup = IsChallengeTestGroup(run, currentPlayers);
    if (currentPlayers.size() > RequiredPartySize)
    {
        error = "Dungeon Challenge groups are limited to five players.";
        return false;
    }

    RoleCounts const counts = GetRoleCounts(run, currentPlayers);
    if (counts.Unknown)
    {
        error = "Every player must select Tank, Healer, or DPS before the ready check can finish.";
        return false;
    }

    for (ObjectGuid::LowType guid : currentPlayers)
    {
        Player* player = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(guid));
        if (!player)
        {
            error = "Every player must be online before the ready check can finish.";
            return false;
        }

        PSXLoadouts::LoadoutInfo loadout;
        std::string loadoutError;
        if (!PSXLoadouts::ValidateDefaultLoadout(player, loadoutError, &loadout))
        {
            error = player->GetName() + ": " + loadoutError;
            return false;
        }

        std::string selectedRole = GetPlayerRole(run, guid);
        if (PSXLoadouts::NormalizeRole(selectedRole) != loadout.Role)
        {
            error = player->GetName() + " selected " + std::string(GetRoleDisplayName(selectedRole)) +
                " but their default loadout is " + PSXLoadouts::RoleDisplayName(loadout.Role) + ".";
            return false;
        }
    }

    if (!testGroup && (counts.Tanks > RequiredTanks || counts.Healers > RequiredHealers || counts.Damage > RequiredDamage))
    {
        error = "Invalid role composition. Maximum: 1 tank, 1 healer, and 3 DPS.";
        return false;
    }

    return true;
}

void ClearSelectedCapstone(DungeonRun& run)
{
    run.CapstoneTier = 0;
    run.CapstoneItemEntry = 0;
    run.CapstoneDisplayName.clear();
    run.CapstoneHealthMultiplier = 1.0f;
    run.CapstoneDamageMultiplier = 1.0f;
    run.CapstoneCreatureKillTarget = 0;
    run.CapstoneThreeStarSeconds = 0;
    run.CapstoneTwoStarSeconds = 0;
    run.CapstoneOneStarSeconds = 0;
    run.ActiveAffixIds.clear();
    run.ActiveAffixNames.clear();
    run.ActiveAffixDescriptions.clear();
    run.LastAffixPulseTime = 0;
    run.NextCinderwakeTime = 0;
    run.NextMoltenCommandTime = 0;
    run.NextMoltenCommandGlowTime = 0;
    run.CapstoneOwnerGuid = 0;
    run.CapstoneLocked = false;
    run.CapstoneConsumed = false;
    run.ScaledCreatureGuids.clear();
    run.AffixEmpoweredCreatureGuids.clear();
}

void ResetRunToWaiting(DungeonRun& run, Player* setupPlayer, bool notify);

bool ResetRunForRetry(Player* player, std::string& error)
{
    DungeonRun* run = GetRunForPlayer(player);
    if (!run)
    {
        error = "You are not in a tracked classic dungeon.";
        return false;
    }

    if (run->State != RunState::Completed && run->State != RunState::Failed && run->State != RunState::Abandoned)
    {
        error = "Only completed, failed, or abandoned challenges can be reset.";
        return false;
    }

    ResetRunToWaiting(*run, player, true);
    return true;
}

void ResetRunToWaiting(DungeonRun& run, Player* setupPlayer, bool notify)
{
    DespawnRewardChest(run);
    DespawnGateObjects(run);
    ClearDungeonTracker(run);
    ClearSelectedCapstone(run);

    run.State = RunState::WaitingReady;
    run.StartTime = 0;
    run.EndTime = 0;
    run.LastAnnounceTime = 0;
    run.CountdownEndTime = 0;
    run.LastCountdownSecond = 0;
    run.Deaths = 0;
    run.FinalScore = 0;
    run.ResultReason.clear();
    run.InvalidReason.clear();
    run.InvalidationAnnounced = false;
    run.CreatureKills = 0;
    run.Stars = 0;
    run.RewardChestPositionSet = false;
    run.CharacterRunId = 0;
    run.KilledBosses.clear();
    run.KilledCreatureGuids.clear();
    run.ScaledCreatureGuids.clear();
    run.AffixEmpoweredCreatureGuids.clear();
    run.PrestartLockedCreatureGuids.clear();
    run.ReadyPlayers.clear();
    run.Participants.clear();
    run.RewardedPlayers.clear();
    run.RosterSnapshot.clear();
    run.PendingMenuOpenTimes.clear();
    run.LastDeathCreditTimes.clear();
    run.StartingGroupGuids.clear();
    run.LastFairPlayPositions.clear();
    run.LastFairPlaySampleTimes.clear();
    run.OutcomePersisted = false;

    if (setupPlayer)
        SetupStagingArea(run, setupPlayer);

    if (notify)
    {
        SendRunMessage(run, "Dungeon challenge reset. Select roles, insert a capstone if desired, and ready up.");
        BroadcastPatchState(run);
    }
}

void AutoResetEmptyAbandonedRunsForPlayer(Player* player, bool playerIsLeavingWorld = false)
{
    if (!player)
        return;

    ObjectGuid::LowType const playerGuid = player->GetGUID().GetCounter();
    Map* currentMap = player->GetMap();
    for (auto& pair : Runs)
    {
        DungeonRun& run = pair.second;
        if (run.State != RunState::Abandoned)
            continue;

        if (!run.Participants.count(playerGuid) && !run.PlayerRoles.count(playerGuid) && run.CapstoneOwnerGuid != playerGuid)
            continue;

        if (!playerIsLeavingWorld && currentMap && currentMap->GetId() == run.MapId && currentMap->GetInstanceId() == run.InstanceId)
            continue;

        if (HasPlayersInRun(run, playerGuid))
            continue;

        ResetRunToWaiting(run, nullptr, false);
    }
}

void ConfigureRunAffixes(DungeonRun& run, DungeonInfo const& info);

bool SelectCapstone(Player* player, uint32 itemEntry, std::string& error)
{
    if (!player)
    {
        error = "No player was available for capstone selection.";
        return false;
    }

    DungeonRun* run = GetRunForPlayer(player);
    if (!run || run->State != RunState::WaitingReady)
    {
        error = "Capstones can only be inserted before the dungeon countdown starts.";
        return false;
    }

    DungeonInfo const* info = GetDungeonInfo(*run);
    if (!info)
    {
        error = "This run is not tied to a tracked dungeon.";
        return false;
    }

    auto itr = CapstonesByItemEntry.find(itemEntry);
    if (itr == CapstonesByItemEntry.end() || itr->second.DungeonId != info->DungeonId)
    {
        error = "That item is not a valid capstone for this dungeon.";
        return false;
    }

    if (!player->HasItemCount(itemEntry, 1, false))
    {
        error = "You must have that capstone in your bags to insert it.";
        return false;
    }

    CapstoneInfo const& capstone = itr->second;
    if (!IsChallengeTestPlayer(player))
    {
        uint32 const accountId = player->GetSession()->GetAccountId();
        AccountSeasonProgress const progress = GetAccountSeasonProgress(accountId, info->SeasonId);
        uint32 const currentLeagueId = std::max<uint32>(1, progress.CurrentLeagueId);

        if (capstone.Tier > 1 && !HasAccountCapstoneTierClear(accountId, info->SeasonId, currentLeagueId, info->DungeonId, capstone.Tier - 1))
        {
            error = "Clear the previous capstone tier on this account before inserting " + capstone.DisplayName + ".";
            return false;
        }

        LeagueUnlockRule rule;
        if (GetNextLeagueUnlockRule(info->SeasonId, currentLeagueId, rule) && capstone.Tier >= rule.RequiredCapstoneTier)
        {
            uint32 const coreClears = GetAccountLeagueCoreClears(accountId, info->SeasonId, currentLeagueId);
            uint32 const rating = GetAccountLeagueRating(accountId, info->SeasonId, currentLeagueId);
            if (coreClears < rule.RequiredCoreClears || rating < rule.RequiredRating)
            {
                error = "This league gate requires " + std::to_string(rule.RequiredCoreClears) + " core clears and " +
                    std::to_string(rule.RequiredRating) + " rating before attempting " + capstone.DisplayName + ".";
                return false;
            }
        }
    }

    run->CapstoneTier = capstone.Tier;
    run->CapstoneItemEntry = capstone.ItemEntry;
    run->CapstoneDisplayName = capstone.DisplayName;
    run->CapstoneHealthMultiplier = capstone.HealthMultiplier;
    run->CapstoneDamageMultiplier = capstone.DamageMultiplier;
    run->CapstoneCreatureKillTarget = capstone.CreatureKillTarget;
    run->CapstoneThreeStarSeconds = capstone.ThreeStarSeconds;
    run->CapstoneTwoStarSeconds = capstone.TwoStarSeconds;
    run->CapstoneOneStarSeconds = capstone.OneStarSeconds;
    run->CapstoneOwnerGuid = player->GetGUID().GetCounter();
    run->CapstoneLocked = false;
    run->CapstoneConsumed = false;
    run->ScaledCreatureGuids.clear();
    run->AffixEmpoweredCreatureGuids.clear();
    run->ReadyPlayers.clear();
    ConfigureRunAffixes(*run, *info);

    SendRunMessage(*run, player->GetName() + " inserted " + capstone.DisplayName +
        (run->ActiveAffixNames.empty() ? std::string(".") : ". Active affixes: " + run->ActiveAffixNames + ".") +
        " Ready check reset.");
    BroadcastPatchState(*run);
    return true;
}

bool ClearCapstone(Player* player, std::string& error)
{
    DungeonRun* run = GetRunForPlayer(player);
    if (!run || run->State != RunState::WaitingReady)
    {
        error = "Capstones can only be removed before the dungeon countdown starts.";
        return false;
    }

    if (!run->CapstoneItemEntry)
    {
        error = "There is no capstone inserted.";
        return false;
    }

    ClearSelectedCapstone(*run);
    run->ReadyPlayers.clear();
    SendRunMessage(*run, player->GetName() + " removed the capstone. Ready check reset.");
    BroadcastPatchState(*run);
    return true;
}

Player* FindCapstoneOwner(DungeonRun const& run)
{
    Player* owner = nullptr;
    ForEachPlayerInRun(run, [&run, &owner](Player* player)
    {
        if (!owner && player && player->GetGUID().GetCounter() == run.CapstoneOwnerGuid)
            owner = player;
    });

    return owner;
}

bool ConsumeSelectedCapstone(DungeonRun& run)
{
    if (!run.CapstoneItemEntry || run.CapstoneConsumed)
        return true;

    DungeonInfo const* info = GetDungeonInfo(run);
    if (!info)
        return false;

    Player* owner = FindCapstoneOwner(run);
    if (!owner)
    {
        SendRunMessage(run, "The inserted capstone owner is no longer in the instance. Ready check reset.");
        run.ReadyPlayers.clear();
        run.CapstoneLocked = false;
        return false;
    }

    if (!owner->HasItemCount(run.CapstoneItemEntry, 1, false))
    {
        SendRunMessage(run, owner->GetName() + " no longer has the inserted capstone. Ready check reset.");
        run.ReadyPlayers.clear();
        run.CapstoneLocked = false;
        return false;
    }

    if (!RecordPendingCapstoneRefund(run, *info, owner))
    {
        SendRunMessage(run, "The capstone refund ledger is not available. Ready check reset so the key cannot be lost.");
        run.ReadyPlayers.clear();
        run.CapstoneLocked = false;
        return false;
    }

    owner->DestroyItemCount(run.CapstoneItemEntry, 1, true, false);
    run.CapstoneConsumed = true;
    run.CapstoneLocked = true;
    return true;
}

bool CountsForCapstoneScaling(Creature const* creature)
{
    return CountsForCreatureProgress(creature) && creature->IsAlive();
}

bool CountsForSummonCapstoneScaling(Creature const* creature)
{
    return creature && creature->IsAlive() && creature->IsSummon() && !creature->IsPet() && !creature->IsTotem() && !creature->IsCritter() && !creature->IsTrigger();
}

void ScaleCreatureForCapstone(Creature* creature, DungeonRun& run)
{
    if (!creature || !run.CapstoneTier)
        return;

    ObjectGuid::LowType const guid = creature->GetGUID().GetCounter();
    if (!run.ScaledCreatureGuids.insert(guid).second)
        return;

    float healthMultiplier = run.CapstoneHealthMultiplier;
    float damageMultiplier = run.CapstoneDamageMultiplier;
    for (uint32 affixId : run.ActiveAffixIds)
    {
        auto itr = AffixesById.find(affixId);
        if (itr == AffixesById.end())
            continue;

        healthMultiplier *= itr->second.HealthMultiplier;
        damageMultiplier *= itr->second.DamageMultiplier;
    }

    uint32 const oldMaxHealth = std::max<uint32>(1, creature->GetMaxHealth());
    uint32 const oldHealth = std::max<uint32>(1, creature->GetHealth());
    uint32 const newMaxHealth = std::max<uint32>(1, uint32(std::round(float(oldMaxHealth) * healthMultiplier)));
    uint32 const newHealth = std::max<uint32>(1, uint32(std::round(float(oldHealth) * float(newMaxHealth) / float(oldMaxHealth))));

    creature->SetMaxHealth(newMaxHealth);
    creature->SetHealth(std::min<uint32>(newHealth, newMaxHealth));

    WeaponAttackType const attacks[] = { BASE_ATTACK, OFF_ATTACK, RANGED_ATTACK };
    for (WeaponAttackType attack : attacks)
    {
        creature->SetBaseWeaponDamage(attack, MINDAMAGE, creature->GetWeaponDamageRange(attack, MINDAMAGE) * damageMultiplier);
        creature->SetBaseWeaponDamage(attack, MAXDAMAGE, creature->GetWeaponDamageRange(attack, MAXDAMAGE) * damageMultiplier);
        creature->UpdateDamagePhysical(attack);
    }
}

void ApplyCapstoneScaling(DungeonRun& run)
{
    if (!run.CapstoneTier || !run.CapstoneConsumed)
        return;

    Map* map = sMapMgr->FindMap(run.MapId, run.InstanceId);
    if (!map)
        return;

    for (auto const& pair : map->GetCreatureBySpawnIdStore())
        if (Creature* creature = pair.second)
            if (CountsForCapstoneScaling(creature))
                ScaleCreatureForCapstone(creature, run);
}

bool ScaleDungeonChallengeSummonInternal(Creature* creature)
{
    if (!CountsForSummonCapstoneScaling(creature))
        return false;

    DungeonRun* run = GetRunForMap(creature->GetMap());
    if (!run || run->State != RunState::InProgress || !run->CapstoneTier || !run->CapstoneConsumed)
        return false;

    ScaleCreatureForCapstone(creature, *run);
    return true;
}

std::vector<Player*> GetPlayersNear(WorldObject const* source, DungeonRun const& run, float distance)
{
    std::vector<Player*> players;
    if (!source)
        return players;

    ForEachPlayerInRun(run, [&players, source, distance](Player* player)
    {
        if (player && player->IsAlive() && player->IsInWorld() && player->IsWithinDistInMap(source, distance))
            players.push_back(player);
    });

    return players;
}

bool ShouldShowAffixIndicators(DungeonRun const& run)
{
    return run.State == RunState::WaitingReady || run.State == RunState::Countdown || run.State == RunState::InProgress;
}

void SetAffixIndicatorAura(Unit* target, uint32 spellId, bool shouldHave)
{
    if (!target || !spellId)
        return;

    if (shouldHave)
    {
        if (target->IsAlive() && !target->HasAura(spellId))
            target->CastSpell(target, spellId, true);
        return;
    }

    if (target->HasAura(spellId))
        target->RemoveAurasDueToSpell(spellId);
}

AffixInfo const* GetAffixInfo(uint32 affixId)
{
    auto itr = AffixesById.find(affixId);
    return itr != AffixesById.end() ? &itr->second : nullptr;
}

uint32 GetAffixSpellId(uint32 affixId, uint32 fallback)
{
    if (AffixInfo const* affix = GetAffixInfo(affixId))
        if (affix->SpellId)
            return affix->SpellId;

    return fallback;
}

uint32 GetAffixVisualSpellId(uint32 affixId, uint32 fallback)
{
    if (AffixInfo const* affix = GetAffixInfo(affixId))
        if (affix->VisualSpellId)
            return affix->VisualSpellId;

    return fallback;
}

void CastAffixVisual(Unit* target, uint32 spellId)
{
    if (target && target->IsAlive() && spellId)
        target->CastSpell(target, spellId, true);
}

uint32 ScaleAffixDamage(DungeonRun const& run, uint32 baseDamage, uint32 perTierDamage, uint32 minimumTier = 0)
{
    uint32 const tier = std::min<uint32>(10, std::max(run.CapstoneTier, minimumTier));
    return baseDamage + perTierDamage * tier;
}

uint32 GetCinderwakeDamage(DungeonRun const& run)
{
    return ScaleAffixDamage(run, 260, 45, 2);
}

uint32 GetMoltenCommandPulseDamage(DungeonRun const& run)
{
    return ScaleAffixDamage(run, 360, 55, 4);
}

void UpdateAffixIndicators(DungeonRun& run, uint32 now)
{
    if (now < run.NextAffixIndicatorRefreshTime)
        return;

    run.NextAffixIndicatorRefreshTime = now + 2;

    bool const showIndicators = ShouldShowAffixIndicators(run);
    bool const cinderwakeActive = showIndicators && IsAffixActive(run, AffixCinderwakeId);
    bool const moltenCommandActive = showIndicators && IsAffixActive(run, AffixMoltenCommandId);
    uint32 const cinderwakeSpellId = GetAffixSpellId(AffixCinderwakeId, SpellCinderwake);
    uint32 const moltenCommandSpellId = GetAffixSpellId(AffixMoltenCommandId, SpellMoltenCommand);

    ForEachPlayerInRun(run, [cinderwakeActive, moltenCommandActive, cinderwakeSpellId, moltenCommandSpellId](Player* player)
    {
        SetAffixIndicatorAura(player, cinderwakeSpellId, cinderwakeActive);
        SetAffixIndicatorAura(player, moltenCommandSpellId, moltenCommandActive);
    });

    Map* map = sMapMgr->FindMap(run.MapId, run.InstanceId);
    if (!map)
        return;

    for (auto const& pair : map->GetCreatureBySpawnIdStore())
    {
        Creature* creature = pair.second;
        if (!creature)
            continue;

        bool const boss = run.RequiredBosses.count(creature->GetEntry()) != 0;
        bool const cinderCarrier = cinderwakeActive && !boss && GetCreatureEnemyForceValue(run, creature) > 0;
        bool const moltenCarrier = moltenCommandActive && (boss || run.AffixEmpoweredCreatureGuids.count(creature->GetGUID().GetCounter()));

        SetAffixIndicatorAura(creature, cinderwakeSpellId, cinderCarrier);
        SetAffixIndicatorAura(creature, moltenCommandSpellId, moltenCarrier);
    }
}

void TriggerCinderwake(DungeonRun& run, Creature* killed)
{
    if (!killed || !IsAffixActive(run, AffixCinderwakeId) || run.RequiredBosses.count(killed->GetEntry()))
        return;

    uint32 const now = GameTime::GetGameTime();
    if (now < run.NextCinderwakeTime)
        return;

    std::vector<Player*> nearbyPlayers = GetPlayersNear(killed, run, 80.0f);
    if (nearbyPlayers.empty())
        return;

    Player* target = nearbyPlayers[urand(0, uint32(nearbyPlayers.size() - 1))];
    uint32 const cinderwakeVisual = GetAffixVisualSpellId(AffixCinderwakeId, SpellAffixFireVisual);
    CastAffixVisual(target, cinderwakeVisual);
    CastAffixVisual(target, SpellAffixCinderwakeImpactVisual);
    for (Player* player : GetPlayersNear(target, run, 8.0f))
    {
        if (!player)
            continue;

        CastAffixVisual(player, cinderwakeVisual);
        Unit::DealDamage(target, player, GetCinderwakeDamage(run), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE, nullptr, false);
    }
    run.NextCinderwakeTime = now + 3;

    if (run.LastAffixPulseTime + 8 <= now)
    {
        run.LastAffixPulseTime = now;
        SendRunMessage(run, "Affix: Cinderwake erupts under " + target->GetName() + ". Spread out to avoid the splash.");
    }
}

void EmpowerMoltenCommandCreature(DungeonRun& run, Creature* creature)
{
    if (!creature || !creature->IsAlive())
        return;

    if (!run.AffixEmpoweredCreatureGuids.insert(creature->GetGUID().GetCounter()).second)
        return;

    uint32 const oldMaxHealth = std::max<uint32>(1, creature->GetMaxHealth());
    uint32 const oldHealth = std::max<uint32>(1, creature->GetHealth());
    uint32 const newMaxHealth = std::max<uint32>(1, uint32(std::round(float(oldMaxHealth) * 1.18f)));
    uint32 const newHealth = std::max<uint32>(1, uint32(std::round(float(oldHealth) * float(newMaxHealth) / float(oldMaxHealth))));
    creature->SetMaxHealth(newMaxHealth);
    creature->SetHealth(std::min<uint32>(newHealth, newMaxHealth));

    WeaponAttackType const attacks[] = { BASE_ATTACK, OFF_ATTACK, RANGED_ATTACK };
    for (WeaponAttackType attack : attacks)
    {
        creature->SetBaseWeaponDamage(attack, MINDAMAGE, creature->GetWeaponDamageRange(attack, MINDAMAGE) * 1.12f);
        creature->SetBaseWeaponDamage(attack, MAXDAMAGE, creature->GetWeaponDamageRange(attack, MAXDAMAGE) * 1.12f);
        creature->UpdateDamagePhysical(attack);
    }

    CastAffixVisual(creature, GetAffixVisualSpellId(AffixMoltenCommandId, SpellAffixMoltenVisual));
    CastAffixVisual(creature, SpellAffixMoltenCommandPulseVisual);
    SetAffixIndicatorAura(creature, GetAffixSpellId(AffixMoltenCommandId, SpellMoltenCommand), true);
}

void UpdateMoltenCommand(DungeonRun& run, uint32 now)
{
    if (!IsAffixActive(run, AffixMoltenCommandId))
        return;

    Map* map = sMapMgr->FindMap(run.MapId, run.InstanceId);
    if (!map)
        return;

    Creature* activeBoss = nullptr;
    for (auto const& pair : map->GetCreatureBySpawnIdStore())
    {
        Creature* creature = pair.second;
        if (!creature || !creature->IsAlive() || !run.RequiredBosses.count(creature->GetEntry()) || !creature->IsInCombat())
            continue;

        activeBoss = creature;
        break;
    }

    if (!activeBoss)
        return;

    std::vector<Creature*> nearbyEnemies;
    for (auto const& pair : map->GetCreatureBySpawnIdStore())
    {
        Creature* creature = pair.second;
        if (!creature || creature == activeBoss || GetCreatureEnemyForceValue(run, creature) == 0 || run.RequiredBosses.count(creature->GetEntry()))
            continue;

        if (!creature->IsWithinDistInMap(activeBoss, 45.0f))
            continue;

        nearbyEnemies.push_back(creature);
    }

    if (now >= run.NextMoltenCommandGlowTime)
    {
        uint32 const moltenCommandSpellId = GetAffixSpellId(AffixMoltenCommandId, SpellMoltenCommand);
        uint32 const moltenCommandVisual = GetAffixVisualSpellId(AffixMoltenCommandId, SpellAffixMoltenVisual);
        SetAffixIndicatorAura(activeBoss, moltenCommandSpellId, true);
        CastAffixVisual(activeBoss, moltenCommandVisual);
        for (Creature* creature : nearbyEnemies)
        {
            if (run.AffixEmpoweredCreatureGuids.count(creature->GetGUID().GetCounter()))
            {
                SetAffixIndicatorAura(creature, moltenCommandSpellId, true);
                CastAffixVisual(creature, moltenCommandVisual);
            }
        }

        run.NextMoltenCommandGlowTime = now + 5;
    }

    if (now < run.NextMoltenCommandTime)
        return;

    uint32 const moltenCommandVisual = GetAffixVisualSpellId(AffixMoltenCommandId, SpellAffixMoltenVisual);
    CastAffixVisual(activeBoss, moltenCommandVisual);
    CastAffixVisual(activeBoss, SpellAffixMoltenCommandPulseVisual);

    uint32 empowered = 0;
    for (Creature* creature : nearbyEnemies)
    {
        EmpowerMoltenCommandCreature(run, creature);
        ++empowered;
        if (empowered >= 5)
            break;
    }

    for (Player* player : GetPlayersNear(activeBoss, run, 45.0f))
    {
        CastAffixVisual(player, SpellAffixMoltenCommandImpactVisual);
        Unit::DealDamage(activeBoss, player, GetMoltenCommandPulseDamage(run), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE, nullptr, false);
    }

    SendRunMessage(run, "Affix: Molten Command empowers nearby enemies.");
    run.NextMoltenCommandTime = now + 18;
}

void StartRunNow(DungeonRun& run);

void StartCountdown(DungeonRun& run)
{
    if (run.State != RunState::WaitingReady)
        return;

    std::string error;
    if (!ValidateRolesForStart(run, error))
    {
        SendRunMessage(run, error);
        BroadcastPatchState(run);
        return;
    }

    if (!run.CapstoneTier && !run.CapstoneItemEntry)
    {
        StartRunNow(run);
        return;
    }

    run.State = RunState::Countdown;
    run.CapstoneLocked = run.CapstoneItemEntry != 0;
    run.CountdownEndTime = GameTime::GetGameTime() + CountdownSeconds;
    run.LastCountdownSecond = CountdownSeconds + 1;

    SendRunMessage(run, "Everyone is ready. The fire gate opens in " + std::to_string(CountdownSeconds) + " seconds.");
    BroadcastPatchState(run);
}

void StartRunNow(DungeonRun& run)
{
    if (run.State != RunState::Countdown && run.State != RunState::WaitingReady)
        return;

    std::set<ObjectGuid::LowType> currentPlayers = GetCurrentPlayerGuids(run);
    if (currentPlayers.empty())
        return;

    for (ObjectGuid::LowType guid : currentPlayers)
        if (!run.ReadyPlayers.count(guid))
            return;

    std::string error;
    if (!ValidateRolesForStart(run, error))
    {
        run.State = RunState::WaitingReady;
        run.CountdownEndTime = 0;
        run.LastCountdownSecond = 0;
        run.CapstoneLocked = false;
        SendRunMessage(run, error + " Ready check reset.");
        BroadcastPatchState(run);
        return;
    }

    uint32 const startTime = GameTime::GetGameTime();
    run.StartTime = startTime;
    if (!run.CharacterRunId)
        run.CharacterRunId = GenerateRunId(run);

    if (!ConsumeSelectedCapstone(run))
    {
        run.State = RunState::WaitingReady;
        run.CountdownEndTime = 0;
        run.LastCountdownSecond = 0;
        run.StartTime = 0;
        run.CharacterRunId = 0;
        BroadcastPatchState(run);
        return;
    }

    run.State = RunState::InProgress;
    run.LastAnnounceTime = run.StartTime;
    run.ResultReason.clear();
    run.InvalidReason.clear();
    run.InvalidationAnnounced = false;
    run.RewardChestPositionSet = false;
    run.RewardedPlayers.clear();
    run.AffixEmpoweredCreatureGuids.clear();
    run.LockedGearHashes.clear();
    DespawnRewardChest(run);
    run.Participants.insert(currentPlayers.begin(), currentPlayers.end());
    SnapshotRunRoster(run);
    SnapshotRunFairPlayState(run);
    run.PendingMenuOpenTimes.clear();
    if (DungeonInfo const* info = GetDungeonInfo(run))
        ConfigureRunAffixes(run, *info);
    DespawnGateObjects(run);
    ReleasePrestartCreatureLock(run);
    ApplyCapstoneScaling(run);

    if (DungeonInfo const* info = GetDungeonInfo(run))
    {
        CheckpointActiveRun(run, *info, true);
        ClearDungeonTracker(run);
        if (run.CapstoneTier)
            SendRunMessage(run, "Dungeon timer started: " + info->Name + ". Star times: 3-star " +
                FormatDuration(GetRunThreeStarSeconds(run, *info)) + ", 2-star " + FormatDuration(GetRunTwoStarSeconds(run, *info)) +
                ", 1-star " + FormatDuration(GetRunOneStarSeconds(run, *info)) +
                ". Capstone +" + std::to_string(run.CapstoneTier) + " active." +
                (run.ActiveAffixNames.empty() ? std::string() : " Affixes: " + run.ActiveAffixNames + "."));
        else
            SendRunMessage(run, info->Name + " core run started. Defeat every boss to earn badges and your first capstone key.");
        BroadcastPatchState(run);
    }
}

void TryStartRun(DungeonRun& run)
{
    if (run.State != RunState::WaitingReady)
        return;

    std::set<ObjectGuid::LowType> currentPlayers = GetCurrentPlayerGuids(run);
    if (currentPlayers.empty())
        return;

    for (ObjectGuid::LowType guid : currentPlayers)
        if (!run.ReadyPlayers.count(guid))
            return;

    StartCountdown(run);
}

void FailRun(DungeonRun& run, char const* failureReason = "timer_expired");

void CompleteRun(DungeonRun& run, WorldObject* rewardAnchor = nullptr)
{
    if (run.State != RunState::InProgress)
        return;

    DungeonInfo const* info = GetDungeonInfo(run);
    if (!info)
        return;

    uint32 const elapsed = GameTime::GetGameTime() > run.StartTime ? GameTime::GetGameTime() - run.StartTime : 0;
    uint8 const stars = CalculateRunStars(run, elapsed, *info);
    if (!HasCompletedDungeonObjectives(run))
    {
        FailRun(run, "objectives_incomplete");
        return;
    }

    if (run.CapstoneTier && !stars)
    {
        FailRun(run, "timer_expired");
        return;
    }

    run.State = RunState::Completed;
    run.EndTime = GameTime::GetGameTime();
    run.Stars = stars;
    run.FinalScore = CalculateScore(run, *info);
    if (!run.CharacterRunId)
        run.CharacterRunId = GenerateRunId(run);
    run.ResultReason.clear();
    ReleasePrestartCreatureLock(run);

    std::map<uint32, AccountSeasonProgress> const beforeProgress = CaptureAccountProgressBeforeResult(run, *info);
    PersistRun(run, *info, RunState::Completed);
    CloseActiveRun(run, "completed");
    ResolvePendingCapstoneRefund(run, GetCompletedRunInvalidReason(run).empty() ? "completed" : "invalid_completed");
    GrantCompletionCapstoneKeys(run, *info);
    if (run.CapstoneTier)
        SpawnRewardChest(run, rewardAnchor);

    if (run.CapstoneTier)
        SendRunMessage(run, "Dungeon complete! Time: " + FormatDuration(run.EndTime - run.StartTime) +
            ". Stars: " + std::to_string(uint32(run.Stars)) + ". Deaths: " + std::to_string(run.Deaths) + ". Score: " + std::to_string(run.FinalScore) +
            ". A Cinderbound Cache appeared. Open it to claim your rewards.");
    else
        SendRunMessage(run, "Ragefire Chasm core clear complete. Your first capstone key dropped from the final boss.");
    BroadcastPatchState(run);
    SendPostRunResult(run, *info, beforeProgress);
    ClearDungeonTracker(run);
}

void FailRun(DungeonRun& run, char const* failureReason)
{
    if (run.State != RunState::InProgress)
        return;

    DungeonInfo const* info = GetDungeonInfo(run);
    if (!info)
        return;

    run.State = RunState::Failed;
    run.EndTime = GameTime::GetGameTime();
    run.Stars = 0;
    run.FinalScore = 0;
    run.ResultReason = failureReason ? failureReason : "failed";
    if (!run.CharacterRunId)
        run.CharacterRunId = GenerateRunId(run);
    ReleasePrestartCreatureLock(run);
    ForEachPlayerInRun(run, [&run](Player* player)
    {
        if (player)
            run.Participants.insert(player->GetGUID().GetCounter());
    });

    std::map<uint32, AccountSeasonProgress> const beforeProgress = CaptureAccountProgressBeforeResult(run, *info);
    PersistRun(run, *info, RunState::Failed, run.ResultReason);
    CloseActiveRun(run, "failed");
    DepleteCapstoneForRunFailure(run, *info, run.ResultReason.c_str());
    ForEachPlayerInRun(run, [&run](Player* player)
    {
        GrantRunRewards(player, run, false);
    });

    std::string message = run.ResultReason == "timer_expired"
        ? "Dungeon failed. The 1-star timer expired before the creature bar reached 100% and all bosses were defeated. Practice rewards were granted."
        : "Dungeon failed before every required objective was complete. Practice rewards were granted.";
    SendRunMessage(run, message);
    BroadcastPatchState(run);
    SendPostRunResult(run, *info, beforeProgress);
    ClearDungeonTracker(run);
}

bool MarkPlayerReady(Player* player, std::string& error)
{
    DungeonRun* run = GetRunForPlayer(player);

    if (!run || run->State != RunState::WaitingReady)
    {
        error = "There is no pending dungeon timer for you to ready.";
        return false;
    }

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    ApplySavedCharacterRole(player, *run);
    if (GetPlayerRole(*run, guid) == "unknown")
    {
        error = "Select Tank, Healer, or DPS before readying.";
        SendPatchState(player, *run, true);
        SendPatchRoleState(player, *run, true);
        return false;
    }

    std::set<ObjectGuid::LowType> currentPlayers = GetCurrentPlayerGuids(*run);
    if (currentPlayers.size() > RequiredPartySize)
    {
        error = "Dungeon Challenge groups are limited to five players.";
        return false;
    }

    RoleCounts const counts = GetRoleCounts(*run, currentPlayers);
    bool const testGroup = IsChallengeTestGroup(*run, currentPlayers);
    if (!testGroup && (counts.Tanks > RequiredTanks || counts.Healers > RequiredHealers || counts.Damage > RequiredDamage))
    {
        error = "Too many players selected the same role. Required: 1 tank, 1 healer, and 3 DPS.";
        return false;
    }

    run->ReadyPlayers.insert(guid);
    run->Participants.insert(guid);

    SendRunMessage(*run, player->GetName() + " is ready. Ready: " +
        std::to_string(run->ReadyPlayers.size()) + "/" + std::to_string(currentPlayers.size()) + ".");

    TryStartRun(*run);
    BroadcastPatchState(*run);
    return true;
}

bool SendStatus(Player* player, ChatHandler* handler = nullptr)
{
    DungeonRun* run = GetRunForPlayer(player);

    if (!run)
    {
        if (handler)
            handler->SendSysMessage("You are not in a tracked classic dungeon.");

        return false;
    }

    DungeonInfo const* info = GetDungeonInfo(*run);
    if (!info)
        return false;

    if (!handler)
        return true;

    switch (run->State)
    {
        case RunState::WaitingReady:
        {
            std::set<ObjectGuid::LowType> currentPlayers = GetCurrentPlayerGuids(*run);
            handler->PSendSysMessage("%s is waiting to start. Ready: %u/%u. %s. Use .dungeon role tank|healer|dps, then .dungeon ready.",
                info->Name.c_str(), uint32(run->ReadyPlayers.size()), uint32(currentPlayers.size()), GetRoleSummary(*run).c_str());
            break;
        }
        case RunState::Countdown:
            handler->PSendSysMessage("%s gate opens in %u seconds. Ready: %u/%u. %s.",
                info->Name.c_str(), run->CountdownEndTime > GameTime::GetGameTime() ? run->CountdownEndTime - GameTime::GetGameTime() : 0,
                uint32(run->ReadyPlayers.size()), uint32(GetCurrentPlayerGuids(*run).size()), GetRoleSummary(*run).c_str());
            break;
        case RunState::InProgress:
        {
            uint32 const elapsed = GameTime::GetGameTime() - run->StartTime;
            handler->PSendSysMessage("%s timer: %s elapsed. Creatures: %u/%u (%u%%). Bosses: %u/%u. Stars now: %u. Deaths: %u.",
                info->Name.c_str(), FormatDuration(elapsed).c_str(), GetDisplayedCreatureKills(*run), GetRunCreatureKillTarget(*run), GetRunCompletionPercent(*run),
                uint32(run->KilledBosses.size()), uint32(run->RequiredBosses.size()), uint32(CalculateRunStars(*run, elapsed, *info)), run->Deaths);
            break;
        }
        case RunState::Completed:
            handler->PSendSysMessage("%s complete. Time: %s. Stars: %u. Deaths: %u. Score: %u.",
                info->Name.c_str(), FormatDuration(run->EndTime - run->StartTime).c_str(), uint32(run->Stars), run->Deaths, run->FinalScore);
            break;
        case RunState::Failed:
            handler->PSendSysMessage("%s failed. Time: %s. Creatures: %u/%u. Bosses: %u/%u. No stars or points awarded.",
                info->Name.c_str(), FormatDuration(run->EndTime - run->StartTime).c_str(), GetDisplayedCreatureKills(*run), GetRunCreatureKillTarget(*run),
                uint32(run->KilledBosses.size()), uint32(run->RequiredBosses.size()));
            break;
        case RunState::Abandoned:
            handler->PSendSysMessage("%s run was abandoned.", info->Name.c_str());
            break;
    }

    return true;
}

bool AbandonRun(Player* player, std::string& error)
{
    DungeonRun* run = GetRunForPlayer(player);

    if (!run || (run->State != RunState::WaitingReady && run->State != RunState::Countdown && run->State != RunState::InProgress))
    {
        error = "There is no active dungeon run to abandon.";
        return false;
    }

    uint32 const now = GameTime::GetGameTime();
    if (!run->StartTime)
        run->StartTime = now;

    run->EndTime = now;
    run->Stars = 0;
    run->FinalScore = 0;
    run->ResultReason = "abandoned_by_player";
    if (!run->CharacterRunId)
        run->CharacterRunId = GenerateRunId(*run);
    ForEachPlayerInRun(*run, [run](Player* currentPlayer)
    {
        if (currentPlayer)
            run->Participants.insert(currentPlayer->GetGUID().GetCounter());
    });

    run->State = RunState::Abandoned;
    run->PendingMenuOpenTimes.clear();
    ReleasePrestartCreatureLock(*run);
    if (DungeonInfo const* info = GetDungeonInfo(*run))
    {
        std::map<uint32, AccountSeasonProgress> const beforeProgress = CaptureAccountProgressBeforeResult(*run, *info);
        PersistRun(*run, *info, RunState::Abandoned, "abandoned_by_player");
        CloseActiveRun(*run, "abandoned");
        DepleteCapstoneForRunFailure(*run, *info, "abandoned_by_player");
        SendPostRunResult(*run, *info, beforeProgress);
    }

    DespawnGateObjects(*run);
    DespawnRewardChest(*run);
    DespawnManualAbandonDungeonCreatures(*run);
    SendRunMessage(*run, "Dungeon timer abandoned. Dungeon creatures have despawned.");
    BroadcastPatchState(*run);
    ClearDungeonTracker(*run);
    return true;
}

void LoadDungeonDefinitions()
{
    DungeonsById.clear();
    DungeonIdsByMap.clear();

    QueryResult result = WorldDatabase.Query(
        "SELECT d.dungeon_id, d.season_id, d.league_id, d.map_id, d.display_name, d.mode, d.target_time_seconds, "
        "d.three_star_time_seconds, d.two_star_time_seconds, d.one_star_time_seconds, d.creature_kill_count_required, "
        "COALESCE(rt.completion_reward_key, CONCAT(d.internal_name, '_completion_cache')), "
        "COALESCE(rt.first_clear_reward_key, CONCAT(d.internal_name, '_first_clear_bonus')), "
        "COALESCE(rt.capstone_reward_key, CONCAT(d.internal_name, '_capstone_bonus')), "
        "COALESCE(rt.failure_reward_key, CONCAT(d.internal_name, '_failure_practice')), "
        "COALESCE(rt.completion_quantity, 10), COALESCE(rt.first_clear_quantity, 25), "
        "COALESCE(rt.capstone_bonus_per_tier, 5), COALESCE(rt.failure_quantity, 2) "
        "FROM dl_dungeons d "
        "JOIN dl_seasons s ON s.season_id = d.season_id AND s.status IN ('active', 'planned') "
        "LEFT JOIN dl_dungeon_reward_tables rt ON rt.reward_table_id = d.reward_table_id AND rt.season_id = d.season_id AND rt.dungeon_id = d.dungeon_id AND rt.enabled = 1 "
        "WHERE d.enabled = 1 "
        "ORDER BY d.season_id, d.league_id, d.dungeon_id");

    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        DungeonInfo info;
        info.DungeonId = fields[0].GetUInt32();
        info.SeasonId = fields[1].GetUInt32();
        info.LeagueId = fields[2].GetUInt32();
        info.MapId = fields[3].GetUInt32();
        info.Name = fields[4].GetString();
        info.Mode = fields[5].GetString();
        info.TimeLimitSeconds = fields[6].GetUInt32();
        info.ThreeStarSeconds = fields[7].GetUInt32();
        info.TwoStarSeconds = fields[8].GetUInt32();
        info.OneStarSeconds = fields[9].GetUInt32();
        info.CreatureKillTarget = fields[10].GetUInt32();
        info.Rewards.CompletionKey = fields[11].GetString();
        info.Rewards.FirstClearKey = fields[12].GetString();
        info.Rewards.CapstoneKey = fields[13].GetString();
        info.Rewards.FailureKey = fields[14].GetString();
        info.Rewards.CompletionQuantity = fields[15].GetUInt32();
        info.Rewards.FirstClearQuantity = fields[16].GetUInt32();
        info.Rewards.CapstoneBonusPerTier = fields[17].GetUInt32();
        info.Rewards.FailureQuantity = fields[18].GetUInt32();

        if (!info.OneStarSeconds)
            info.OneStarSeconds = info.TimeLimitSeconds;
        if (!info.TwoStarSeconds)
            info.TwoStarSeconds = std::max<uint32>(1, info.OneStarSeconds * 4 / 5);
        if (!info.ThreeStarSeconds)
            info.ThreeStarSeconds = std::max<uint32>(1, info.OneStarSeconds * 3 / 5);
        if (!info.CreatureKillTarget)
            info.CreatureKillTarget = 1;

        DungeonsById[info.DungeonId] = info;
        DungeonIdsByMap[info.MapId].push_back(info.DungeonId);
    } while (result->NextRow());
}

void LoadDungeonEnemyForces()
{
    EnemyForceValuesByDungeonEntry.clear();

    if (!WorldTableExists("dl_dungeon_enemy_forces"))
        return;

    QueryResult result = WorldDatabase.Query(
        "SELECT dungeon_id, creature_entry, force_value "
        "FROM dl_dungeon_enemy_forces "
        "WHERE enabled = 1");

    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        uint32 const dungeonId = fields[0].GetUInt32();
        uint32 const creatureEntry = fields[1].GetUInt32();
        uint32 const forceValue = fields[2].GetUInt32();

        if (!dungeonId || !creatureEntry)
            continue;

        EnemyForceValuesByDungeonEntry[{ dungeonId, creatureEntry }] = forceValue;
    } while (result->NextRow());
}

void LoadDungeonLeaderboardConfig()
{
    LeaderboardConfigByDungeon.clear();

    if (!WorldTableExists("dl_dungeon_leaderboard_config"))
        return;

    bool const hasScoreWeight = WorldColumnExists("dl_dungeon_leaderboard_config", "score_weight");
    bool const hasTimeWeight = WorldColumnExists("dl_dungeon_leaderboard_config", "time_weight");

    std::ostringstream query;
    query << "SELECT season_id, dungeon_id, death_penalty";
    if (hasScoreWeight)
        query << ", score_weight";
    if (hasTimeWeight)
        query << ", time_weight";
    query << " FROM dl_dungeon_leaderboard_config WHERE visible = 1";

    std::string const queryText = query.str();
    QueryResult result = WorldDatabase.Query(queryText.c_str());

    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        uint32 const seasonId = fields[0].GetUInt32();
        uint32 const dungeonId = fields[1].GetUInt32();
        uint32 const deathPenalty = fields[2].GetUInt32();
        uint8 fieldIndex = 3;

        if (!seasonId || !dungeonId)
            continue;

        LeaderboardConfig config;
        config.DeathPenalty = deathPenalty;
        if (hasScoreWeight)
            config.ScoreWeight = std::max(0.0f, float(fields[fieldIndex++].GetDouble()));
        if (hasTimeWeight)
            config.TimeWeight = std::max(0.0f, float(fields[fieldIndex++].GetDouble()));

        LeaderboardConfigByDungeon[{ seasonId, dungeonId }] = config;
    } while (result->NextRow());
}

void LoadDungeonPlacements()
{
    if (!WorldTableExists("dl_dungeon_placements"))
        return;

    QueryResult result = WorldDatabase.Query(
        "SELECT dungeon_id, placement_role, object_entry, spawn_guid, position_x, position_y, position_z, orientation "
        "FROM dl_dungeon_placements "
        "WHERE enabled = 1 "
        "ORDER BY dungeon_id, placement_role");

    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        uint32 const dungeonId = fields[0].GetUInt32();
        auto dungeonItr = DungeonsById.find(dungeonId);
        if (dungeonItr == DungeonsById.end())
            continue;

        std::string const role = fields[1].GetString();
        uint32 const objectEntry = fields[2].GetUInt32();
        ObjectGuid::LowType const spawnGuid = fields[3].GetUInt32();
        float const x = fields[4].GetFloat();
        float const y = fields[5].GetFloat();
        float const z = fields[6].GetFloat();
        float const o = fields[7].GetFloat();
        DungeonPlacementInfo& placements = dungeonItr->second.Placements;

        if (role == "staging")
        {
            placements.HasStaging = true;
            placements.StagingX = x;
            placements.StagingY = y;
            placements.StagingZ = z;
            placements.StagingO = o;
        }
        else if (role == "gate")
        {
            placements.HasGate = true;
            placements.GateObjectEntry = objectEntry;
            placements.GateSpawnId = spawnGuid;
            placements.GateX = x;
            placements.GateY = y;
            placements.GateZ = z;
            placements.GateO = o;
        }
        else if (role == "keystone")
        {
            placements.HasKeystone = true;
            placements.KeystoneObjectEntry = objectEntry;
            placements.KeystoneSpawnId = spawnGuid;
            placements.KeystoneX = x;
            placements.KeystoneY = y;
            placements.KeystoneZ = z;
            placements.KeystoneO = o;
        }
        else if (role == "cache")
        {
            placements.HasCache = true;
            placements.CacheObjectEntry = objectEntry;
            placements.CacheX = x;
            placements.CacheY = y;
            placements.CacheZ = z;
            placements.CacheO = o;
        }
    } while (result->NextRow());
}

void LoadCapstoneDefinitions()
{
    CapstonesByItemEntry.clear();
    CapstonesByDungeonTier.clear();

    if (!WorldTableExists("dl_capstones"))
        return;

    std::string healthMultiplierColumn = FirstExistingWorldColumn("dl_capstones", { "health_multiplier", "hp_multiplier" });
    std::string damageMultiplierColumn = FirstExistingWorldColumn("dl_capstones", { "damage_multiplier" });
    std::string killTargetColumn = FirstExistingWorldColumn("dl_capstones", { "creature_kill_count_required", "trash_count_required", "creature_kill_target", "kill_target" });
    if (healthMultiplierColumn.empty() || damageMultiplierColumn.empty() || killTargetColumn.empty())
        return;

    bool const hasEnabledColumn = WorldColumnExists("dl_capstones", "enabled");
    std::string query = std::string("SELECT season_id, dungeon_id, item_entry, tier, display_name, ") +
        healthMultiplierColumn + ", " + damageMultiplierColumn + ", " + killTargetColumn +
        ", three_star_time_seconds, two_star_time_seconds, one_star_time_seconds "
        "FROM dl_capstones " +
        (hasEnabledColumn ? "WHERE enabled = 1 " : "") +
        "ORDER BY dungeon_id, tier";

    QueryResult result = WorldDatabase.Query(query.c_str());
    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        CapstoneInfo capstone;
        capstone.SeasonId = fields[0].GetUInt32();
        capstone.DungeonId = fields[1].GetUInt32();
        capstone.ItemEntry = fields[2].GetUInt32();
        capstone.Tier = fields[3].GetUInt32();
        capstone.DisplayName = fields[4].GetString();
        capstone.HealthMultiplier = std::max(1.0f, float(fields[5].GetDouble()));
        capstone.DamageMultiplier = std::max(1.0f, float(fields[6].GetDouble()));
        capstone.CreatureKillTarget = fields[7].GetUInt32();
        capstone.ThreeStarSeconds = fields[8].GetUInt32();
        capstone.TwoStarSeconds = fields[9].GetUInt32();
        capstone.OneStarSeconds = fields[10].GetUInt32();

        if (!capstone.ItemEntry || !capstone.Tier || capstone.Tier > 10)
            continue;

        if (!capstone.CreatureKillTarget)
            capstone.CreatureKillTarget = 1;

        CapstonesByItemEntry[capstone.ItemEntry] = capstone;
        CapstonesByDungeonTier[{ capstone.DungeonId, capstone.Tier }] = capstone;
    } while (result->NextRow());
}

void LoadAffixDefinitions()
{
    AffixesById.clear();

    if (!WorldTableExists("dl_affixes"))
        return;

    QueryResult result = WorldDatabase.Query(
        "SELECT affix_id, season_id, slug, name, description, spell_id, visual_spell_id, "
        "min_capstone_tier, max_capstone_tier, health_multiplier, damage_multiplier "
        "FROM dl_affixes WHERE enabled = 1 ORDER BY affix_id");

    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        AffixInfo affix;
        affix.AffixId = fields[0].GetUInt32();
        affix.SeasonId = fields[1].GetUInt32();
        affix.Slug = fields[2].GetString();
        affix.Name = fields[3].GetString();
        affix.Description = fields[4].GetString();
        affix.SpellId = fields[5].GetUInt32();
        affix.VisualSpellId = fields[6].GetUInt32();
        affix.MinCapstoneTier = fields[7].GetUInt32();
        affix.MaxCapstoneTier = fields[8].GetUInt32();
        affix.HealthMultiplier = std::max(1.0f, float(fields[9].GetDouble()));
        affix.DamageMultiplier = std::max(1.0f, float(fields[10].GetDouble()));

        if (!affix.AffixId)
            continue;

        AffixesById[affix.AffixId] = affix;
    } while (result->NextRow());
}

void LoadFairPlayRules()
{
    ForbiddenAuraIds.clear();
    ForbiddenItemIds.clear();

    if (WorldTableExists("dl_forbidden_auras"))
    {
        QueryResult result = WorldDatabase.Query("SELECT spell_id FROM dl_forbidden_auras WHERE enabled = 1");
        if (result)
        {
            do
            {
                uint32 const spellId = result->Fetch()[0].GetUInt32();
                if (spellId)
                    ForbiddenAuraIds.insert(spellId);
            } while (result->NextRow());
        }
    }

    if (WorldTableExists("dl_forbidden_items"))
    {
        QueryResult result = WorldDatabase.Query("SELECT item_entry FROM dl_forbidden_items WHERE enabled = 1");
        if (result)
        {
            do
            {
                uint32 const itemEntry = result->Fetch()[0].GetUInt32();
                if (itemEntry)
                    ForbiddenItemIds.insert(itemEntry);
            } while (result->NextRow());
        }
    }
}

uint32 GetLeagueMaxAffixes(uint32 seasonId, uint32 leagueId)
{
    if (QueryResult result = WorldDatabase.PQuery(
        "SELECT max_affixes FROM dl_leagues WHERE season_id = {} AND league_id = {} LIMIT 1",
        seasonId, leagueId))
        return result->Fetch()[0].GetUInt32();

    return 0;
}

std::vector<uint32> GetWeeklyAffixRotation(uint32 seasonId, uint32 dungeonId)
{
    std::vector<uint32> affixIds;

    if (!WorldTableExists("dl_affix_rotation"))
        return affixIds;

    auto appendAffixIds = [&affixIds](QueryResult result)
    {
        if (!result)
            return false;

        do
        {
            affixIds.push_back(result->Fetch()[0].GetUInt32());
        } while (result->NextRow());

        return true;
    };

    if (appendAffixIds(WorldDatabase.PQuery(
        "SELECT affix_id FROM dl_affix_rotation "
        "WHERE season_id = {} AND (dungeon_id IS NULL OR dungeon_id = {}) "
        "AND week_start_date <= CURDATE() AND DATE_ADD(week_start_date, INTERVAL 7 DAY) > CURDATE() "
        "AND enabled = 1 ORDER BY slot",
        seasonId, dungeonId)))
        return affixIds;

    if (appendAffixIds(WorldDatabase.PQuery(
        "SELECT affix_id FROM dl_affix_rotation "
        "WHERE season_id = {} AND (dungeon_id IS NULL OR dungeon_id = {}) "
        "AND week_start_date = ("
            "SELECT MAX(week_start_date) FROM dl_affix_rotation "
            "WHERE season_id = {} AND (dungeon_id IS NULL OR dungeon_id = {}) AND enabled = 1"
        ") AND enabled = 1 ORDER BY slot",
        seasonId, dungeonId, seasonId, dungeonId)))
        return affixIds;

    if (QueryResult fallback = WorldDatabase.PQuery(
        "SELECT affix_id FROM dl_affixes WHERE season_id = {} AND enabled = 1 ORDER BY min_capstone_tier, affix_id",
        seasonId))
    {
        do
        {
            affixIds.push_back(fallback->Fetch()[0].GetUInt32());
        } while (fallback->NextRow());
    }

    return affixIds;
}

void ConfigureRunAffixes(DungeonRun& run, DungeonInfo const& info)
{
    run.ActiveAffixIds.clear();
    run.ActiveAffixNames.clear();
    run.ActiveAffixDescriptions.clear();
    run.LastAffixPulseTime = 0;
    run.NextAffixIndicatorRefreshTime = 0;
    run.NextCinderwakeTime = 0;
    run.NextMoltenCommandTime = 0;
    run.NextMoltenCommandGlowTime = 0;

    if (!run.CapstoneTier)
        return;

    uint32 const tierAffixCap = run.CapstoneTier >= 4 ? 2 : run.CapstoneTier >= 2 ? 1 : 0;
    uint32 const maxAffixes = std::max(tierAffixCap, GetLeagueMaxAffixes(info.SeasonId, info.LeagueId));
    if (!maxAffixes)
        return;

    for (uint32 affixId : GetWeeklyAffixRotation(info.SeasonId, info.DungeonId))
    {
        auto itr = AffixesById.find(affixId);
        if (itr == AffixesById.end())
            continue;

        AffixInfo const& affix = itr->second;
        if (run.CapstoneTier < affix.MinCapstoneTier)
            continue;
        if (affix.MaxCapstoneTier && run.CapstoneTier > affix.MaxCapstoneTier)
            continue;

        run.ActiveAffixIds.push_back(affixId);
        if (run.ActiveAffixIds.size() >= maxAffixes)
            break;
    }

    run.ActiveAffixNames = JoinActiveAffixNames(run);
    run.ActiveAffixDescriptions = JoinActiveAffixDescriptions(run);
}

void LoadRequiredBosses()
{
    RequiredBossesByDungeonId.clear();

    QueryResult result = WorldDatabase.Query(
        "SELECT d.dungeon_id, o.target_entry "
        "FROM dl_dungeon_objectives o "
        "JOIN dl_dungeons d ON d.dungeon_id = o.dungeon_id "
        "WHERE d.enabled = 1 "
        "AND o.required = 1 "
        "AND o.objective_type = 'boss_kill' "
        "AND o.target_entry > 0");

    if (result)
    {
        do
        {
            Field* fields = result->Fetch();
            RequiredBossesByDungeonId[fields[0].GetUInt32()].insert(fields[1].GetUInt32());
        } while (result->NextRow());
    }

    for (auto const& dungeonPair : DungeonsById)
    {
        DungeonInfo const& dungeon = dungeonPair.second;
        if (RequiredBossesByDungeonId[dungeon.DungeonId].empty())
        {
            QueryResult fallback = WorldDatabase.PQuery(
                "SELECT DISTINCT ie.creditEntry "
                "FROM instance_encounters ie "
                "JOIN creature c ON c.id = ie.creditEntry "
                "WHERE ie.creditType = 0 AND ie.creditEntry > 0 AND c.map = {}",
                dungeon.MapId);

            if (!fallback)
                continue;

            do
            {
                Field* fields = fallback->Fetch();
                RequiredBossesByDungeonId[dungeon.DungeonId].insert(fields[0].GetUInt32());
            } while (fallback->NextRow());
        }
    }
}

void EnforceDungeonGate(DungeonRun& run, uint32 now)
{
    if ((run.State != RunState::WaitingReady && run.State != RunState::Countdown) || !run.StagingInitialized)
        return;

    if (!run.CapstoneTier && !run.CapstoneItemEntry)
        return;

    EnsureStagingObjects(run);
    ApplyPrestartCreatureLock(run);

    if (now < run.LastGateCheckTime + 1)
        return;

    run.LastGateCheckTime = now;
    float const radiusSquared = StagingRadius * StagingRadius;

    ForEachPlayerInRun(run, [&run, radiusSquared](Player* player)
    {
        float const dx = player->GetPositionX() - run.StagingX;
        float const dy = player->GetPositionY() - run.StagingY;
        if ((dx * dx + dy * dy) <= radiusSquared)
            return;

        player->TeleportTo(run.MapId, run.StagingX, run.StagingY, run.StagingZ, run.StagingO);
        player->GetSession()->SendNotification("The challenge gate holds until everyone is ready.");
    });
}

void UpdateCountdown(DungeonRun& run, uint32 now)
{
    if (run.State != RunState::Countdown)
        return;

    uint32 remaining = run.CountdownEndTime > now ? run.CountdownEndTime - now : 0;
    if (remaining != run.LastCountdownSecond)
    {
        run.LastCountdownSecond = remaining;
        BroadcastPatchState(run);
    }

    if (!remaining)
        StartRunNow(run);
}

void ClearPendingMatchmakingLaunch(uint64 launchId)
{
    if (!launchId)
        return;

    auto membersItr = PendingMatchmakingLaunchMembers.find(launchId);
    if (membersItr != PendingMatchmakingLaunchMembers.end())
    {
        for (ObjectGuid::LowType memberGuid : membersItr->second)
            PendingMatchmakingLaunches.erase(memberGuid);

        PendingMatchmakingLaunchMembers.erase(membersItr);
        return;
    }

    for (auto itr = PendingMatchmakingLaunches.begin(); itr != PendingMatchmakingLaunches.end();)
    {
        if (itr->second.LaunchId == launchId)
            itr = PendingMatchmakingLaunches.erase(itr);
        else
            ++itr;
    }
}

void ClearExpiredPendingMatchmakingLaunches(uint32 now)
{
    std::set<uint64> expiredLaunches;
    for (auto const& pair : PendingMatchmakingLaunches)
        if (pair.second.ExpiresAt && now >= pair.second.ExpiresAt)
            expiredLaunches.insert(pair.second.LaunchId);

    for (uint64 launchId : expiredLaunches)
        ClearPendingMatchmakingLaunch(launchId);
}

bool ApplyPendingMatchmakingLaunch(Player* player, DungeonRun& run, DungeonInfo const& info)
{
    if (!player)
        return false;

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    auto launchItr = PendingMatchmakingLaunches.find(guid);
    if (launchItr == PendingMatchmakingLaunches.end())
        return false;

    PendingMatchmakingLaunch const launch = launchItr->second;
    uint32 const now = GameTime::GetGameTime();
    if (launch.ExpiresAt && now >= launch.ExpiresAt)
    {
        player->GetSession()->SendNotification("Matchmaking launch expired. Please queue again.");
        ClearPendingMatchmakingLaunch(launch.LaunchId);
        return false;
    }

    if (launch.SeasonId != info.SeasonId || launch.DungeonId != info.DungeonId)
    {
        player->GetSession()->SendNotification("Matchmaking launch cancelled: wrong dungeon destination.");
        ClearPendingMatchmakingLaunch(launch.LaunchId);
        return false;
    }

    if (run.State != RunState::WaitingReady)
    {
        player->GetSession()->SendNotification("Matchmaking launch cancelled: that dungeon instance is already active.");
        ClearPendingMatchmakingLaunch(launch.LaunchId);
        return false;
    }

    std::string role = NormalizeRole(launch.Role);
    if (!role.empty())
    {
        if (!IsRoleAllowedForClass(player, role))
        {
            player->GetSession()->SendNotification("Matchmaking launch cancelled: %s cannot use the %s role.", player->GetName().c_str(), GetRoleDisplayName(role));
            ClearPendingMatchmakingLaunch(launch.LaunchId);
            return false;
        }

        run.PlayerRoles[guid] = role;
        run.Participants.insert(guid);
        SaveCharacterRolePreference(player, role, "matchmaking");
        PSXLoadouts::EnsureDefaultLoadout(player, role, "matchmaking");
    }

    auto membersItr = PendingMatchmakingLaunchMembers.find(launch.LaunchId);
    if (membersItr == PendingMatchmakingLaunchMembers.end())
    {
        PendingMatchmakingLaunches.erase(guid);
        return false;
    }

    std::set<ObjectGuid::LowType> currentPlayers = GetCurrentPlayerGuids(run);
    bool allPresent = true;
    for (ObjectGuid::LowType memberGuid : membersItr->second)
    {
        if (!currentPlayers.count(memberGuid))
        {
            allPresent = false;
            break;
        }
    }

    SendPatchRoleState(player, run, false);
    SendPatchState(player, run, false);

    if (!allPresent)
    {
        player->GetSession()->SendNotification("Matchmaking launch prepared. Waiting for the rest of your party to enter.");
        return false;
    }

    for (ObjectGuid::LowType memberGuid : membersItr->second)
    {
        if (PendingMatchmakingLaunch const* memberLaunch = [&]() -> PendingMatchmakingLaunch const*
        {
            auto memberLaunchItr = PendingMatchmakingLaunches.find(memberGuid);
            return memberLaunchItr != PendingMatchmakingLaunches.end() ? &memberLaunchItr->second : nullptr;
        }())
        {
            std::string memberRole = NormalizeRole(memberLaunch->Role);
            Player* memberPlayer = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(memberGuid));
            if (!memberRole.empty() && memberPlayer && IsRoleAllowedForClass(memberPlayer, memberRole))
                run.PlayerRoles[memberGuid] = memberRole;
            else
            {
                SendRunMessage(run, "Matchmaking launch cancelled: a matched player had an invalid role for their class.");
                ClearPendingMatchmakingLaunch(launch.LaunchId);
                return false;
            }
        }

        run.Participants.insert(memberGuid);
        PendingMatchmakingLaunches.erase(memberGuid);
    }

    if (launch.CapstoneTier)
    {
        CapstoneInfo const* capstone = GetCapstoneByTier(info, launch.CapstoneTier);
        Player* owner = nullptr;
        if (capstone && capstone->ItemEntry)
        {
            ForEachPlayerInRun(run, [&owner, capstone](Player* candidate)
            {
                if (!owner && candidate && candidate->HasItemCount(capstone->ItemEntry, 1, false))
                    owner = candidate;
            });
        }

        if (owner)
        {
            std::string capstoneError;
            if (!SelectCapstone(owner, capstone->ItemEntry, capstoneError))
            {
                SendRunMessage(run, "Matchmaking launch cancelled: capstone +" + std::to_string(launch.CapstoneTier) + " could not be inserted: " + capstoneError);
                ClearPendingMatchmakingLaunch(launch.LaunchId);
                return false;
            }
        }
        else
        {
            SendRunMessage(run, "Matchmaking launch cancelled: capstone +" + std::to_string(launch.CapstoneTier) + " was requested, but no matched player had that key.");
            ClearPendingMatchmakingLaunch(launch.LaunchId);
            return false;
        }
    }

    for (ObjectGuid::LowType memberGuid : membersItr->second)
        run.ReadyPlayers.insert(memberGuid);

    PendingMatchmakingLaunchMembers.erase(launch.LaunchId);
    SetupStagingArea(run, player);
    SendRunMessage(run, "Matchmaking party assembled. Starting the dungeon countdown.");
    BroadcastPatchRoleState(run);
    BroadcastPatchState(run);
    StartCountdown(run);
    return run.State == RunState::Countdown;
}

void QueueDungeonStartRespawn(Player* player, DungeonRun const& run)
{
    if (!player || run.State != RunState::InProgress)
        return;

    float x = run.StagingInitialized ? run.StagingX : RfcChallengeStartX;
    float y = run.StagingInitialized ? run.StagingY : RfcChallengeStartY;
    float z = run.StagingInitialized ? run.StagingZ : RfcChallengeStartZ;
    float o = run.StagingInitialized ? run.StagingO : RfcChallengeStartO;
    if (!run.StagingInitialized)
    {
        if (DungeonInfo const* info = GetDungeonInfo(run))
        {
            if (info->Placements.HasStaging)
            {
                x = info->Placements.StagingX;
                y = info->Placements.StagingY;
                z = info->Placements.StagingZ;
                o = info->Placements.StagingO;
            }
        }
    }

    PendingDungeonRespawns[player->GetGUID().GetCounter()] = { run.MapId, x, y, z, o, GameTime::GetGameTime() + DungeonRespawnRedirectSeconds };
    player->GetSession()->SendNotification("Release spirit to return to the dungeon start.");
}

bool HandlePendingDungeonRespawn(Player* player)
{
    if (!player)
        return false;

    ObjectGuid::LowType const guid = player->GetGUID().GetCounter();
    auto itr = PendingDungeonRespawns.find(guid);
    if (itr == PendingDungeonRespawns.end())
        return false;

    PendingDungeonRespawn const pending = itr->second;
    PendingDungeonRespawns.erase(itr);

    if (!pending.MapId || GameTime::GetGameTime() > pending.ExpiresAt)
        return false;

    player->TeleportTo(pending.MapId, pending.X, pending.Y, pending.Z, pending.O, TELE_REVIVE_AT_TELEPORT);
    player->GetSession()->SendNotification("You returned to the dungeon start.");
    return true;
}

std::string GetTrackedDungeonMapListForSql()
{
    std::set<uint32> mapIds;
    for (auto const& pair : DungeonsById)
        if (pair.second.MapId)
            mapIds.insert(pair.second.MapId);

    std::ostringstream maps;
    bool first = true;
    for (uint32 mapId : mapIds)
    {
        if (!first)
            maps << ',';

        first = false;
        maps << mapId;
    }

    return maps.str();
}

void EvacuatePersistedTrackedDungeonLogins()
{
    std::string const mapList = GetTrackedDungeonMapListForSql();
    if (mapList.empty())
        return;

    uint64 strandedCharacters = 0;
    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT COUNT(*) FROM `characters` WHERE `map` IN ({}) OR (`instance_id` <> 0 AND `map` IN ({}))",
        mapList, mapList))
        strandedCharacters = result->Fetch()[0].GetUInt64();

    if (!strandedCharacters)
        return;

    CharacterDatabase.DirectPExecute(
        "UPDATE `characters` SET "
        "`position_x` = {}, `position_y` = {}, `position_z` = {}, `orientation` = {}, "
        "`map` = {}, `zone` = {}, `instance_id` = 0, `transguid` = 0, "
        "`trans_x` = 0, `trans_y` = 0, `trans_z` = 0, `trans_o` = 0, `taxi_path` = '' "
        "WHERE `map` IN ({})",
        StartingZoneX, StartingZoneY, StartingZoneZ, StartingZoneO, StartingZoneMap, StartingZoneArea, mapList);

    CharacterDatabase.DirectPExecute(
        "UPDATE `corpse` SET "
        "`posX` = {}, `posY` = {}, `posZ` = {}, `orientation` = {}, `mapId` = {}, `instanceId` = 0 "
        "WHERE `mapId` IN ({})",
        StartingZoneX, StartingZoneY, StartingZoneZ, StartingZoneO, StartingZoneMap, mapList);

    TC_LOG_INFO("server.loading", "Returned {} saved character position(s) from tracked dungeon map(s) {} to the starting zone before login.",
        strandedCharacters, mapList);
}

void HandlePlayerEnteredTrackedDungeon(Player* player)
{
    Map* map = player->GetMap();
    if (!map || !map->IsDungeon() || !GetDungeonInfo(map->GetId()))
    {
        SetAffixIndicatorAura(player, SpellCinderwake, false);
        SetAffixIndicatorAura(player, SpellMoltenCommand, false);
        RemoveDungeonTrackers(player);
        SendPatchMessage(player, "HIDE");
        return;
    }

    DungeonRun& run = GetOrCreateRun(map);
    DungeonInfo const* info = GetDungeonInfo(run);
    if (info && ApplyPendingMatchmakingLaunch(player, run, *info))
        return;

    if (run.State == RunState::WaitingReady)
    {
        SetupStagingArea(run, player);
        RecoverPlayerToRunStaging(player, run);
        ApplySavedCharacterRole(player, run);
        AnnounceReadyPrompt(run, player);
        SendPatchRoleState(player, run, false);
        SendPatchState(player, run, false);
    }
    else if (run.State == RunState::Countdown)
    {
        run.State = RunState::WaitingReady;
        run.CountdownEndTime = 0;
        run.LastCountdownSecond = 0;
        run.CapstoneLocked = false;
        SendRunMessage(run, player->GetName() + " entered during the countdown. Ready check reset.");
        SetupStagingArea(run, player);
        ApplySavedCharacterRole(player, run);
        AnnounceReadyPrompt(run, player);
        SendPatchRoleState(player, run, false);
        SendPatchState(player, run, false);
    }
    else if (run.State == RunState::InProgress)
    {
        if (!run.Participants.count(player->GetGUID().GetCounter()))
            MarkRunInvalid(run, "late_join", player);

        SendPatchState(player, run, false);
        player->GetSession()->SendNotification("Dungeon timer active. Watch the NightScape challenge panel for time and progress.");
    }
    else if (run.State == RunState::Completed)
    {
        SendPatchState(player, run, false);
        if (!run.RewardedPlayers.count(player->GetGUID().GetCounter()))
            player->GetSession()->SendNotification("Dungeon complete. Open the Cinderbound Cache to claim your %s.", RewardCurrencyName);
    }
    else if (run.State == RunState::Failed || run.State == RunState::Abandoned)
    {
        SendPatchState(player, run, false);
        player->GetSession()->SendNotification("Dungeon challenge ended. Open the keystone to reset the attempt.");
    }
}
}

class custom_dungeon_challenge_worldscript : public WorldScript
{
public:
    custom_dungeon_challenge_worldscript() : WorldScript("custom_dungeon_challenge_worldscript") { }

    void OnStartup() override
    {
        LoadDungeonDefinitions();
        LoadDungeonEnemyForces();
        LoadDungeonLeaderboardConfig();
        LoadDungeonPlacements();
        LoadCapstoneDefinitions();
        LoadAffixDefinitions();
        LoadFairPlayRules();
        LoadRequiredBosses();
        EvacuatePersistedTrackedDungeonLogins();
        ReconcileCrashedActiveRuns();
    }

    void OnUpdate(uint32 /*diff*/) override
    {
        uint32 const now = GameTime::GetGameTime();
        ClearExpiredPendingMatchmakingLaunches(now);

        for (auto& pair : Runs)
        {
            DungeonRun& run = pair.second;
            EnforceDungeonGate(run, now);
            UpdateCountdown(run, now);
            UpdateAffixIndicators(run, now);

            if (run.State != RunState::InProgress)
                continue;

            if (now < run.LastAnnounceTime + 1)
                continue;

            DungeonInfo const* info = GetDungeonInfo(run);
            if (!info)
                continue;

            run.LastAnnounceTime = now;
            CheckRunFairPlay(run, now);
            ApplyCapstoneScaling(run);
            UpdateMoltenCommand(run, now);
            CheckpointActiveRun(run, *info);
            if (run.CapstoneTier && run.StartTime && now > run.StartTime + GetRunOneStarSeconds(run, *info) && !HasCompletedDungeonObjectives(run))
            {
                FailRun(run);
                continue;
            }

            BroadcastPatchState(run);
        }
    }
};

class custom_dungeon_challenge_playerscript : public PlayerScript
{
public:
    custom_dungeon_challenge_playerscript() : PlayerScript("custom_dungeon_challenge_playerscript") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        GetSavedCharacterRolePreference(player);
        RefundPendingCapstonesForPlayer(player);
        if (HandlePendingDungeonRespawn(player))
            return;

        HandlePlayerEnteredTrackedDungeon(player);
    }

    void OnMapChanged(Player* player) override
    {
        if (HandlePendingDungeonRespawn(player))
            return;

        HandlePlayerEnteredTrackedDungeon(player);
        AutoResetEmptyAbandonedRunsForPlayer(player);
    }

    void OnLogout(Player* player) override
    {
        AutoResetEmptyAbandonedRunsForPlayer(player, true);
    }

    void OnCreatureKill(Player* killer, Creature* killed) override
    {
        if (!killer || !killed)
            return;

        Map* map = killer->GetMap();
        if (!map || !map->IsDungeon() || !GetDungeonInfo(map->GetId()))
            return;

        DungeonRun* run = GetRunForPlayer(killer);
        if (!run)
            run = &GetOrCreateRun(map);

        if (run->State == RunState::WaitingReady && !run->CapstoneTier && !run->CapstoneItemEntry)
        {
            std::set<ObjectGuid::LowType> currentPlayers = GetCurrentPlayerGuids(*run);
            run->ReadyPlayers.insert(currentPlayers.begin(), currentPlayers.end());
            StartRunNow(*run);
        }

        if (run->State != RunState::InProgress)
            return;

        RememberRewardChestPosition(*run, killed);

        uint32 const entry = killed->GetEntry();
        uint32 const enemyForces = GetCreatureEnemyForceValue(*run, killed);
        if (enemyForces && run->KilledCreatureGuids.insert(killed->GetGUID().GetCounter()).second)
        {
            run->CreatureKills += enemyForces;
            TriggerCinderwake(*run, killed);
        }

        if (run->RequiredBosses.count(entry) && !run->KilledBosses.count(entry))
        {
            run->KilledBosses.insert(entry);
            GrantCoreBossCinderBadges(*run);
            SendRunMessage(*run, "Boss defeated: " + std::to_string(run->KilledBosses.size()) + "/" + std::to_string(run->RequiredBosses.size()) + ".");
        }

        if (HasCompletedDungeonObjectives(*run))
            CompleteRun(*run, killed);
        else
            BroadcastPatchState(*run);
    }

    void OnPlayerKilledByCreature(Creature* /*killer*/, Player* killed) override
    {
        DungeonRun* run = GetRunForPlayer(killed);
        if (run)
            CreditDungeonDeath(*run, killed, true);
    }

    void OnPlayerRepop(Player* player) override
    {
        DungeonRun* run = GetRunForPlayer(player);
        if (run)
        {
            CreditDungeonDeath(*run, player);
            QueueDungeonStartRespawn(player, *run);
        }
    }

    void OnChat(Player* player, uint32 type, uint32 lang, std::string& msg) override
    {
        CheckChatFairPlay(player, type, lang, msg);
    }

    void OnChat(Player* player, uint32 type, uint32 lang, std::string& msg, Player* /*receiver*/) override
    {
        CheckChatFairPlay(player, type, lang, msg);

        if (type != CHAT_MSG_WHISPER || lang != LANG_ADDON || !player)
            return;

        // Challenge control is server-owned now; use dungeon gossip or .dungeon commands.
        return;

        std::string const prefix = std::string(DungeonPatchPrefix) + '\t';
        std::string command = msg;
        if (command.rfind(prefix, 0) == 0)
            command = command.substr(prefix.size());

        if (command.rfind("ROLE|", 0) == 0)
        {
            std::string error;
            if (!SetPlayerRole(player, command.substr(5), error))
                SendPatchError(player, error);
            return;
        }

        if (command.rfind("CAPSTONE_SLOT|", 0) == 0)
        {
            uint32 itemEntry = 0;
            try
            {
                itemEntry = uint32(std::stoul(command.substr(14)));
            }
            catch (...)
            {
                SendPatchError(player, "Invalid capstone item entry.");
                return;
            }

            std::string error;
            if (!SelectCapstone(player, itemEntry, error))
                SendPatchError(player, error);
            return;
        }

        if (command == "CAPSTONE_CLEAR")
        {
            std::string error;
            if (!ClearCapstone(player, error))
                SendPatchError(player, error);
            return;
        }

        if (command != "START" && command != "ABANDON" && command != "RESET" && command != "STATUS" && command != "OPEN" && command != "ROLE_STATUS")
            return;

        DungeonRun* run = GetRunForPlayer(player);
        if (!run)
        {
            SendPatchError(player, "You are not in a tracked classic dungeon.");
            return;
        }

        if (command == "STATUS" || command == "OPEN")
        {
            if (command == "OPEN")
                OpenChallengePatchWindow(player, *run);
            else
                SendPatchState(player, *run, true);
            return;
        }

        if (command == "ROLE_STATUS")
        {
            SendPatchRoleState(player, *run, true);
            return;
        }

        if (command == "START")
        {
            std::string error;
            if (!MarkPlayerReady(player, error))
                SendPatchError(player, error);
            return;
        }

        std::string error;
        if (command == "RESET")
        {
            if (!ResetRunForRetry(player, error))
                SendPatchError(player, error);
        }
        else if (!AbandonRun(player, error))
            SendPatchError(player, error);
    }
};

class custom_dungeon_challenge_unitscript : public UnitScript
{
public:
    custom_dungeon_challenge_unitscript() : UnitScript("custom_dungeon_challenge_unitscript") { }

    void OnDamage(Unit* attacker, Unit* victim, uint32& damage) override
    {
        if (!damage || !attacker || !victim)
            return;

        if (Player* attackerPlayer = attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
            if (DungeonRun* run = GetRunForPlayer(attackerPlayer))
                if (run->State == RunState::InProgress && run->Participants.count(attackerPlayer->GetGUID().GetCounter()))
                    run->DamageDone[attackerPlayer->GetGUID().GetCounter()] += damage;

        if (Player* victimPlayer = victim->GetCharmerOrOwnerPlayerOrPlayerItself())
            if (DungeonRun* run = GetRunForPlayer(victimPlayer))
                if (run->State == RunState::InProgress && run->Participants.count(victimPlayer->GetGUID().GetCounter()))
                    run->DamageTaken[victimPlayer->GetGUID().GetCounter()] += damage;
    }

    void OnHeal(Unit* healer, Unit* receiver, uint32& gain) override
    {
        if (!gain || !healer || !receiver)
            return;

        Player* healerPlayer = healer->GetCharmerOrOwnerPlayerOrPlayerItself();
        Player* receiverPlayer = receiver->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!healerPlayer || !receiverPlayer)
            return;

        DungeonRun* run = GetRunForPlayer(healerPlayer);
        if (!run || run->State != RunState::InProgress)
            return;

        if (!run->Participants.count(healerPlayer->GetGUID().GetCounter()) || !run->Participants.count(receiverPlayer->GetGUID().GetCounter()))
            return;

        run->HealingDone[healerPlayer->GetGUID().GetCounter()] += gain;
    }
};

class custom_dungeon_challenge_groupscript : public GroupScript
{
public:
    custom_dungeon_challenge_groupscript() : GroupScript("custom_dungeon_challenge_groupscript") { }

    void OnAddMember(Group* /*group*/, ObjectGuid guid) override
    {
        if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
            if (DungeonRun* run = GetRunForPlayer(player))
                if (IsRunActiveForFairPlay(*run))
                    MarkRunInvalid(*run, run->Participants.count(guid.GetCounter()) ? "party_changed" : "late_join", player);
    }

    void OnRemoveMember(Group* /*group*/, ObjectGuid guid, RemoveMethod /*method*/, ObjectGuid /*kicker*/, char const* /*reason*/) override
    {
        if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
            if (DungeonRun* run = GetRunForPlayer(player))
                if (IsRunActiveForFairPlay(*run))
                    MarkRunInvalid(*run, "party_changed", player);
    }

    void OnChangeLeader(Group* group, ObjectGuid newLeaderGuid, ObjectGuid oldLeaderGuid) override
    {
        Player* player = ObjectAccessor::FindConnectedPlayer(newLeaderGuid);
        if (!player)
            player = ObjectAccessor::FindConnectedPlayer(oldLeaderGuid);

        if (!player && group)
            player = ObjectAccessor::FindConnectedPlayer(group->GetLeaderGUID());

        if (player)
            if (DungeonRun* run = GetRunForPlayer(player))
                if (IsRunActiveForFairPlay(*run))
                    MarkRunInvalid(*run, "party_changed", player);
    }

    void OnDisband(Group* group) override
    {
        if (!group)
            return;

        if (Player* player = ObjectAccessor::FindConnectedPlayer(group->GetLeaderGUID()))
            if (DungeonRun* run = GetRunForPlayer(player))
                if (IsRunActiveForFairPlay(*run))
                    MarkRunInvalid(*run, "party_changed", player);
    }
};

class go_dungeon_challenge_keystone : public GameObjectScript
{
public:
    go_dungeon_challenge_keystone() : GameObjectScript("go_dungeon_challenge_keystone") { }

    struct go_dungeon_challenge_keystoneAI : public GameObjectAI
    {
        go_dungeon_challenge_keystoneAI(GameObject* go) : GameObjectAI(go) { }

        bool OnGossipHello(Player* player) override
        {
            if (me->GetEntry() != GameObjectDungeonChallengeKeystone)
                return true;

            if (!player)
                return true;

            Map* map = player->GetMap();
            if (!map || !map->IsDungeon() || !GetDungeonInfo(map->GetId()))
            {
                player->GetSession()->SendNotification("This keystone only works inside tracked classic dungeons.");
                return true;
            }

            DungeonRun& run = GetOrCreateRun(map);
            if (run.State == RunState::WaitingReady)
                SetupStagingArea(run, player);

            OpenChallengePatchWindow(player, run);
            return true;
        }

        bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
        {
            uint32 const action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);

            if (action == ActionReady)
            {
                std::string error;
                if (!MarkPlayerReady(player, error))
                    player->GetSession()->SendNotification("%s", error.c_str());

                if (DungeonRun* run = GetRunForPlayer(player))
                {
                    if (run->State == RunState::WaitingReady)
                        ShowChallengeMenu(player, me->GetGUID());
                    else
                        CloseGossipMenuFor(player);

                    SendPatchState(player, *run, true);
                }

                return true;
            }

            if (action == ActionStatus)
            {
                if (DungeonRun* run = GetRunForPlayer(player))
                    SendPatchState(player, *run, true);
                ShowChallengeMenu(player, me->GetGUID());
                return true;
            }

            if (action == ActionRoleTank || action == ActionRoleHealer || action == ActionRoleDamage)
            {
                char const* role = action == ActionRoleTank ? "tank" : action == ActionRoleHealer ? "healer" : "damage";
                std::string error;
                if (!SetPlayerRole(player, role, error))
                    player->GetSession()->SendNotification("%s", error.c_str());

                ShowChallengeMenu(player, me->GetGUID());
                return true;
            }

            if (action == ActionAbandon)
            {
                std::string error;
                if (!AbandonRun(player, error))
                    player->GetSession()->SendNotification("%s", error.c_str());

                CloseGossipMenuFor(player);
                return true;
            }

            if (action == ActionReset)
            {
                std::string error;
                if (!ResetRunForRetry(player, error))
                    player->GetSession()->SendNotification("%s", error.c_str());

                if (DungeonRun* run = GetRunForPlayer(player))
                    SendPatchState(player, *run, true);

                ShowChallengeMenu(player, me->GetGUID());
                return true;
            }

            CloseGossipMenuFor(player);
            return true;
        }
    };

    GameObjectAI* GetAI(GameObject* go) const override
    {
        return new go_dungeon_challenge_keystoneAI(go);
    }
};

class go_dungeon_reward_chest : public GameObjectScript
{
public:
    go_dungeon_reward_chest() : GameObjectScript("go_dungeon_reward_chest") { }

    struct go_dungeon_reward_chestAI : public GameObjectAI
    {
        go_dungeon_reward_chestAI(GameObject* go) : GameObjectAI(go) { }

        bool OnGossipHello(Player* player) override
        {
            if (me->GetEntry() != GameObjectDungeonRewardChest)
                return true;

            if (!player)
                return true;

            DungeonRun* run = GetRunForPlayer(player);
            if (!run || run->State != RunState::Completed)
            {
                player->GetSession()->SendNotification("This cache is not ready to be claimed.");
                return true;
            }

            GrantRunRewards(player, *run, true);
            CloseGossipMenuFor(player);
            return true;
        }
    };

    GameObjectAI* GetAI(GameObject* go) const override
    {
        return new go_dungeon_reward_chestAI(go);
    }
};

class npc_capstone_reforger : public CreatureScript
{
public:
    npc_capstone_reforger() : CreatureScript("npc_capstone_reforger") { }

    enum Actions : uint32
    {
        ActionLowerKey = GOSSIP_ACTION_INFO_DEF + 100,
        ActionClose = GOSSIP_ACTION_INFO_DEF + 101
    };

    struct npc_capstone_reforgerAI : public ScriptedAI
    {
        npc_capstone_reforgerAI(Creature* creature) : ScriptedAI(creature) { }

        void ShowMenu(Player* player)
        {
            ClearGossipMenuFor(player);

            CapstoneInfo const* capstone = GetHighestBagCapstone(player);
            if (!capstone)
            {
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Bring me a dungeon capstone and I can lower it by one tier.", GOSSIP_SENDER_MAIN, ActionClose);
            }
            else
            {
                uint32 const targetTier = std::max<uint32>(1, capstone->Tier - 1);
                DungeonInfo const* info = GetDungeonInfoByDungeonId(capstone->DungeonId);
                CapstoneInfo const* target = info ? GetCapstoneByTier(*info, targetTier) : nullptr;
                std::string label;
                if (capstone->Tier == targetTier)
                    label = capstone->DisplayName + " is already at the lowest tier.";
                else if (target)
                    label = "Lower " + capstone->DisplayName + " into " + target->DisplayName;
                else
                    label = "Lower this dungeon capstone by one tier";

                AddGossipItemFor(player, GOSSIP_ICON_VENDOR, label, GOSSIP_SENDER_MAIN, ActionLowerKey);
            }

            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Goodbye.", GOSSIP_SENDER_MAIN, ActionClose);
            SendGossipMenuFor(player, 68, me->GetGUID());
        }

        bool OnGossipHello(Player* player) override
        {
            ShowMenu(player);
            return true;
        }

        bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
        {
            uint32 const action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);
            if (action != ActionLowerKey)
            {
                CloseGossipMenuFor(player);
                return true;
            }

            std::string error;
            uint32 fromTier = 0;
            uint32 toTier = 0;
            if (!LowerHighestBagCapstone(player, error, fromTier, toTier))
            {
                player->GetSession()->SendNotification("%s", error.c_str());
                ShowMenu(player);
                return true;
            }

            CapstoneInfo const* current = GetHighestBagCapstone(player);
            DungeonInfo const* info = current ? GetDungeonInfoByDungeonId(current->DungeonId) : nullptr;
            CapstoneInfo const* target = info ? GetCapstoneByTier(*info, toTier) : nullptr;
            std::string suffix = target ? " (" + target->DisplayName + ")." : ".";
            player->GetSession()->SendNotification("Your dungeon capstone was lowered from +%u to +%u%s",
                fromTier, toTier, suffix.c_str());
            ShowMenu(player);
            return true;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_capstone_reforgerAI(creature);
    }
};

class custom_dungeon_challenge_commandscript : public CommandScript
{
public:
    custom_dungeon_challenge_commandscript() : CommandScript("custom_dungeon_challenge_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable dungeonCommandTable =
        {
            { "ready",   HandleDungeonReadyCommand,   rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "role",    HandleDungeonRoleCommand,    rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "status",  HandleDungeonStatusCommand,  rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "abandon", HandleDungeonAbandonCommand, rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "reset",   HandleDungeonResetCommand,   rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No }
        };

        static ChatCommandTable commandTable =
        {
            { "dungeon", dungeonCommandTable }
        };

        return commandTable;
    }

    static bool HandleDungeonReadyCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        std::string error;
        if (!MarkPlayerReady(player, error))
            handler->SendSysMessage(error.c_str());

        return true;
    }

    static bool HandleDungeonRoleCommand(ChatHandler* handler, Tail args)
    {
        Player* player = handler->GetSession()->GetPlayer();

        std::string roleArg(args);
        std::istringstream stream(roleArg);
        std::string role;
        stream >> role;

        if (role.empty())
        {
            if (DungeonRun* run = GetRunForPlayer(player))
            {
                std::string current = GetPlayerRole(*run, player->GetGUID().GetCounter());
                handler->PSendSysMessage("Current role: %s. Use .dungeon role tank, .dungeon role healer, or .dungeon role dps.",
                    GetRoleDisplayName(current));
            }
            else
                handler->SendSysMessage("Use .dungeon role tank, .dungeon role healer, or .dungeon role dps inside a tracked dungeon.");

            return true;
        }

        std::string error;
        if (!SetPlayerRole(player, role, error))
            handler->SendSysMessage(error.c_str());

        return true;
    }

    static bool HandleDungeonStatusCommand(ChatHandler* handler)
    {
        SendStatus(handler->GetSession()->GetPlayer(), handler);
        return true;
    }

    static bool HandleDungeonAbandonCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        std::string error;
        if (!AbandonRun(player, error))
            handler->SendSysMessage(error.c_str());

        return true;
    }

    static bool HandleDungeonResetCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        std::string error;
        if (!ResetRunForRetry(player, error))
            handler->SendSysMessage(error.c_str());

        return true;
    }
};

bool PrepareDungeonMatchmakingLaunch(std::vector<DungeonMatchmakingLaunchMember> const& members,
    uint32 seasonId, uint32 dungeonId, uint32 capstoneTier, DungeonMatchmakingLaunchDestination& destination, std::string& error)
{
    if (members.empty())
    {
        error = "No matched players were provided for dungeon launch.";
        return false;
    }

    if (!seasonId || !dungeonId)
    {
        error = "Matchmaking did not provide a valid dungeon destination.";
        return false;
    }

    DungeonInfo const* info = GetDungeonInfoByDungeonId(dungeonId);
    if (!info || info->SeasonId != seasonId)
    {
        error = "The selected dungeon is not loaded for the active matchmaking season.";
        return false;
    }

    if (capstoneTier)
    {
        CapstoneInfo const* capstone = GetCapstoneByTier(*info, capstoneTier);
        if (!capstone || !capstone->ItemEntry)
        {
            error = "The requested capstone tier is not available for matchmaking.";
            return false;
        }

        bool hasQueuedOwner = false;
        for (DungeonMatchmakingLaunchMember const& member : members)
        {
            Player* player = ObjectAccessor::FindConnectedPlayer(ObjectGuid::Create<HighGuid::Player>(member.Guid));
            if (player && player->HasItemCount(capstone->ItemEntry, 1, false))
            {
                hasQueuedOwner = true;
                break;
            }
        }

        if (!hasQueuedOwner)
        {
            error = "The requested capstone key is no longer in the matched party's bags.";
            return false;
        }
    }

    float x = info->Placements.HasStaging ? info->Placements.StagingX : RfcChallengeStartX;
    float y = info->Placements.HasStaging ? info->Placements.StagingY : RfcChallengeStartY;
    float z = info->Placements.HasStaging ? info->Placements.StagingZ : RfcChallengeStartZ;
    float o = info->Placements.HasStaging ? info->Placements.StagingO : RfcChallengeStartO;

    uint64 const launchId = NextMatchmakingLaunchId++;
    uint32 const expiresAt = GameTime::GetGameTime() + MatchmakingLaunchLifetimeSeconds;
    std::set<ObjectGuid::LowType>& launchMembers = PendingMatchmakingLaunchMembers[launchId];
    for (DungeonMatchmakingLaunchMember const& member : members)
    {
        if (!member.Guid)
            continue;

        PendingMatchmakingLaunches[member.Guid] = { launchId, info->SeasonId, info->DungeonId, capstoneTier, expiresAt, member.Role };
        launchMembers.insert(member.Guid);
    }

    if (launchMembers.empty())
    {
        PendingMatchmakingLaunchMembers.erase(launchId);
        error = "No valid matched players were provided for dungeon launch.";
        return false;
    }

    destination.SeasonId = info->SeasonId;
    destination.DungeonId = info->DungeonId;
    destination.MapId = info->MapId;
    destination.X = x;
    destination.Y = y;
    destination.Z = z;
    destination.O = o;
    destination.Name = info->Name;
    destination.Mode = info->Mode;
    return true;
}

bool GetDungeonChallengeRunSnapshot(Map const* map, DungeonChallengeRunSnapshot& snapshot)
{
    snapshot = {};

    if (!map)
        return false;

    auto itr = Runs.find({ map->GetId(), map->GetInstanceId() });
    if (itr == Runs.end())
        return false;

    DungeonRun const& run = itr->second;
    snapshot.Active = true;
    snapshot.InProgress = run.State == RunState::InProgress;
    snapshot.DungeonId = run.DungeonId;
    snapshot.MapId = run.MapId;
    snapshot.InstanceId = run.InstanceId;
    snapshot.CapstoneTier = run.CapstoneTier;
    snapshot.ActiveAffixIds = run.ActiveAffixIds;
    return true;
}

bool ScaleDungeonChallengeSummon(Creature* creature)
{
    return ScaleDungeonChallengeSummonInternal(creature);
}

void AddSC_custom_dungeon_challenge()
{
    new custom_dungeon_challenge_worldscript();
    new custom_dungeon_challenge_playerscript();
    new custom_dungeon_challenge_unitscript();
    new custom_dungeon_challenge_groupscript();
    new go_dungeon_challenge_keystone();
    new go_dungeon_reward_chest();
    new npc_capstone_reforger();
    new custom_dungeon_challenge_commandscript();
}
