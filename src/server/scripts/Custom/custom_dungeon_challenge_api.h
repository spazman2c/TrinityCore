#ifndef CUSTOM_DUNGEON_CHALLENGE_API_H
#define CUSTOM_DUNGEON_CHALLENGE_API_H

#include "ObjectGuid.h"
#include "Define.h"
#include <string>
#include <vector>

class Map;
class Creature;

struct DungeonMatchmakingLaunchMember
{
    ObjectGuid::LowType Guid = 0;
    std::string Role;
};

struct DungeonMatchmakingLaunchDestination
{
    uint32 SeasonId = 0;
    uint32 DungeonId = 0;
    uint32 MapId = 0;
    float X = 0.0f;
    float Y = 0.0f;
    float Z = 0.0f;
    float O = 0.0f;
    std::string Name;
    std::string Mode;
};

struct DungeonChallengeRunSnapshot
{
    bool Active = false;
    bool InProgress = false;
    uint32 DungeonId = 0;
    uint32 MapId = 0;
    uint32 InstanceId = 0;
    uint32 CapstoneTier = 0;
    std::vector<uint32> ActiveAffixIds;
};

bool PrepareDungeonMatchmakingLaunch(std::vector<DungeonMatchmakingLaunchMember> const& members,
    uint32 seasonId, uint32 dungeonId, uint32 capstoneTier, DungeonMatchmakingLaunchDestination& destination, std::string& error);
bool GetDungeonChallengeRunSnapshot(Map const* map, DungeonChallengeRunSnapshot& snapshot);
bool ScaleDungeonChallengeSummon(Creature* creature);

#endif
