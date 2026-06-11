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

#include "DatabaseEnv.h"
#include "Config.h"
#include "Log.h"
#include "Map.h"
#include "Player.h"
#include "ScriptMgr.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <vector>

namespace
{
constexpr uint32 DefaultGhostWallMap = 0;
constexpr uint32 DefaultGhostWallEntry = 180322;
constexpr uint32 BarrierUpdateMs = 100;
constexpr float SegmentHalfLengthPerScale = 16.0f;
constexpr float SegmentHalfThicknessPerScale = 4.5f;
constexpr float PointRadiusPerScale = 7.0f;
constexpr float SegmentZTolerance = 12.0f;
constexpr float MovementEpsilon = 0.01f;
constexpr float MaxLinkedWallGap = 32.0f;

struct WallSegment
{
    float Z = 0.0f;
    float Ax = 0.0f;
    float Ay = 0.0f;
    float Bx = 0.0f;
    float By = 0.0f;
    float HalfThickness = 0.0f;
};

struct WallPoint
{
    float X = 0.0f;
    float Y = 0.0f;
    float Z = 0.0f;
    float Radius = 0.0f;
};

std::vector<WallSegment> GhostWallSegments;
std::vector<WallPoint> GhostWallPoints;
bool GhostWallsLoaded = false;

uint32 GetGhostWallMap()
{
    return sConfigMgr->GetIntDefault("PrivateServerX.GhostWall.Map", DefaultGhostWallMap);
}

uint32 GetGhostWallEntry()
{
    return sConfigMgr->GetIntDefault("PrivateServerX.GhostWall.Entry", DefaultGhostWallEntry);
}

float Square(float value)
{
    return value * value;
}

float DistanceSquared(float ax, float ay, float bx, float by)
{
    return Square(ax - bx) + Square(ay - by);
}

float Clamp01(float value)
{
    return std::max(0.0f, std::min(1.0f, value));
}

float PointSegmentDistanceSquared(float px, float py, float ax, float ay, float bx, float by)
{
    float const vx = bx - ax;
    float const vy = by - ay;
    float const lengthSquared = vx * vx + vy * vy;

    if (lengthSquared <= MovementEpsilon)
        return DistanceSquared(px, py, ax, ay);

    float const t = Clamp01(((px - ax) * vx + (py - ay) * vy) / lengthSquared);
    return DistanceSquared(px, py, ax + vx * t, ay + vy * t);
}

float Cross2D(float ax, float ay, float bx, float by)
{
    return ax * by - ay * bx;
}

bool SegmentsIntersect2D(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy)
{
    float const abx = bx - ax;
    float const aby = by - ay;
    float const cdx = dx - cx;
    float const cdy = dy - cy;
    float const denominator = Cross2D(abx, aby, cdx, cdy);

    if (std::fabs(denominator) <= 0.0001f)
        return false;

    float const acx = cx - ax;
    float const acy = cy - ay;
    float const t = Cross2D(acx, acy, cdx, cdy) / denominator;
    float const u = Cross2D(acx, acy, abx, aby) / denominator;

    return t >= 0.0f && t <= 1.0f && u >= 0.0f && u <= 1.0f;
}

float SegmentDistanceSquared2D(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy)
{
    if (SegmentsIntersect2D(ax, ay, bx, by, cx, cy, dx, dy))
        return 0.0f;

    return std::min({
        PointSegmentDistanceSquared(ax, ay, cx, cy, dx, dy),
        PointSegmentDistanceSquared(bx, by, cx, cy, dx, dy),
        PointSegmentDistanceSquared(cx, cy, ax, ay, bx, by),
        PointSegmentDistanceSquared(dx, dy, ax, ay, bx, by)
    });
}

bool CrossedGhostWall(Position const& from, Position const& to)
{
    if (GhostWallSegments.empty())
        return false;

    for (WallSegment const& wall : GhostWallSegments)
    {
        if (std::fabs(to.GetPositionZ() - wall.Z) > SegmentZTolerance &&
            std::fabs(from.GetPositionZ() - wall.Z) > SegmentZTolerance)
            continue;

        float const wallDx = wall.Bx - wall.Ax;
        float const wallDy = wall.By - wall.Ay;
        float const wallLengthSquared = wallDx * wallDx + wallDy * wallDy;
        if (wallLengthSquared <= MovementEpsilon)
            continue;

        float const fromDx = from.GetPositionX() - wall.Ax;
        float const fromDy = from.GetPositionY() - wall.Ay;
        float const toDx = to.GetPositionX() - wall.Ax;
        float const toDy = to.GetPositionY() - wall.Ay;
        float const fromSide = Cross2D(wallDx, wallDy, fromDx, fromDy);
        float const toSide = Cross2D(wallDx, wallDy, toDx, toDy);

        if (fromSide == 0.0f || toSide == 0.0f || (fromSide < 0.0f) == (toSide < 0.0f))
            continue;

        float const t = ((to.GetPositionX() - wall.Ax) * wallDx + (to.GetPositionY() - wall.Ay) * wallDy) / wallLengthSquared;
        float const fromT = (fromDx * wallDx + fromDy * wallDy) / wallLengthSquared;
        float const padding = wall.HalfThickness / std::sqrt(wallLengthSquared);

        if ((t >= -padding && t <= 1.0f + padding) || (fromT >= -padding && fromT <= 1.0f + padding))
            return true;
    }

    return false;
}

void LoadGhostWallSegments()
{
    if (GhostWallsLoaded)
        return;

    GhostWallsLoaded = true;
    GhostWallSegments.clear();
    GhostWallPoints.clear();

    QueryResult result = WorldDatabase.PQuery(
        "SELECT g.guid, g.position_x, g.position_y, g.position_z, g.orientation, COALESCE(t.size, 1) "
        "FROM gameobject g "
        "LEFT JOIN gameobject_template t ON t.entry = g.id "
        "WHERE g.id = {} AND g.map = {} "
        "ORDER BY g.guid",
        GetGhostWallEntry(), GetGhostWallMap());

    if (!result)
        return;

    std::vector<WallPoint> orderedPoints;

    do
    {
        Field* fields = result->Fetch();
        float const x = fields[1].GetFloat();
        float const y = fields[2].GetFloat();
        float const z = fields[3].GetFloat();
        float const orientation = fields[4].GetFloat();
        float const scale = std::max(0.1f, fields[5].GetFloat());
        float const halfLength = SegmentHalfLengthPerScale * scale;
        float const halfThickness = SegmentHalfThicknessPerScale * scale;

        orderedPoints.push_back({ x, y, z, PointRadiusPerScale * scale });
        GhostWallPoints.push_back(orderedPoints.back());

        for (float segmentAngle : { orientation, orientation - float(M_PI_2) })
        {
            float const dirX = std::cos(segmentAngle);
            float const dirY = std::sin(segmentAngle);
            GhostWallSegments.push_back({
                z,
                x - dirX * halfLength,
                y - dirY * halfLength,
                x + dirX * halfLength,
                y + dirY * halfLength,
                halfThickness
            });
        }
    } while (result->NextRow());

    for (std::size_t i = 1; i < orderedPoints.size(); ++i)
    {
        WallPoint const& previous = orderedPoints[i - 1];
        WallPoint const& current = orderedPoints[i];
        float const gapSquared = DistanceSquared(previous.X, previous.Y, current.X, current.Y);
        if (gapSquared > Square(MaxLinkedWallGap))
            continue;

        GhostWallSegments.push_back({
            (previous.Z + current.Z) * 0.5f,
            previous.X,
            previous.Y,
            current.X,
            current.Y,
            std::max(previous.Radius, current.Radius)
        });
    }

    TC_LOG_INFO("server.loading", "Loaded {} GM-only ghost wall barrier segments for gameobject {}.", GhostWallSegments.size(), GetGhostWallEntry());
}
}

class custom_ghost_wall_barrier_map : public WorldMapScript
{
public:
    custom_ghost_wall_barrier_map() : WorldMapScript("custom_ghost_wall_barrier_map", GetGhostWallMap()) { }

    void OnCreate(Map* /*map*/) override
    {
        LoadGhostWallSegments();
    }

    void OnPlayerEnter(Map* /*map*/, Player* player) override
    {
        LoadGhostWallSegments();

        if (player)
            _lastSafePositions[player->GetGUID()] = player->GetPosition();
    }

    void OnPlayerLeave(Map* /*map*/, Player* player) override
    {
        if (player)
            _lastSafePositions.erase(player->GetGUID());
    }

    void OnUpdate(Map* map, uint32 diff) override
    {
        if (GhostWallSegments.empty())
        {
            LoadGhostWallSegments();
            if (GhostWallSegments.empty())
                return;
        }

        _updateTimer += diff;
        if (_updateTimer < BarrierUpdateMs)
            return;

        _updateTimer = 0;

        Map::PlayerList const& players = map->GetPlayers();
        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        {
            Player* player = itr->GetSource();
            if (!player)
                continue;

            ObjectGuid const guid = player->GetGUID();
            Position const current = player->GetPosition();

            if (player->IsGameMaster())
            {
                _lastSafePositions[guid] = current;
                continue;
            }

            auto safeItr = _lastSafePositions.find(guid);
            if (safeItr == _lastSafePositions.end())
            {
                _lastSafePositions.emplace(guid, current);
                continue;
            }

            Position const& lastSafe = safeItr->second;
            if (CrossedGhostWall(lastSafe, current))
            {
                player->NearTeleportTo(lastSafe.GetPositionX(), lastSafe.GetPositionY(), lastSafe.GetPositionZ(), current.GetOrientation());
                continue;
            }

            safeItr->second = current;
        }
    }

private:
    uint32 _updateTimer = 0;
    std::unordered_map<ObjectGuid, Position> _lastSafePositions;
};

void AddSC_custom_ghost_wall_barrier()
{
    new custom_ghost_wall_barrier_map();
}
