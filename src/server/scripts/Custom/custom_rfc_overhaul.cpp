/*
 * Private Server X - Season 1 Ragefire Chasm encounter overhaul.
 */

#include "ScriptMgr.h"
#include "custom_dungeon_challenge_api.h"
#include "ChatPackets.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Map.h"
#include "ScriptedCreature.h"
#include "Player.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "WorldSession.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <list>
#include <map>
#include <set>
#include <sstream>
#include <string_view>
#include <vector>

namespace
{
constexpr uint32 MapRagefireChasm = 389;
constexpr float Pi = 3.14159265359f;

constexpr uint32 RfcDungeonId = 1001;
constexpr uint32 AffixCinderwake = 1001;
constexpr uint32 AffixMoltenCommand = 1002;
constexpr char const* DungeonPatchPrefix = "NSD";
constexpr char const* BossNameCorebreaker = "Gral'kor the Corebreaker";
constexpr char const* BossNameIncinerator = "Thar'goran the Incinerator";
constexpr char const* BossNameFlamebinder = "Vhal'zur the Flamebinder";
constexpr char const* BossNameSpellshade = "Skarthis the Spellshade";

enum RfcEntries : uint32
{
    NPC_WORLD_TRIGGER_LARGE     = 22517,
    NPC_RAGEFIRE_TROGG          = 11318,
    NPC_RAGEFIRE_SHAMAN         = 11319,
    NPC_EARTHBORER              = 11320,
    NPC_MOLTEN_ELEMENTAL        = 11321,
    NPC_SEARING_BLADE_CULTIST   = 11322,
    NPC_SEARING_BLADE_ENFORCER  = 11323,
    NPC_SEARING_BLADE_WARLOCK   = 11324,
    NPC_OGGLEFLINT              = 11517,
    NPC_JERGOSH                 = 11518,
    NPC_BAZZALAN                = 11519,
    NPC_TARAGAMAN               = 11520,
    NPC_STONEJAW_BREAKER        = 43310,
    NPC_EMBERLASH_PYROMANCER    = 43311,
    NPC_SEARING_BLADE_RIFTCALLER = 43312,
    NPC_RFC_MOLTEN_ELEMENTAL    = 43313
};

constexpr uint32 GO_TARAGAMAN_BINDING_WARD = 244720;

enum RfcSpells : uint32
{
    SPELL_STRIKE                = 11976,
    SPELL_LIGHTNING_BOLT        = 9532,
    SPELL_HEALING_WAVE          = 11986,
    SPELL_EARTHBORER_ACID      = 18070,
    SPELL_CURSE_OF_AGONY        = 18266,
    SPELL_SHIELD_SLAM           = 8242,
    SPELL_SUMMON_VOIDWALKER     = 12746,
    SPELL_SHADOW_BOLT           = 20791,
    SPELL_CLEAVE                = 40505,
    SPELL_CURSE_OF_WEAKNESS     = 11980,
    SPELL_IMMOLATE              = 20800,
    SPELL_SINISTER_STRIKE       = 14873,
    SPELL_DEADLY_POISON         = 2818,
    SPELL_UPPERCUT              = 18072,
    SPELL_FIRE_NOVA             = 11970,
    SPELL_GROUND_RUPTURE        = 26100,
    SPELL_INFERNO               = 19695,
    SPELL_RAIN_OF_FIRE          = 19717,
    SPELL_MAGMA_BLAST           = 20565,
    SPELL_BLAST_WAVE            = 33061,
    SPELL_SHOCKWAVE             = 33673,
    SPELL_FIERY_BOULDER_SUMMON  = 38498,
    SPELL_FIERY_BOULDER_DAMAGE  = 38513,
    SPELL_BOULDER_ASSAULT       = 44965,
    SPELL_ROCKY_GROUND_IMPACT   = 26271,
    SPELL_EARTH_RUMBLE_VISUAL   = 42427,
    SPELL_DUST_CLOUD_IMPACT     = 44468,
    SPELL_GROUND_TREMOR         = 55142,
    SPELL_GROUND_FISSURE        = 63154,
    SPELL_FLAMESTRIKE           = 42926,
    SPELL_LIVING_BOMB           = 44457,
    SPELL_LIVING_BOMB_EXPLOSION = 44461,
    SPELL_LAVA_BURST            = 51505,
    SPELL_NETHERBEAM_CHANNEL_1  = 36089,
    SPELL_NETHERBEAM_CHANNEL_2  = 36090
};

enum RfcVisualObjects : uint32
{
    GO_PSX_LAVA_FISSURE         = 244700,
    GO_PSX_BLACK_SMOKE          = 244703,
    GO_PSX_BIG_FLAME            = 244704,
    GO_PSX_RITUAL_CIRCLE        = 244706,
    GO_PSX_TRIAL_CIRCLE         = 244707,
    GO_PSX_WARNING_RUNE_A       = 244708,
    GO_PSX_WARNING_RUNE_B       = 244709,
    GO_PSX_RED_PYLON            = 244715,
    GO_PSX_DEMONIC_CRYSTAL      = 244717,
    GO_PSX_DEFILER_RUNE         = 244719
};

struct TaragamanWardNode
{
    uint32 Guid;
    float X;
    float Y;
    float Z;
    float O;
    float Radius;
};

std::array<TaragamanWardNode, 4> const TaragamanWardNodes =
{{
    { 2134900, -297.817566f, 146.825577f, -24.978935f, 0.101703f, 24.0f },
    { 2134901, -266.225220f,  96.702690f, -25.017607f, 1.201256f, 24.0f },
    { 2134902, -205.600000f, 100.400000f, -25.200000f, 5.100000f, 24.0f },
    { 2134903, -199.000000f, 155.300000f, -25.100000f, 0.650000f, 24.0f }
}};

constexpr uint8 TaragamanAllWardsMask = 0x0F;
constexpr UnitFlags TaragamanLockedUnitFlags = UnitFlags(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NON_ATTACKABLE_2 | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_UNINTERACTIBLE);
std::map<uint32, uint8> TaragamanDeactivatedWardsByInstance;
std::set<ObjectGuid> TaragamanImmortalCorehounds;

uint32 GetTaragamanInstanceKey(WorldObject const* object)
{
    if (!object)
        return 0;

    return object->GetMapId() == MapRagefireChasm ? object->GetInstanceId() : 0;
}

uint32 CountTaragamanWardMaskBits(uint8 wardMask)
{
    uint32 count = 0;
    for (std::size_t index = 0; index < TaragamanWardNodes.size(); ++index)
        if (wardMask & uint8(1u << index))
            ++count;

    return count;
}

void ResetTaragamanWardState(WorldObject const* object, bool respawnWards)
{
    uint32 const instanceKey = GetTaragamanInstanceKey(object);
    TaragamanDeactivatedWardsByInstance.erase(instanceKey);

    if (!respawnWards || !object || !object->GetMap())
        return;

    Map* map = object->GetMap();
    for (TaragamanWardNode const& node : TaragamanWardNodes)
    {
        map->Respawn(SPAWN_TYPE_GAMEOBJECT, node.Guid);

        auto bounds = map->GetGameObjectBySpawnIdStore().equal_range(node.Guid);
        for (auto itr = bounds.first; itr != bounds.second; ++itr)
        {
            if (GameObject* ward = itr->second)
            {
                ward->RemoveFlag(GO_FLAG_NOT_SELECTABLE);
                ward->SetGoState(GO_STATE_READY);
            }
        }
    }
}

void Warn(Creature* creature, std::string_view text)
{
    if (!creature || creature->GetMapId() != MapRagefireChasm)
        return;

    creature->TextEmote(text.data(), nullptr, true);
}

std::string EscapeAddonField(std::string value)
{
    for (char& character : value)
        if (character == '|' || character == '\t' || character == '\n' || character == '\r')
            character = ' ';

    return value;
}

void SendDungeonPatchMessage(Player* player, std::string const& payload)
{
    if (!player)
        return;

    WorldPackets::Chat::Chat packet;
    packet.Initialize(CHAT_MSG_WHISPER, LANG_ADDON, player, player, payload, 0, "", DEFAULT_LOCALE, DungeonPatchPrefix);
    player->SendDirectMessage(packet.Write());
}

void SendMapMechanicTimer(Creature* source, std::string const& bossName, std::string const& mechanicName, Milliseconds delay)
{
    if (!source || !source->IsInWorld() || source->GetMapId() != MapRagefireChasm)
        return;

    std::ostringstream payload;
    auto seconds = delay.count() / 1000;
    if (seconds < 0)
        seconds = 0;
    payload << "MECH|" << EscapeAddonField(bossName) << '|' << EscapeAddonField(mechanicName) << '|'
            << seconds;

    Map::PlayerList const& players = source->GetMap()->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        if (Player* player = itr->GetSource())
            SendDungeonPatchMessage(player, payload.str());
}

void ClearMapMechanicTimers(Creature* source, std::string const& bossName)
{
    if (!source || !source->IsInWorld() || source->GetMapId() != MapRagefireChasm)
        return;

    std::string const payload = "MECH_CLEAR|" + EscapeAddonField(bossName);
    Map::PlayerList const& players = source->GetMap()->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        if (Player* player = itr->GetSource())
            SendDungeonPatchMessage(player, payload);
}

void PrepareTemporaryAdd(Creature* summon, Unit* target)
{
    if (!summon)
        return;

    summon->AI()->DoZoneInCombat(summon);
    if (target)
        summon->AI()->AttackStart(target);
}

Creature* SummonNear(Creature* summoner, uint32 entry, float distance, float angleOffset, Milliseconds duration = 30s)
{
    if (!summoner)
        return nullptr;

    float const angle = summoner->GetOrientation() + angleOffset;
    float const x = summoner->GetPositionX() + std::cos(angle) * distance;
    float const y = summoner->GetPositionY() + std::sin(angle) * distance;

    return summoner->SummonCreature(entry, x, y, summoner->GetPositionZ(), summoner->GetOrientation(), TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, duration);
}

Creature* SummonManualNear(Creature* summoner, uint32 entry, float distance, float angleOffset)
{
    if (!summoner)
        return nullptr;

    float const angle = summoner->GetOrientation() + angleOffset;
    float const x = summoner->GetPositionX() + std::cos(angle) * distance;
    float const y = summoner->GetPositionY() + std::sin(angle) * distance;

    return summoner->SummonCreature(entry, x, y, summoner->GetPositionZ(), summoner->GetOrientation(), TEMPSUMMON_MANUAL_DESPAWN);
}

QuaternionData MakeRotation(float orientation)
{
    return QuaternionData(0.0f, 0.0f, std::sin(orientation / 2.0f), std::cos(orientation / 2.0f));
}

void SpawnTemporaryVisual(WorldObject* anchor, uint32 entry, float x, float y, float z, float orientation, Seconds duration)
{
    if (!anchor || !anchor->IsInWorld())
        return;

    if (entry == GO_PSX_WARNING_RUNE_A || entry == GO_PSX_WARNING_RUNE_B)
    {
        anchor->CastSpell(Position{x, y, z, orientation}, SPELL_GROUND_RUPTURE, true);
        (void)duration;
        return;
    }

    if (GameObject* visual = anchor->SummonGameObject(entry, x, y, z + 0.03f, orientation, MakeRotation(orientation), duration, GO_SUMMON_TIMED_DESPAWN))
        visual->SetGoState(GO_STATE_READY);
}

void SpawnVisualAt(WorldObject* anchor, uint32 entry, Position const& pos, Seconds duration = 5s)
{
    if (!anchor)
        return;

    SpawnTemporaryVisual(anchor, entry, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation(), duration);
}

void SpawnVisualOnUnit(WorldObject* anchor, Unit* target, uint32 entry, Seconds duration = 5s)
{
    if (!anchor || !target)
        return;

    if (entry == GO_PSX_WARNING_RUNE_A || entry == GO_PSX_WARNING_RUNE_B)
    {
        anchor->CastSpell(target, SPELL_GROUND_RUPTURE, true);
        (void)duration;
        return;
    }

    SpawnTemporaryVisual(anchor, entry, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), target->GetOrientation(), duration);
}

void SpawnVisualNear(Creature* creature, uint32 entry, float distance, float angleOffset, Seconds duration = 5s)
{
    if (!creature)
        return;

    float const angle = creature->GetOrientation() + angleOffset;
    float const x = creature->GetPositionX() + std::cos(angle) * distance;
    float const y = creature->GetPositionY() + std::sin(angle) * distance;
    SpawnTemporaryVisual(creature, entry, x, y, creature->GetPositionZ(), angle, duration);
}

void SpawnVisualCircle(Creature* creature, uint32 entry, float radius, uint8 count, Seconds duration = 5s)
{
    if (!creature || !count)
        return;

    for (uint8 i = 0; i < count; ++i)
    {
        float const angle = creature->GetOrientation() + (2.0f * Pi * float(i) / float(count));
        float const x = creature->GetPositionX() + std::cos(angle) * radius;
        float const y = creature->GetPositionY() + std::sin(angle) * radius;
        SpawnTemporaryVisual(creature, entry, x, y, creature->GetPositionZ(), angle, duration);
    }
}

void SpawnFrontalTelegraph(Creature* creature, uint32 entry, Seconds duration = 5s)
{
    if (!creature)
        return;

    for (uint8 i = 1; i <= 4; ++i)
        SpawnVisualNear(creature, entry, 2.2f * float(i), 0.0f, duration);
}

void SpawnOggleflintFrontal(Creature* creature, Seconds duration = 4s)
{
    if (!creature)
        return;

    for (uint8 i = 1; i <= 5; ++i)
    {
        float const angle = creature->GetOrientation();
        float const x = creature->GetPositionX() + std::cos(angle) * 1.8f * float(i);
        float const y = creature->GetPositionY() + std::sin(angle) * 1.8f * float(i);
        creature->CastSpell(Position{x, y, creature->GetPositionZ(), angle}, SPELL_GROUND_RUPTURE, true);

        if (i >= 2)
        {
            float const lx = -std::sin(angle);
            float const ly = std::cos(angle);
            creature->CastSpell(Position{x + lx * 1.45f, y + ly * 1.45f, creature->GetPositionZ(), angle}, SPELL_GROUND_RUPTURE, true);
            creature->CastSpell(Position{x - lx * 1.45f, y - ly * 1.45f, creature->GetPositionZ(), angle}, SPELL_GROUND_RUPTURE, true);
        }
    }

    (void)duration;
}

void SpawnOggleflintGroundVisual(Creature* creature, float x, float y, float z, float orientation, bool impact = false)
{
    if (!creature)
        return;

    creature->CastSpell(Position{x, y, z, orientation}, SPELL_GROUND_RUPTURE, true);
    creature->CastSpell(Position{x, y, z, orientation}, SPELL_GROUND_FISSURE, true);
    if (impact)
    {
        creature->CastSpell(Position{x, y, z, orientation}, SPELL_EARTH_RUMBLE_VISUAL, true);
        creature->CastSpell(Position{x, y, z, orientation}, SPELL_DUST_CLOUD_IMPACT, true);
        creature->CastSpell(Position{x, y, z, orientation}, SPELL_ROCKY_GROUND_IMPACT, true);
    }
}

void SpawnOggleflintRupture(Creature* creature, Unit* target, Seconds duration = 4s)
{
    if (!creature || !target)
        return;

    SpawnOggleflintGroundVisual(creature, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), target->GetOrientation());
    (void)duration;
}

void SpawnOggleflintCaveIn(Creature* creature, float radius, uint8 count, Seconds duration = 5s)
{
    if (!creature || !count)
        return;

    for (uint8 i = 0; i < count; ++i)
    {
        float const angle = creature->GetOrientation() + (2.0f * Pi * float(i) / float(count));
        float const x = creature->GetPositionX() + std::cos(angle) * radius;
        float const y = creature->GetPositionY() + std::sin(angle) * radius;
        SpawnOggleflintGroundVisual(creature, x, y, creature->GetPositionZ(), angle, true);
    }

    (void)duration;
}

void SpawnOggleflintTremorCircle(Creature* creature, float radius, uint8 count)
{
    if (!creature || !count)
        return;

    for (uint8 i = 0; i < count; ++i)
    {
        float const angle = creature->GetOrientation() + (2.0f * Pi * float(i) / float(count));
        float const x = creature->GetPositionX() + std::cos(angle) * radius;
        float const y = creature->GetPositionY() + std::sin(angle) * radius;
        SpawnOggleflintGroundVisual(creature, x, y, creature->GetPositionZ(), angle);
    }
}

struct ns_rfc_base_ai : public ScriptedAI
{
    explicit ns_rfc_base_ai(Creature* creature) : ScriptedAI(creature), _summons(me) { }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
        _enraged = false;
        _phase70 = false;
        _phase40 = false;
        _phase20 = false;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.Reset();
        _enraged = false;
        RefreshChallengeSnapshot();
        Schedule();
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
        ScaleDungeonChallengeSummon(summon);
        PrepareTemporaryAdd(summon, me->GetVictim());
    }

    void JustDied(Unit* /*killer*/) override
    {
        _summons.DespawnAll();
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!_phase70 && me->HealthBelowPctDamaged(70, damage))
        {
            _phase70 = true;
            OnPhase70();
        }

        if (!_phase40 && me->HealthBelowPctDamaged(40, damage))
        {
            _phase40 = true;
            OnPhase40();
        }

        if (!_phase20 && me->HealthBelowPctDamaged(20, damage))
        {
            _phase20 = true;
            OnPhase20();
        }

        if (!_enraged && me->HealthBelowPctDamaged(30, damage))
        {
            _enraged = true;
            OnSoftEnrage();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
            Execute(eventId);

        DoMeleeAttackIfReady();
    }

protected:
    virtual void Schedule() { }
    virtual void Execute(uint32 /*eventId*/) { }
    virtual void OnPhase70() { }
    virtual void OnPhase40() { }
    virtual void OnPhase20() { }
    virtual void OnSoftEnrage() { }

    void RefreshChallengeSnapshot()
    {
        _challenge = {};
        GetDungeonChallengeRunSnapshot(me ? me->GetMap() : nullptr, _challenge);
    }

    uint32 GetCapstoneTier()
    {
        RefreshChallengeSnapshot();
        return _challenge.DungeonId == RfcDungeonId ? _challenge.CapstoneTier : 0;
    }

    bool IsCapstoneAtLeast(uint32 tier)
    {
        return GetCapstoneTier() >= tier;
    }

    bool HasAffix(uint32 affixId)
    {
        RefreshChallengeSnapshot();
        return std::find(_challenge.ActiveAffixIds.begin(), _challenge.ActiveAffixIds.end(), affixId) != _challenge.ActiveAffixIds.end();
    }

    void Say(uint8 groupId, std::string_view fallback)
    {
        Talk(groupId);
        (void)fallback;
    }

    EventMap _events;
    SummonList _summons;
    DungeonChallengeRunSnapshot _challenge;
    bool _enraged = false;
    bool _phase70 = false;
    bool _phase40 = false;
    bool _phase20 = false;
};

enum CommonEvents : uint32
{
    EVENT_1 = 1,
    EVENT_2,
    EVENT_3,
    EVENT_4,
    EVENT_5,
    EVENT_6,
    EVENT_RESOLVE_1,
    EVENT_RESOLVE_2,
    EVENT_RESOLVE_3,
    EVENT_RESOLVE_4,
    EVENT_RESOLVE_5,
    EVENT_RESOLVE_6
};

enum RfcTexts : uint8
{
    SAY_AGGRO = 0,
    SAY_PHASE_70 = 1,
    SAY_PHASE_40 = 2,
    SAY_PHASE_20 = 3,
    EMOTE_MAJOR_1 = 4,
    EMOTE_MAJOR_2 = 5,
    EMOTE_MAJOR_3 = 6,
    SAY_DEATH = 7
};

class boss_ns_rfc_oggleflint : public CreatureScript
{
public:
    boss_ns_rfc_oggleflint() : CreatureScript("boss_ns_rfc_oggleflint") { }

    struct boss_ns_rfc_oggleflintAI : public ns_rfc_base_ai
    {
        using ns_rfc_base_ai::ns_rfc_base_ai;

        void Reset() override
        {
            ns_rfc_base_ai::Reset();
            ClearMapMechanicTimers(me, BossNameCorebreaker);
            _fallingRubbleSpots.clear();
            _caveInSpots.clear();
            _slamO = 0.0f;
            _shatterO = 0.0f;
        }

        void JustDied(Unit* killer) override
        {
            ns_rfc_base_ai::JustDied(killer);
            ClearMapMechanicTimers(me, BossNameCorebreaker);
        }

        void Schedule() override
        {
            Say(SAY_AGGRO, "You hear that? The stone itself wants you buried!");
            SummonStartingHounds();
            ScheduleMechanic(EVENT_1, 5s, "Stonebreaker Combo");
            ScheduleMechanic(EVENT_2, 11s, "Shatterline");
            ScheduleMechanic(EVENT_3, 17s, "Falling Rubble");
            ScheduleMechanic(EVENT_4, 29s, "Trogg Warcall");
        }

        void Execute(uint32 eventId) override
        {
            switch (eventId)
            {
                case EVENT_1:
                    BeginStonebreakerCombo();
                    _events.ScheduleEvent(EVENT_RESOLVE_1, 1800ms);
                    ScheduleMechanic(EVENT_1, _phase20 ? 8s : (_phase40 ? 10s : 14s), "Stonebreaker Combo");
                    break;
                case EVENT_2:
                    BeginShatterline();
                    _events.ScheduleEvent(EVENT_RESOLVE_2, 2600ms);
                    ScheduleMechanic(EVENT_2, _phase20 ? 14s : (_phase40 ? 17s : 22s), "Shatterline");
                    break;
                case EVENT_3:
                    BeginFallingRubble(GetFallingRubbleCount());
                    _events.ScheduleEvent(EVENT_RESOLVE_3, 3200ms);
                    ScheduleMechanic(EVENT_3, GetFallingRubbleCooldown(), "Falling Rubble");
                    break;
                case EVENT_4:
                    BeginTroggWarcall();
                    ScheduleMechanic(EVENT_4, GetWarcallCooldown(), "Trogg Warcall");
                    break;
                case EVENT_5:
                    BeginCaveIn();
                    _events.ScheduleEvent(EVENT_RESOLVE_5, 3600ms);
                    ScheduleMechanic(EVENT_5, GetCaveInCooldown(), "Cave-In");
                    break;
                case EVENT_RESOLVE_1:
                    ResolveStonebreakerCombo();
                    break;
                case EVENT_RESOLVE_2:
                    ResolveShatterline();
                    break;
                case EVENT_RESOLVE_3:
                    ResolveFallingRubble();
                    break;
                case EVENT_RESOLVE_5:
                    ResolveCaveIn();
                    break;
                default:
                    break;
            }
        }

        void OnPhase70() override
        {
            Say(SAY_PHASE_70, "The roof breaks before I do!");
            ScheduleMechanic(EVENT_5, 4s, "Cave-In");
            ScheduleMechanic(EVENT_3, 8s, "Falling Rubble");
        }

        void OnPhase40() override
        {
            Say(SAY_PHASE_40, "Face me, then fall!");
            ScheduleMechanic(EVENT_1, 4s, "Stonebreaker Combo");
            ScheduleMechanic(EVENT_2, 7s, "Shatterline");
            if (IsCapstoneAtLeast(10))
                ScheduleMechanic(EVENT_5, 8s, "Cave-In");
        }

        void OnPhase20() override
        {
            Say(SAY_PHASE_20, "Every trogg in the chasm, to me!");
            BeginTroggWarcall();
            ScheduleMechanic(EVENT_4, 6s, "Trogg Warcall");
            ScheduleMechanic(EVENT_5, 9s, "Cave-In");
        }

        void OnSoftEnrage() override
        {
            Warn(me, "Gral'kor's fury shakes loose stone overhead.");
            ScheduleMechanic(EVENT_1, 3s, "Stonebreaker Combo");
            ScheduleMechanic(EVENT_4, 5s, "Trogg Warcall");
        }

        void ScheduleMechanic(uint32 eventId, Milliseconds delay, std::string const& name)
        {
            _events.ScheduleEvent(eventId, delay);
            SendMapMechanicTimer(me, BossNameCorebreaker, name, delay);
        }

        void SummonTroggWave(uint8 count)
        {
            for (uint8 i = 0; i < count; ++i)
            {
                float const offset = (float(i) - float(count - 1) / 2.0f) * 0.85f;
                float const angle = me->GetOrientation() + Pi + offset;
                float const x = me->GetPositionX() + std::cos(angle) * 7.0f;
                float const y = me->GetPositionY() + std::sin(angle) * 7.0f;
                SpawnOggleflintGroundVisual(me, x, y, me->GetPositionZ(), angle, true);
                if (Creature* trogg = SummonNear(me, NPC_RAGEFIRE_TROGG, 7.0f, Pi + offset, 35s))
                {
                    if (IsCapstoneAtLeast(7))
                    {
                        uint32 const maxHealth = std::max<uint32>(1, uint32(float(trogg->GetMaxHealth()) * 0.78f));
                        trogg->SetMaxHealth(maxHealth);
                        trogg->SetHealth(maxHealth);
                    }
                }
            }
        }

        void SummonStartingHounds()
        {
            Warn(me, "Two Cindermaw Core Hounds begin the fight beside Gral'kor.");
            for (float offset : { -0.65f, 0.65f })
            {
                SpawnOggleflintGroundVisual(me, me->GetPositionX() + std::cos(me->GetOrientation() + Pi + offset) * 6.0f,
                    me->GetPositionY() + std::sin(me->GetOrientation() + Pi + offset) * 6.0f, me->GetPositionZ(), me->GetOrientation() + Pi + offset, true);
                SummonNear(me, NPC_RAGEFIRE_TROGG, 6.0f, Pi + offset, 10min);
            }
        }

        void BeginStonebreakerCombo()
        {
            Say(EMOTE_MAJOR_1, "Gral'kor raises his mace. Move from the frontal smash!");
            if (Unit* victim = me->GetVictim())
                me->SetFacingToObject(victim);

            _slamO = me->GetOrientation();
            SpawnOggleflintFrontal(me, 3s);
            SpawnOggleflintTremorCircle(me, 2.8f, 7);
        }

        void ResolveStonebreakerCombo()
        {
            uint32 hits = 0;
            float const fx = std::cos(_slamO);
            float const fy = std::sin(_slamO);
            float const lx = -std::sin(_slamO);
            float const ly = std::cos(_slamO);

            for (Player* player : GetAlivePlayers(16.0f))
            {
                float const dx = player->GetPositionX() - me->GetPositionX();
                float const dy = player->GetPositionY() - me->GetPositionY();
                float const along = dx * fx + dy * fy;
                float const lateral = std::fabs(dx * lx + dy * ly);
                if (along >= 0.0f && along <= 10.5f && lateral <= 3.2f)
                {
                    ++hits;
                    DealOggleflintDamage(player, GetStonebreakerDamage());
                    player->CastSpell(player, SPELL_UPPERCUT, true);
                }
            }

            DoCastVictim(SPELL_CLEAVE);
            if (!hits)
                Warn(me, "Gral'kor's mace pulverizes empty stone.");
        }

        void BeginShatterline()
        {
            Warn(me, "Cracks split the floor in front of Gral'kor.");
            if (Unit* victim = me->GetVictim())
                me->SetFacingToObject(victim);

            _shatterO = me->GetOrientation();
            uint8 const lanes = GetShatterlineLaneCount();
            for (uint8 lane = 0; lane < lanes; ++lane)
            {
                float const offset = (float(lane) - float(lanes - 1) / 2.0f) * GetShatterlineLaneSpacing();
                SpawnShatterLane(_shatterO, offset, 4s);
            }
        }

        void ResolveShatterline()
        {
            uint8 const lanes = GetShatterlineLaneCount();
            float const fx = std::cos(_shatterO);
            float const fy = std::sin(_shatterO);
            float const lx = -std::sin(_shatterO);
            float const ly = std::cos(_shatterO);

            for (Player* player : GetAlivePlayers(24.0f))
            {
                float const dx = player->GetPositionX() - me->GetPositionX();
                float const dy = player->GetPositionY() - me->GetPositionY();
                float const along = dx * fx + dy * fy;
                float const lateral = dx * lx + dy * ly;
                if (along < 2.0f || along > 20.0f)
                    continue;

                for (uint8 lane = 0; lane < lanes; ++lane)
                {
                    float const center = (float(lane) - float(lanes - 1) / 2.0f) * GetShatterlineLaneSpacing();
                    if (std::fabs(lateral - center) <= 1.0f)
                    {
                        DealOggleflintDamage(player, GetShatterlineDamage());
                        break;
                    }
                }
            }
        }

        void BeginFallingRubble(uint8 count)
        {
            Say(EMOTE_MAJOR_2, "Loose stone falls from above. Keep moving!");
            _fallingRubbleSpots.clear();
            for (uint8 i = 0; i < count; ++i)
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 45.0f, true))
                {
                    Position pos(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), target->GetOrientation());
                    _fallingRubbleSpots.push_back(pos);
                    SpawnOggleflintRupture(me, target, 4s);
                }
        }

        void ResolveFallingRubble()
        {
            ResolveRubbleSpots(_fallingRubbleSpots, GetRubbleRadius(), GetRubbleDamage());
            _fallingRubbleSpots.clear();
        }

        void BeginTroggWarcall()
        {
            Say(EMOTE_MAJOR_3, "Troggs swarm the backline. Burn them down!");
            float const left = me->GetOrientation() + Pi - 0.9f;
            float const right = me->GetOrientation() + Pi + 0.9f;
            SpawnOggleflintGroundVisual(me, me->GetPositionX() + std::cos(left) * 7.0f, me->GetPositionY() + std::sin(left) * 7.0f, me->GetPositionZ(), left, true);
            SpawnOggleflintGroundVisual(me, me->GetPositionX() + std::cos(right) * 7.0f, me->GetPositionY() + std::sin(right) * 7.0f, me->GetPositionZ(), right, true);
            SummonTroggWave(GetWarcallAddCount());
        }

        void BeginCaveIn()
        {
            Warn(me, "The ceiling buckles. Leave the boss and dodge the cave-in markers.");
            _caveInSpots.clear();
            SpawnOggleflintCaveIn(me, GetCaveInRingRadius(), GetCaveInRingCount(), 5s);
            for (Player* player : GetAlivePlayers(45.0f))
            {
                Position pos(player->GetPositionX(), player->GetPositionY(), player->GetPositionZ(), player->GetOrientation());
                _caveInSpots.push_back(pos);
                SpawnOggleflintGroundVisual(me, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
            }

            while (_caveInSpots.size() < GetCaveInMinimumMarkers())
            {
                float const angle = me->GetOrientation() + (2.0f * Pi * float(_caveInSpots.size()) / float(GetCaveInMinimumMarkers()));
                float const x = me->GetPositionX() + std::cos(angle) * 6.0f;
                float const y = me->GetPositionY() + std::sin(angle) * 6.0f;
                Position pos(x, y, me->GetPositionZ(), angle);
                _caveInSpots.push_back(pos);
                SpawnOggleflintGroundVisual(me, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
            }
        }

        void ResolveCaveIn()
        {
            ResolveRubbleSpots(_caveInSpots, GetCaveInMarkerRadius(), GetCaveInMarkerDamage());
            _caveInSpots.clear();
            for (Player* player : GetAlivePlayers(8.0f))
                DealOggleflintDamage(player, GetCaveInCloseDamage());
        }

        std::vector<Player*> GetAlivePlayers(float range)
        {
            std::vector<Player*> players;
            if (!me->GetMap())
                return players;

            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
                if (Player* player = itr->GetSource())
                    if (player->IsAlive() && player->GetDistance(me) <= range && IsInsideOggleflintRoom(player))
                        players.push_back(player);

            return players;
        }

        std::vector<Player*> GetAlivePlayersNear(float x, float y, float z, float radius)
        {
            std::vector<Player*> players;
            if (!me->GetMap())
                return players;

            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
                if (Player* player = itr->GetSource())
                    if (player->IsAlive() && player->GetDistance(x, y, z) <= radius && IsInsideOggleflintRoom(player))
                        players.push_back(player);

            return players;
        }

        bool IsInsideOggleflintRoom(WorldObject const* object) const
        {
            if (!object || object->GetMapId() != MapRagefireChasm)
                return false;

            float const x = object->GetPositionX();
            float const y = object->GetPositionY();
            float const z = object->GetPositionZ();
            return x >= -185.0f && x <= -115.0f && y >= 5.0f && y <= 75.0f && z >= -50.0f && z <= -25.0f;
        }

        void DealOggleflintDamage(Player* player, uint32 damage)
        {
            if (!player || !player->IsAlive())
                return;

            Unit::DealDamage(me, player, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        }

        void ResolveRubbleSpots(std::vector<Position> const& spots, float radius, uint32 damage)
        {
            for (Position const& pos : spots)
            {
                SpawnOggleflintGroundVisual(me, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation(), true);
                for (Player* player : GetAlivePlayersNear(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), radius))
                    DealOggleflintDamage(player, damage);
            }
        }

        uint32 ScaleOggleflintDamage(uint32 baseDamage, uint32 perTierDamage, uint32 phase20Bonus = 0)
        {
            uint32 const tier = std::min<uint32>(10, GetCapstoneTier());
            return baseDamage + perTierDamage * tier + (_phase20 ? phase20Bonus : 0);
        }

        uint32 GetStonebreakerDamage() { return ScaleOggleflintDamage(950, 95, 250); }

        uint8 GetShatterlineLaneCount() { return IsCapstoneAtLeast(10) ? 5 : 3; }
        float GetShatterlineLaneSpacing() { return IsCapstoneAtLeast(10) ? 2.45f : 2.85f; }
        uint32 GetShatterlineDamage() { return ScaleOggleflintDamage(720, 75, 180); }

        uint8 GetFallingRubbleCount()
        {
            uint8 count = 3;
            if (_phase40 || IsCapstoneAtLeast(4))
                ++count;
            if (IsCapstoneAtLeast(10))
                ++count;
            return count;
        }

        Milliseconds GetFallingRubbleCooldown() { return _phase20 ? 13s : (_phase70 ? 16s : 22s); }
        float GetRubbleRadius() { return IsCapstoneAtLeast(7) ? 4.4f : 3.4f; }
        uint32 GetRubbleDamage() { return ScaleOggleflintDamage(760, 80, 210); }

        uint8 GetWarcallAddCount() { return IsCapstoneAtLeast(10) ? 5 : (IsCapstoneAtLeast(4) ? 3 : 2); }
        Milliseconds GetWarcallCooldown() { return _phase20 ? 26s : (_phase40 ? 33s : 42s); }

        float GetCaveInRingRadius() { return IsCapstoneAtLeast(10) ? 7.2f : 6.4f; }
        uint8 GetCaveInRingCount() { return IsCapstoneAtLeast(10) ? 10 : (IsCapstoneAtLeast(7) ? 8 : 6); }
        uint8 GetCaveInMinimumMarkers() { return IsCapstoneAtLeast(10) ? 5 : (IsCapstoneAtLeast(7) ? 4 : 3); }
        float GetCaveInMarkerRadius() { return IsCapstoneAtLeast(7) ? 4.2f : 3.3f; }
        uint32 GetCaveInMarkerDamage() { return ScaleOggleflintDamage(700, 75, 180); }
        uint32 GetCaveInCloseDamage() { return ScaleOggleflintDamage(520, 55, 140); }
        Milliseconds GetCaveInCooldown() { return _phase20 ? 22s : (_phase40 ? 28s : 34s); }

        void SpawnShatterLane(float orientation, float lateralOffset, Seconds duration)
        {
            float const fx = std::cos(orientation);
            float const fy = std::sin(orientation);
            float const lx = -std::sin(orientation);
            float const ly = std::cos(orientation);

            for (uint8 i = 1; i <= 7; ++i)
            {
                float const distance = 2.8f + float(i) * 2.4f;
                float const x = me->GetPositionX() + fx * distance + lx * lateralOffset;
                float const y = me->GetPositionY() + fy * distance + ly * lateralOffset;
                me->CastSpell(Position{x, y, me->GetPositionZ(), orientation}, SPELL_GROUND_RUPTURE, true);
            }

            (void)duration;
        }

        std::vector<Position> _fallingRubbleSpots;
        std::vector<Position> _caveInSpots;
        float _slamO = 0.0f;
        float _shatterO = 0.0f;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new boss_ns_rfc_oggleflintAI(creature);
    }
};

class boss_ns_rfc_taragaman : public CreatureScript
{
public:
    boss_ns_rfc_taragaman() : CreatureScript("boss_ns_rfc_taragaman") { }

    struct boss_ns_rfc_taragamanAI : public ns_rfc_base_ai
    {
        using ns_rfc_base_ai::ns_rfc_base_ai;

        void Reset() override
        {
            ns_rfc_base_ai::Reset();
            ClearMapMechanicTimers(me, BossNameIncinerator);
            DespawnImmortalCorehounds();
            ResetTaragamanWardState(me, true);
            _locked = true;
            _lockPulseTimer = 1s;
            _moltenBrandX = 0.0f;
            _moltenBrandY = 0.0f;
            _moltenBrandZ = 0.0f;
            _moltenBrandTarget.Clear();
            _soakX = 0.0f;
            _soakY = 0.0f;
            _soakZ = 0.0f;
            me->SetObjectScale(1.0f);
            ApplyLockState();
        }

        void JustDied(Unit* killer) override
        {
            ns_rfc_base_ai::JustDied(killer);
            ClearMapMechanicTimers(me, BossNameIncinerator);
            DespawnImmortalCorehounds();
            ResetTaragamanWardState(me, false);
            SetUnlocked();
        }

        void AttackStart(Unit* target) override
        {
            if (_locked)
                return;

            ScriptedAI::AttackStart(target);
        }

        void JustEngagedWith(Unit* who) override
        {
            if (_locked)
            {
                me->AttackStop();
                me->CombatStop(true);
                return;
            }

            ns_rfc_base_ai::JustEngagedWith(who);
        }

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType damageType, SpellInfo const* spellInfo) override
        {
            if (_locked)
            {
                damage = 0;
                if (attacker && attacker->GetTypeId() == TYPEID_PLAYER)
                    if (Player* player = attacker->ToPlayer())
                        player->GetSession()->SendNotification("Thar'goran is bound by four Flame Wards. Clear each pack and disable its ward.");
                return;
            }

            ns_rfc_base_ai::DamageTaken(attacker, damage, damageType, spellInfo);
        }

        void DoAction(int32 action) override
        {
            if (action == 1)
                TryUnlockTaragaman(true);
        }

        void Schedule() override
        {
            Say(SAY_AGGRO, "Thar'goran's fel fire ignites the platform.");
            ScheduleMechanic(EVENT_1, 5s, "Burning Claw");
            ScheduleMechanic(EVENT_2, 10s, "Expanding Fire Ring");
            ScheduleMechanic(EVENT_3, 16s, "Molten Brand");
            ScheduleMechanic(EVENT_4, 25s, "Lava Waves");
            ScheduleMechanic(EVENT_5, 38s, "Molten Soak");
            ScheduleMechanic(EVENT_6, 12s, "Core Hounds");
        }

        void Execute(uint32 eventId) override
        {
            switch (eventId)
            {
                case EVENT_1:
                    ResolveBurningClaw();
                    ScheduleMechanic(EVENT_1, _phase20 ? 7s : (_phase40 ? 10s : 13s), "Burning Claw");
                    break;
                case EVENT_2:
                    Say(EMOTE_MAJOR_1, "Thar'goran gathers fire into an expanding ring. Get out.");
                    SpawnVisualCircle(me, GO_PSX_TRIAL_CIRCLE, 3.8f, 8, 5s);
                    SpawnTaragamanFireRing(5.8f, 10, 5s, false);
                    _events.ScheduleEvent(EVENT_RESOLVE_1, 2800ms);
                    ScheduleMechanic(EVENT_2, _phase20 ? 17s : (_phase40 ? 21s : 26s), "Expanding Fire Ring");
                    break;
                case EVENT_RESOLVE_1:
                    ResolveExpandingFireRing(6.2f, false);
                    if (IsCapstoneAtLeast(4))
                    {
                        SpawnTaragamanFireRing(8.0f, 12, 4s, true);
                        _events.ScheduleEvent(EVENT_RESOLVE_4, 3200ms);
                    }
                    break;
                case EVENT_3:
                    BeginMoltenBrand();
                    _events.ScheduleEvent(EVENT_RESOLVE_5, 3600ms);
                    ScheduleMechanic(EVENT_3, _phase20 ? 11s : (_phase70 ? 14s : 18s), "Molten Brand");
                    break;
                case EVENT_4:
                    Say(EMOTE_MAJOR_3, "Thar'goran tears open two waves of fel flame.");
                    SpawnFlameWaveTelegraphs();
                    _events.ScheduleEvent(EVENT_RESOLVE_2, 2200ms);
                    _events.ScheduleEvent(EVENT_RESOLVE_2, 6200ms);
                    ScheduleMechanic(EVENT_4, _phase20 ? 25s : (_phase40 ? 34s : 43s), "Lava Waves");
                    break;
                case EVENT_RESOLVE_2:
                    ResolveLavaWaves();
                    break;
                case EVENT_5:
                    BeginMoltenSoak();
                    _events.ScheduleEvent(EVENT_RESOLVE_3, 3500ms);
                    ScheduleMechanic(EVENT_5, _phase20 ? 26s : 36s, "Molten Soak");
                    break;
                case EVENT_RESOLVE_3:
                    ResolveMoltenSoak();
                    if (IsCapstoneAtLeast(10))
                        SummonMoltenGuards(2);
                    break;
                case EVENT_RESOLVE_4:
                    ResolveExpandingFireRing(8.3f, true);
                    break;
                case EVENT_RESOLVE_5:
                    ResolveMoltenBrand();
                    break;
                case EVENT_6:
                    EnsureImmortalCorehounds();
                    ScheduleMechanic(EVENT_6, _phase20 ? 22s : 30s, "Core Hounds");
                    break;
                default:
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (_locked)
            {
                me->SetReactState(REACT_PASSIVE);
                me->AttackStop();
                me->CombatStop(true);
                _events.Update(diff);
                _lockPulseTimer -= Milliseconds(diff);
                if (_lockPulseTimer <= 0ms)
                {
                    TryUnlockTaragaman(false);
                    PulseBindingVisuals();
                    _lockPulseTimer = 8s;
                }
                return;
            }

            ns_rfc_base_ai::UpdateAI(diff);
        }

        void OnPhase70() override
        {
            Say(SAY_PHASE_70, "Thar'goran's fire begins chasing the group.");
            ScheduleMechanic(EVENT_3, 4s, "Molten Brand");
            if (IsCapstoneAtLeast(10))
                ScheduleMechanic(EVENT_5, 8s, "Molten Soak");
        }

        void OnPhase40() override
        {
            Say(SAY_PHASE_40, "Thar'goran opens a molten soak. Group up, then move.");
            _events.DelayEvents(6s);
            ScheduleMechanic(EVENT_5, 3s, "Molten Soak");
        }

        void OnPhase20() override
        {
            Say(SAY_PHASE_20, "Thar'goran enters a final burn. Fire waves accelerate.");
            ScheduleMechanic(EVENT_2, 3s, "Expanding Fire Ring");
            ScheduleMechanic(EVENT_4, 8s, "Lava Waves");
            if (IsCapstoneAtLeast(10))
                ScheduleMechanic(EVENT_5, 12s, "Molten Soak");
            ScheduleMechanic(EVENT_6, 6s, "Core Hounds");
        }

        void OnSoftEnrage() override
        {
            Warn(me, "Thar'goran's hunger boils over.");
            ScheduleMechanic(EVENT_2, 3s, "Expanding Fire Ring");
            ScheduleMechanic(EVENT_4, 10s, "Lava Waves");
        }

        void ScheduleMechanic(uint32 eventId, Milliseconds delay, std::string const& name)
        {
            _events.ScheduleEvent(eventId, delay);
            SendMapMechanicTimer(me, BossNameIncinerator, name, delay);
        }

        void ApplyLockState()
        {
            me->SetReactState(REACT_PASSIVE);
            me->AttackStop();
            me->CombatStop(true);
            me->SetUnitFlag(TaragamanLockedUnitFlags);
            Warn(me, "Four Flame Wards bind Thar'goran. Clear the room and disable the wards.");
        }

        void SetUnlocked()
        {
            _locked = false;
            me->RemoveUnitFlag(TaragamanLockedUnitFlags);
            me->SetReactState(REACT_AGGRESSIVE);
        }

        void TryUnlockTaragaman(bool announceFailure)
        {
            uint32 const instanceKey = GetTaragamanInstanceKey(me);
            uint8 const wardMask = TaragamanDeactivatedWardsByInstance[instanceKey];
            if (wardMask == TaragamanAllWardsMask && !HasAliveTaragamanRoomCreature())
            {
                if (_locked)
                {
                    SetUnlocked();
                    Warn(me, "Thar'goran's bindings collapse. The Incinerator is vulnerable.");
                    SpawnVisualCircle(me, GO_PSX_BIG_FLAME, 6.8f, 10, 7s);
                    SpawnVisualCircle(me, GO_PSX_LAVA_FISSURE, 4.2f, 6, 7s);
                }
                return;
            }

            if (announceFailure)
                Warn(me, "Thar'goran remains bound. Disable every Flame Ward after its pack is dead.");
        }

        bool IsTaragamanRoomCreature(Creature* creature) const
        {
            if (!creature || !creature->IsAlive() || creature->IsSummon() || creature->GetEntry() == NPC_TARAGAMAN)
                return false;

            switch (creature->GetEntry())
            {
                case NPC_SEARING_BLADE_CULTIST:
                case NPC_SEARING_BLADE_ENFORCER:
                case NPC_SEARING_BLADE_WARLOCK:
                case NPC_EMBERLASH_PYROMANCER:
                    break;
                default:
                    return false;
            }

            float const x = creature->GetPositionX();
            float const y = creature->GetPositionY();
            return x >= -305.0f && x <= -180.0f && y >= 85.0f && y <= 170.0f;
        }

        bool HasAliveTaragamanRoomCreature()
        {
            for (uint32 entry : { NPC_SEARING_BLADE_CULTIST, NPC_SEARING_BLADE_ENFORCER, NPC_SEARING_BLADE_WARLOCK, NPC_EMBERLASH_PYROMANCER })
            {
                std::list<Creature*> creatures;
                GetCreatureListWithEntryInGrid(creatures, me, entry, 95.0f);
                for (Creature* creature : creatures)
                    if (IsTaragamanRoomCreature(creature))
                        return true;
            }

            return false;
        }

        void PulseBindingVisuals()
        {
            if (!_locked)
                return;

            for (TaragamanWardNode const& node : TaragamanWardNodes)
            {
                if (TaragamanDeactivatedWardsByInstance[GetTaragamanInstanceKey(me)] & (1 << (&node - &TaragamanWardNodes[0])))
                    continue;

                SpawnWardBeam(node, (&node - &TaragamanWardNodes[0]) % 2 == 0 ? SPELL_NETHERBEAM_CHANNEL_1 : SPELL_NETHERBEAM_CHANNEL_2, 7s);
            }
        }

        void SpawnWardBeam(TaragamanWardNode const& node, uint32 spellId, Seconds duration)
        {
            if (!me->IsAlive())
                return;

            if (Creature* trigger = me->SummonCreature(NPC_WORLD_TRIGGER_LARGE, node.X, node.Y, node.Z + 1.15f, node.O, TEMPSUMMON_TIMED_DESPAWN, duration))
            {
                trigger->SetReactState(REACT_PASSIVE);
                trigger->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NON_ATTACKABLE_2 | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_UNINTERACTIBLE);
                trigger->SetFacingToObject(me);
                trigger->CastSpell(trigger, spellId);
            }
        }

        std::vector<Player*> GetAlivePlayers(float range)
        {
            std::vector<Player*> players;
            if (!me->GetMap())
                return players;

            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
                if (Player* player = itr->GetSource())
                    if (player->IsAlive() && player->GetDistance(me) <= range)
                        players.push_back(player);

            return players;
        }

        std::vector<Player*> GetAlivePlayersNear(float x, float y, float z, float radius)
        {
            std::vector<Player*> players;
            if (!me->GetMap())
                return players;

            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
                if (Player* player = itr->GetSource())
                    if (player->IsAlive() && player->GetDistance(x, y, z) <= radius)
                        players.push_back(player);

            return players;
        }

        void DealTaragamanFire(Player* player, uint8 healthPct, uint32 minimum, bool visual = true)
        {
            if (!player || !player->IsAlive())
                return;

            if (visual)
                player->CastSpell(player, SPELL_IMMOLATE, true);

            uint32 const damage = std::max<uint32>(minimum, player->CountPctFromMaxHealth(healthPct));
            Unit::DealDamage(me, player, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE, nullptr, false);
        }

        void CastTaragamanGroundSpell(uint32 spellId, float x, float y, float z, float orientation = 0.0f)
        {
            me->CastSpell(Position{x, y, z, orientation}, spellId, true);
        }

        void CastTaragamanGroundSpell(uint32 spellId, Position const& pos)
        {
            CastTaragamanGroundSpell(spellId, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
        }

        void SpawnTaragamanFireRing(float radius, uint8 count, Seconds duration, bool flamestrike)
        {
            if (!count)
                return;

            for (uint8 i = 0; i < count; ++i)
            {
                float const angle = me->GetOrientation() + (2.0f * Pi * float(i) / float(count));
                float const x = me->GetPositionX() + std::cos(angle) * radius;
                float const y = me->GetPositionY() + std::sin(angle) * radius;
                SpawnTemporaryVisual(me, GO_PSX_BIG_FLAME, x, y, me->GetPositionZ(), angle, duration);
                CastTaragamanGroundSpell(flamestrike ? SPELL_FLAMESTRIKE : SPELL_RAIN_OF_FIRE, x, y, me->GetPositionZ(), angle);
            }
        }

        void ResolveBurningClaw()
        {
            if (Unit* victim = me->GetVictim())
            {
                SpawnVisualOnUnit(me, victim, GO_PSX_BIG_FLAME, 3s);
                SpawnVisualOnUnit(me, victim, GO_PSX_LAVA_FISSURE, 3s);
                me->CastSpell(victim, SPELL_MAGMA_BLAST, true);
                me->CastSpell(victim, SPELL_LAVA_BURST, true);
                DoCastVictim(SPELL_UPPERCUT);
                if (Player* player = victim->ToPlayer())
                    DealTaragamanFire(player, _phase20 ? 14 : 10, 450);
                else
                    DoCastVictim(SPELL_IMMOLATE);
            }
        }

        void ResolveExpandingFireRing(float radius, bool outerBurst)
        {
            uint32 hits = 0;
            me->CastSpell(me, outerBurst ? SPELL_INFERNO : SPELL_BLAST_WAVE, true);
            SpawnTaragamanFireRing(radius, outerBurst ? 14 : 10, 4s, true);
            for (Player* player : GetAlivePlayers(radius + 1.0f))
            {
                float const distance = player->GetDistance(me);
                if (distance <= radius && distance >= (outerBurst ? 5.5f : 2.2f))
                {
                    ++hits;
                    DealTaragamanFire(player, outerBurst ? 20 : 16, outerBurst ? 900 : 650);
                }
            }

            if (!hits)
                Warn(me, outerBurst ? "The outer fire ring burns out harmlessly." : "The fire ring expands through empty stone.");
        }

        void BeginMoltenBrand()
        {
            Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 45.0f, true);
            if (!target)
                target = me->GetVictim();

            if (!target)
                return;

            Say(EMOTE_MAJOR_2, "Molten Brand marks a player. Spread before it bursts.");
            _moltenBrandX = target->GetPositionX();
            _moltenBrandY = target->GetPositionY();
            _moltenBrandZ = target->GetPositionZ();
            _moltenBrandTarget = target->GetGUID();
            SpawnVisualOnUnit(me, target, GO_PSX_BIG_FLAME, 5s);
            SpawnVisualOnUnit(me, target, GO_PSX_WARNING_RUNE_A, 5s);
            me->CastSpell(target, SPELL_LIVING_BOMB, true);
            me->CastSpell(target, SPELL_IMMOLATE, true);
            if (Player* player = target->ToPlayer())
                DealTaragamanFire(player, 5, 250, false);
        }

        void ResolveMoltenBrand()
        {
            SpawnTemporaryVisual(me, GO_PSX_BIG_FLAME, _moltenBrandX, _moltenBrandY, _moltenBrandZ, 0.0f, 4s);
            SpawnTemporaryVisual(me, GO_PSX_LAVA_FISSURE, _moltenBrandX, _moltenBrandY, _moltenBrandZ, 0.0f, 5s);
            CastTaragamanGroundSpell(SPELL_FLAMESTRIKE, _moltenBrandX, _moltenBrandY, _moltenBrandZ);
            CastTaragamanGroundSpell(SPELL_LIVING_BOMB_EXPLOSION, _moltenBrandX, _moltenBrandY, _moltenBrandZ);
            if (Unit* target = ObjectAccessor::GetUnit(*me, _moltenBrandTarget))
                me->CastSpell(target, SPELL_LIVING_BOMB_EXPLOSION, true);

            for (Player* player : GetAlivePlayersNear(_moltenBrandX, _moltenBrandY, _moltenBrandZ, IsCapstoneAtLeast(7) ? 6.5f : 5.3f))
                DealTaragamanFire(player, _phase20 ? 20 : 16, 700);

            _moltenBrandTarget.Clear();
        }

        void BeginMoltenSoak()
        {
            Say(EMOTE_MAJOR_2, "A molten soak forms. Stand together or brace for the blast.");
            Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 45.0f, true);
            if (!target)
                target = me->GetVictim();

            if (target)
            {
                _soakX = target->GetPositionX();
                _soakY = target->GetPositionY();
                _soakZ = target->GetPositionZ();
            }
            else
            {
                _soakX = me->GetPositionX();
                _soakY = me->GetPositionY();
                _soakZ = me->GetPositionZ();
            }

            SpawnTemporaryVisual(me, GO_PSX_TRIAL_CIRCLE, _soakX, _soakY, _soakZ, 0.0f, 6s);
            SpawnTemporaryVisual(me, GO_PSX_BIG_FLAME, _soakX, _soakY, _soakZ, 0.0f, 6s);
            CastTaragamanGroundSpell(SPELL_FLAMESTRIKE, _soakX, _soakY, _soakZ);
            CastTaragamanGroundSpell(SPELL_RAIN_OF_FIRE, _soakX, _soakY, _soakZ);
            SpawnVisualCircle(me, GO_PSX_TRIAL_CIRCLE, 2.6f, 8, 6s);
        }

        void ResolveMoltenSoak()
        {
            std::vector<Player*> soakers = GetAlivePlayersNear(_soakX, _soakY, _soakZ, 4.8f);
            uint8 const required = IsCapstoneAtLeast(7) ? 4 : 3;
            if (soakers.size() >= required)
            {
                Warn(me, "The group absorbs the molten soak.");
                CastTaragamanGroundSpell(SPELL_BLAST_WAVE, _soakX, _soakY, _soakZ);
                for (Player* player : soakers)
                    DealTaragamanFire(player, _phase20 ? 11 : 8, 350);
                return;
            }

            Warn(me, "The molten soak erupts without enough players.");
            CastTaragamanGroundSpell(SPELL_INFERNO, _soakX, _soakY, _soakZ);
            CastTaragamanGroundSpell(SPELL_FIERY_BOULDER_SUMMON, _soakX, _soakY, _soakZ);
            SpawnTaragamanFireRing(5.8f, 8, 5s, true);
            for (Player* player : GetAlivePlayers(45.0f))
                DealTaragamanFire(player, _phase20 ? 18 : 14, 650);
            for (Player* player : soakers)
                DealTaragamanFire(player, 12, 450);
        }

        void ResolveLavaWaves()
        {
            SpawnFlameWaveTelegraphs();
            SpawnLavaWaveEruptions(true);
            SpawnLavaWaveEruptions(false);
            DamageWaveLane(true);
            DamageWaveLane(false);
        }

        void DamageWaveLane(bool forward)
        {
            float const orientation = me->GetOrientation() + (forward ? 0.0f : Pi);
            float const fx = std::cos(orientation);
            float const fy = std::sin(orientation);
            float const lx = -std::sin(orientation);
            float const ly = std::cos(orientation);

            for (Player* player : GetAlivePlayers(24.0f))
            {
                float const dx = player->GetPositionX() - me->GetPositionX();
                float const dy = player->GetPositionY() - me->GetPositionY();
                float const along = dx * fx + dy * fy;
                float const lateral = std::fabs(dx * lx + dy * ly);
                if (along >= 2.5f && along <= 18.5f && lateral <= (_phase20 ? 4.6f : 3.6f))
                    DealTaragamanFire(player, _phase20 ? 19 : 15, 650);
            }
        }

        void SpawnFlameWaveTelegraphs()
        {
            for (uint8 i = 0; i < 6; ++i)
            {
                float const sideOffset = (float(i) - 1.5f) * 1.15f;
                SpawnVisualNear(me, GO_PSX_BIG_FLAME, 3.8f + float(i) * 2.0f, sideOffset * 0.12f, 6s);
                SpawnVisualNear(me, GO_PSX_LAVA_FISSURE, 3.8f + float(i) * 2.0f, sideOffset * 0.12f, 6s);
                SpawnVisualNear(me, GO_PSX_BIG_FLAME, 3.8f + float(i) * 2.0f, Pi + sideOffset * 0.12f, 6s);
                SpawnVisualNear(me, GO_PSX_LAVA_FISSURE, 3.8f + float(i) * 2.0f, Pi + sideOffset * 0.12f, 6s);
            }
        }

        void SpawnLavaWaveEruptions(bool forward)
        {
            float const orientation = me->GetOrientation() + (forward ? 0.0f : Pi);
            float const fx = std::cos(orientation);
            float const fy = std::sin(orientation);
            float const lx = -std::sin(orientation);
            float const ly = std::cos(orientation);
            float const halfWidth = _phase20 ? 4.4f : 3.4f;

            for (uint8 step = 1; step <= 7; ++step)
            {
                float const distance = 2.8f + float(step) * 2.15f;
                for (float lateral : { -halfWidth, 0.0f, halfWidth })
                {
                    float const x = me->GetPositionX() + fx * distance + lx * lateral;
                    float const y = me->GetPositionY() + fy * distance + ly * lateral;
                    CastTaragamanGroundSpell(step % 2 ? SPELL_FLAMESTRIKE : SPELL_FIERY_BOULDER_SUMMON, x, y, me->GetPositionZ(), orientation);
                }
            }
        }

        void SummonMoltenGuards(uint8 count)
        {
            for (uint8 i = 0; i < count; ++i)
            {
                float const offset = (float(i) - float(count - 1) / 2.0f) * 0.75f;
                float const angle = me->GetOrientation() + Pi + offset;
                float const x = me->GetPositionX() + std::cos(angle) * 7.0f;
                float const y = me->GetPositionY() + std::sin(angle) * 7.0f;
                SpawnTemporaryVisual(me, GO_PSX_LAVA_FISSURE, x, y, me->GetPositionZ(), angle, 6s);
                CastTaragamanGroundSpell(SPELL_INFERNO, x, y, me->GetPositionZ(), angle);
                CastTaragamanGroundSpell(SPELL_MAGMA_BLAST, x, y, me->GetPositionZ(), angle);
                SummonNear(me, NPC_RFC_MOLTEN_ELEMENTAL, 7.0f, Pi + offset, 35s);
            }
        }

        void EnsureImmortalCorehounds()
        {
            _immortalCorehounds.erase(std::remove_if(_immortalCorehounds.begin(), _immortalCorehounds.end(), [this](ObjectGuid const& guid)
            {
                Creature* hound = ObjectAccessor::GetCreature(*me, guid);
                return !hound || !hound->IsInWorld();
            }), _immortalCorehounds.end());

            while (_immortalCorehounds.size() < 2)
            {
                float const offset = _immortalCorehounds.empty() ? -0.72f : 0.72f;
                float const angle = me->GetOrientation() + Pi + offset;
                float const x = me->GetPositionX() + std::cos(angle) * 7.5f;
                float const y = me->GetPositionY() + std::sin(angle) * 7.5f;
                SpawnTemporaryVisual(me, GO_PSX_LAVA_FISSURE, x, y, me->GetPositionZ(), angle, 8s);
                CastTaragamanGroundSpell(SPELL_INFERNO, x, y, me->GetPositionZ(), angle);
                if (Creature* hound = SummonManualNear(me, NPC_RAGEFIRE_TROGG, 7.5f, Pi + offset))
                {
                    hound->SetObjectScale(0.36f);
                    TaragamanImmortalCorehounds.insert(hound->GetGUID());
                    _immortalCorehounds.push_back(hound->GetGUID());
                    PrepareTemporaryAdd(hound, me->GetVictim());
                    Warn(me, "Thar'goran's Core Hounds reignite instead of dying.");
                }
                else
                    break;
            }
        }

        void DespawnImmortalCorehounds()
        {
            for (ObjectGuid const& guid : _immortalCorehounds)
            {
                TaragamanImmortalCorehounds.erase(guid);
                if (Creature* hound = ObjectAccessor::GetCreature(*me, guid))
                    hound->DespawnOrUnsummon();
            }

            _immortalCorehounds.clear();
        }

        bool _locked = true;
        Milliseconds _lockPulseTimer = 1s;
        float _moltenBrandX = 0.0f;
        float _moltenBrandY = 0.0f;
        float _moltenBrandZ = 0.0f;
        ObjectGuid _moltenBrandTarget;
        float _soakX = 0.0f;
        float _soakY = 0.0f;
        float _soakZ = 0.0f;
        std::vector<ObjectGuid> _immortalCorehounds;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new boss_ns_rfc_taragamanAI(creature);
    }
};

class boss_ns_rfc_jergosh : public CreatureScript
{
public:
    boss_ns_rfc_jergosh() : CreatureScript("boss_ns_rfc_jergosh") { }

    struct boss_ns_rfc_jergoshAI : public ns_rfc_base_ai
    {
        using ns_rfc_base_ai::ns_rfc_base_ai;

        void Reset() override
        {
            ns_rfc_base_ai::Reset();
            ClearMapMechanicTimers(me, BossNameFlamebinder);
            _voidBreachActive = false;
            _voidBreachX = 0.0f;
            _voidBreachY = 0.0f;
            _voidBreachZ = 0.0f;
            _voidBreachO = 0.0f;
        }

        void JustDied(Unit* killer) override
        {
            ns_rfc_base_ai::JustDied(killer);
            ClearMapMechanicTimers(me, BossNameFlamebinder);
        }

        void Schedule() override
        {
            Say(SAY_AGGRO, "Vhal'zur begins binding the chasm's shadowflame.");
            _events.ScheduleEvent(EVENT_1, 3s);
            _events.ScheduleEvent(EVENT_2, 8s);
            ScheduleMechanic(EVENT_3, 15s, "Shadow Chains");
            ScheduleMechanic(EVENT_4, 27s, "Ashenblade Ritual");
            ScheduleMechanic(EVENT_5, 42s, "Ritual Focus");
        }

        void Execute(uint32 eventId) override
        {
            switch (eventId)
            {
                case EVENT_1:
                    CastShadowLash();
                    _events.ScheduleEvent(EVENT_1, _phase20 ? 6s : 9s, _phase20 ? 8s : 12s);
                    break;
                case EVENT_2:
                    CastCurseOfWeakness();
                    _events.ScheduleEvent(EVENT_2, _phase20 ? 18s : 24s, _phase20 ? 22s : 30s);
                    break;
                case EVENT_3:
                    Say(EMOTE_MAJOR_1, "Shadow chains bind the group. Spread before they snap.");
                    ChainRandomPlayers();
                    SpawnVisualCircle(me, GO_PSX_DEFILER_RUNE, 5.5f, 6, 6s);
                    _events.ScheduleEvent(EVENT_RESOLVE_2, 4200ms);
                    ScheduleMechanic(EVENT_3, _phase40 ? 17s : 24s, "Shadow Chains");
                    break;
                case EVENT_4:
                    Say(EMOTE_MAJOR_2, "Vhal'zur invokes the Ashenblade. Stop the channelers.");
                    BeginSearingBladeRitual();
                    _events.ScheduleEvent(EVENT_RESOLVE_1, 3600ms);
                    ScheduleMechanic(EVENT_4, _phase20 ? 22s : 32s, "Ashenblade Ritual");
                    break;
                case EVENT_RESOLVE_1:
                    ResolveSearingBladeRitual();
                    break;
                case EVENT_RESOLVE_2:
                    Warn(me, "The shadow chains snap outward.");
                    DoCastAOE(SPELL_SHADOW_BOLT);
                    if (_phase40 || IsCapstoneAtLeast(4))
                        SummonRitualServants(_phase20 ? 2 : 1);
                    break;
                case EVENT_5:
                    Say(EMOTE_MAJOR_3, "Vhal'zur anchors ritual foci. Kill the servants before they collapse.");
                    BeginRitualFocus();
                    _events.ScheduleEvent(EVENT_RESOLVE_5, 6500ms);
                    ScheduleMechanic(EVENT_5, _phase20 ? 29s : 42s, "Ritual Focus");
                    break;
                case EVENT_6:
                    Say(SAY_PHASE_70, "The ritual anchors are set.");
                    SpawnShadowPylons();
                    _events.ScheduleEvent(EVENT_RESOLVE_6, 1300ms);
                    _events.ScheduleEvent(EVENT_RESOLVE_6, 2600ms);
                    ScheduleMechanic(EVENT_6, _phase20 ? 25s : 36s, "Shadow Pylons");
                    break;
                case EVENT_RESOLVE_3:
                    BeginVoidBreach();
                    ScheduleMechanic(EVENT_RESOLVE_3, _phase20 ? 22s : 30s, "Void Breach");
                    break;
                case EVENT_RESOLVE_4:
                    ResolveVoidBreach();
                    break;
                case EVENT_RESOLVE_5:
                    ResolveRitualFocus();
                    break;
                case EVENT_RESOLVE_6:
                    ResolveShadowPylonVolley();
                    break;
                default:
                    break;
            }
        }

        void OnPhase70() override
        {
            Say(SAY_PHASE_70, "Vhal'zur anchors the room with shadow pylons.");
            SummonRitualServants(2);
            ScheduleMechanic(EVENT_6, 5s, "Shadow Pylons");
            ScheduleMechanic(EVENT_5, 12s, "Ritual Focus");
        }

        void OnPhase40() override
        {
            Say(SAY_PHASE_40, "Vhal'zur binds the group with shadow chains.");
            ScheduleMechanic(EVENT_3, 3s, "Shadow Chains");
            ScheduleMechanic(EVENT_RESOLVE_3, IsCapstoneAtLeast(10) ? 8s : 16s, "Void Breach");
        }

        void OnPhase20() override
        {
            Say(SAY_PHASE_20, "Vhal'zur tears open the chasm. Void servants pour through.");
            SummonRitualServants(IsCapstoneAtLeast(10) ? 4 : 3, true);
            ScheduleMechanic(EVENT_RESOLVE_3, 7s, "Void Breach");
            ScheduleMechanic(EVENT_4, 12s, "Ashenblade Ritual");
            ScheduleMechanic(EVENT_6, 18s, "Shadow Pylons");
        }

        void OnSoftEnrage() override
        {
            Warn(me, "Vhal'zur's ritual surges with shadowflame.");
            ScheduleMechanic(EVENT_4, 3s, "Ashenblade Ritual");
            ScheduleMechanic(EVENT_3, 6s, "Shadow Chains");
        }

        void ScheduleMechanic(uint32 eventId, Milliseconds delay, std::string const& name)
        {
            _events.RescheduleEvent(eventId, delay);
            SendMapMechanicTimer(me, BossNameFlamebinder, name, delay);
        }

        void CastShadowLash()
        {
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 45.0f, true))
            {
                SpawnVisualOnUnit(me, target, GO_PSX_DEFILER_RUNE, 3s);
                DoCast(target, _phase40 ? SPELL_CURSE_OF_AGONY : SPELL_IMMOLATE);
            }

            if (_phase20)
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 45.0f, true))
                {
                    SpawnVisualOnUnit(me, target, GO_PSX_BLACK_SMOKE, 3s);
                    DoCast(target, SPELL_SHADOW_BOLT);
                }
        }

        void CastCurseOfWeakness()
        {
            if (Unit* victim = me->GetVictim())
            {
                DoCast(victim, SPELL_CURSE_OF_WEAKNESS);
                SpawnVisualOnUnit(me, victim, _phase40 ? GO_PSX_DEFILER_RUNE : GO_PSX_RITUAL_CIRCLE, 4s);
            }

            if (_phase40 || IsCapstoneAtLeast(7))
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 45.0f, true))
                    if (target != me->GetVictim())
                    {
                        SpawnVisualOnUnit(me, target, GO_PSX_DEFILER_RUNE, 4s);
                        DoCast(target, SPELL_CURSE_OF_WEAKNESS);
                    }
        }

        void ChainRandomPlayers()
        {
            uint8 const count = _phase20 || IsCapstoneAtLeast(7) ? 3 : 2;
            std::set<ObjectGuid> marked;
            uint8 attempts = 0;
            while (marked.size() < count && attempts++ < count * 6)
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 45.0f, true))
                {
                    if (!marked.insert(target->GetGUID()).second)
                        continue;

                    SpawnVisualOnUnit(me, target, GO_PSX_DEFILER_RUNE, 6s);
                    SpawnVisualOnUnit(me, target, GO_PSX_BLACK_SMOKE, 5s);
                    DoCast(target, SPELL_CURSE_OF_AGONY);
                }
        }

        void BeginSearingBladeRitual()
        {
            SpawnVisualAt(me, GO_PSX_RITUAL_CIRCLE, me->GetPosition(), 6s);
            SpawnVisualCircle(me, GO_PSX_RED_PYLON, 4.5f, 4, 6s);
            SpawnRitualServant(NPC_SEARING_BLADE_CULTIST, 6.5f, Pi - 0.7f, 26s);
            SpawnRitualServant(_phase40 ? NPC_SEARING_BLADE_WARLOCK : NPC_SEARING_BLADE_CULTIST, 6.5f, Pi + 0.7f, 26s);
            if (_phase20 || IsCapstoneAtLeast(10))
                SpawnRitualServant(NPC_SEARING_BLADE_WARLOCK, 7.2f, Pi, 26s);
        }

        void ResolveSearingBladeRitual()
        {
            Warn(me, "Vhal'zur releases stored ritual pressure.");
            DoCastAOE(SPELL_SHADOW_BOLT);
            for (Player* player : GetAlivePlayers(45.0f))
                DealJergoshShadowflame(player, _phase20 ? 11 : 8, _phase20 ? 600 : 450);

            if (_phase40)
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 45.0f, true))
                    DoCast(target, SPELL_CURSE_OF_WEAKNESS);
        }

        void BeginRitualFocus()
        {
            uint8 const count = _phase20 ? 4 : 3;
            SpawnVisualCircle(me, GO_PSX_DEMONIC_CRYSTAL, 7.5f, count, 8s);
            for (uint8 i = 0; i < count; ++i)
            {
                uint32 const entry = i % 2 == 0 ? NPC_SEARING_BLADE_WARLOCK : NPC_SEARING_BLADE_CULTIST;
                float const offset = (float(i) - float(count - 1) / 2.0f) * 0.82f;
                SpawnRitualServant(entry, 8.0f, Pi + offset, 36s);
            }
        }

        void ResolveRitualFocus()
        {
            Warn(me, "The ritual foci collapse into shadowflame.");
            DoCastAOE(SPELL_SHADOW_BOLT);
            if (_phase20 || IsCapstoneAtLeast(7))
                DoCastAOE(SPELL_CURSE_OF_AGONY);
        }

        void SpawnShadowPylons()
        {
            SpawnVisualCircle(me, GO_PSX_RED_PYLON, 6.0f, 4, 7s);
            SpawnVisualCircle(me, GO_PSX_DEFILER_RUNE, 4.0f, 6, 6s);
        }

        void ResolveShadowPylonVolley()
        {
            uint8 const targets = _phase20 ? 4 : 3;
            for (uint8 i = 0; i < targets; ++i)
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 45.0f, true))
                {
                    SpawnVisualOnUnit(me, target, GO_PSX_DEFILER_RUNE, 4s);
                    DoCast(target, SPELL_SHADOW_BOLT);
                    if (Player* player = target->ToPlayer())
                        DealJergoshShadowflame(player, _phase20 ? 8 : 6, 350);
                }
        }

        void BeginVoidBreach()
        {
            if (_voidBreachActive)
                return;

            Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 45.0f, true);
            if (!target)
                target = me->GetVictim();

            if (!target)
                return;

            Say(EMOTE_MAJOR_3, "A void breach opens under a player. Move out, then control the servants.");
            _voidBreachX = target->GetPositionX();
            _voidBreachY = target->GetPositionY();
            _voidBreachZ = target->GetPositionZ();
            _voidBreachO = target->GetOrientation();
            _voidBreachActive = true;
            SpawnTemporaryVisual(me, GO_PSX_TRIAL_CIRCLE, _voidBreachX, _voidBreachY, _voidBreachZ, _voidBreachO, 7s);
            SpawnTemporaryVisual(me, GO_PSX_BLACK_SMOKE, _voidBreachX, _voidBreachY, _voidBreachZ, _voidBreachO, 7s);
            for (uint8 i = 0; i < 5; ++i)
            {
                float const angle = _voidBreachO + (2.0f * Pi * float(i) / 5.0f);
                SpawnTemporaryVisual(me, GO_PSX_BLACK_SMOKE, _voidBreachX + std::cos(angle) * 3.8f, _voidBreachY + std::sin(angle) * 3.8f, _voidBreachZ, angle, 6s);
            }
            _events.ScheduleEvent(EVENT_RESOLVE_4, 3300ms);
        }

        void ResolveVoidBreach()
        {
            if (!_voidBreachActive)
                return;

            _voidBreachActive = false;
            Warn(me, "The void breach detonates and servants pour through.");
            DoCastAOE(SPELL_SHADOW_BOLT);
            for (Player* player : GetAlivePlayersNear(_voidBreachX, _voidBreachY, _voidBreachZ, 5.2f))
                DealJergoshShadowflame(player, _phase20 ? 24 : 18, _phase20 ? 1100 : 800);

            SpawnRitualServantAt(NPC_SEARING_BLADE_WARLOCK, _voidBreachX, _voidBreachY, _voidBreachZ, _voidBreachO - 0.45f, 32s);
            SpawnRitualServantAt(NPC_SEARING_BLADE_WARLOCK, _voidBreachX, _voidBreachY, _voidBreachZ, _voidBreachO + 0.45f, 32s);
            if (_phase20 || IsCapstoneAtLeast(10))
                SpawnRitualServantAt(NPC_SEARING_BLADE_CULTIST, _voidBreachX, _voidBreachY, _voidBreachZ, _voidBreachO + Pi, 32s);
        }

        void SpawnRitualServant(uint32 entry, float distance, float angleOffset, Milliseconds duration)
        {
            SpawnVisualNear(me, entry == NPC_SEARING_BLADE_WARLOCK ? GO_PSX_DEMONIC_CRYSTAL : GO_PSX_RITUAL_CIRCLE, distance, angleOffset, 7s);
            SummonNear(me, entry, distance, angleOffset, duration);
        }

        void SpawnRitualServantAt(uint32 entry, float x, float y, float z, float angle, Milliseconds duration)
        {
            float const distance = entry == NPC_SEARING_BLADE_WARLOCK ? 2.2f : 3.0f;
            float const sx = x + std::cos(angle) * distance;
            float const sy = y + std::sin(angle) * distance;
            SpawnTemporaryVisual(me, entry == NPC_SEARING_BLADE_WARLOCK ? GO_PSX_DEMONIC_CRYSTAL : GO_PSX_RITUAL_CIRCLE, sx, sy, z, angle, 7s);
            float const angleFromBoss = std::atan2(sy - me->GetPositionY(), sx - me->GetPositionX());
            SummonNear(me, entry, me->GetDistance(sx, sy, z), angleFromBoss - me->GetOrientation(), duration);
        }

        void SummonRitualServants(uint8 count, bool warlocksOnly = false)
        {
            for (uint8 i = 0; i < count; ++i)
            {
                uint32 const entry = warlocksOnly || i % 2 == 0 ? NPC_SEARING_BLADE_WARLOCK : NPC_SEARING_BLADE_CULTIST;
                float const offset = (float(i) - float(count - 1) / 2.0f) * 0.9f;
                SpawnRitualServant(entry, 8.0f, Pi + offset, 35s);
            }
        }

        std::vector<Player*> GetAlivePlayers(float range)
        {
            std::vector<Player*> players;
            if (!me->GetMap())
                return players;

            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
                if (Player* player = itr->GetSource())
                    if (player->IsAlive() && player->GetDistance(me) <= range)
                        players.push_back(player);

            return players;
        }

        std::vector<Player*> GetAlivePlayersNear(float x, float y, float z, float radius)
        {
            std::vector<Player*> players;
            if (!me->GetMap())
                return players;

            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
                if (Player* player = itr->GetSource())
                    if (player->IsAlive() && player->GetDistance(x, y, z) <= radius)
                        players.push_back(player);

            return players;
        }

        void DealJergoshShadowflame(Player* player, uint8 healthPct, uint32 minimum)
        {
            if (!player || !player->IsAlive())
                return;

            uint32 const damage = std::max<uint32>(minimum, player->CountPctFromMaxHealth(healthPct));
            Unit::DealDamage(me, player, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_SHADOW, nullptr, false);
        }

        float _voidBreachX = 0.0f;
        float _voidBreachY = 0.0f;
        float _voidBreachZ = 0.0f;
        float _voidBreachO = 0.0f;
        bool _voidBreachActive = false;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new boss_ns_rfc_jergoshAI(creature);
    }
};

class boss_ns_rfc_bazzalan : public CreatureScript
{
public:
    boss_ns_rfc_bazzalan() : CreatureScript("boss_ns_rfc_bazzalan") { }

    struct boss_ns_rfc_bazzalanAI : public ns_rfc_base_ai
    {
        using ns_rfc_base_ai::ns_rfc_base_ai;

        void Reset() override
        {
            ns_rfc_base_ai::Reset();
            me->SetReactState(REACT_AGGRESSIVE);
            ClearMapMechanicTimers(me, BossNameSpellshade);
            _decoys.clear();
            _venomX = 0.0f;
            _venomY = 0.0f;
            _venomZ = 0.0f;
            _fanO = 0.0f;
            _ambushX = 0.0f;
            _ambushY = 0.0f;
            _ambushZ = 0.0f;
            _ambushTarget.Clear();
            _venomActive = false;
            _ambushActive = false;
            _summoningDecoy = false;
        }

        void JustDied(Unit* killer) override
        {
            ns_rfc_base_ai::JustDied(killer);
            ClearMapMechanicTimers(me, BossNameSpellshade);
        }

        void JustSummoned(Creature* summon) override
        {
            if (!summon)
                return;

            if (!_summoningDecoy)
            {
                ns_rfc_base_ai::JustSummoned(summon);
                return;
            }

            _summons.Summon(summon);
            summon->SetDisplayId(me->GetDisplayId());
            summon->SetObjectScale(IsCapstoneAtLeast(10) ? 0.72f : 0.82f);
            summon->SetLevel(me->GetLevel());
            summon->SetReactState(REACT_PASSIVE);
            summon->AttackStop();
            summon->CombatStop(true);
            uint32 const decoyHealth = std::max<uint32>(3500, me->CountPctFromMaxHealth(IsCapstoneAtLeast(10) ? 9 : 7));
            summon->SetMaxHealth(decoyHealth);
            summon->SetHealth(decoyHealth);
            _decoys.insert(summon->GetGUID());
        }

        void Schedule() override
        {
            Say(SAY_AGGRO, "Skarthis vanishes into the smoke for a heartbeat.");
            ScheduleMechanic(EVENT_1, 4s, "Twin Blades");
            ScheduleMechanic(EVENT_2, 8s, "Venom Mark");
            ScheduleMechanic(EVENT_3, 15s, "Fan of Knives");
            ScheduleMechanic(EVENT_4, 24s, "Smoke Ambush");
            ScheduleMechanic(EVENT_5, 34s, "False Blades");
        }

        void Execute(uint32 eventId) override
        {
            switch (eventId)
            {
                case EVENT_1:
                    BeginTwinBlades();
                    _events.ScheduleEvent(EVENT_RESOLVE_4, 1600ms);
                    ScheduleMechanic(EVENT_1, _phase20 ? 9s : (_phase40 ? 12s : 15s), "Twin Blades");
                    break;
                case EVENT_2:
                    BeginVenomMark();
                    _events.ScheduleEvent(EVENT_RESOLVE_1, IsCapstoneAtLeast(7) ? 3200ms : 3800ms);
                    ScheduleMechanic(EVENT_2, _phase20 ? 13s : (_phase70 ? 16s : 21s), "Venom Mark");
                    break;
                case EVENT_3:
                    BeginFanOfKnives();
                    _events.ScheduleEvent(EVENT_RESOLVE_3, 2600ms);
                    ScheduleMechanic(EVENT_3, _phase20 ? 16s : (_phase40 ? 19s : 24s), "Fan of Knives");
                    break;
                case EVENT_4:
                    BeginSmokeAmbush();
                    _events.ScheduleEvent(EVENT_RESOLVE_2, 1900ms);
                    ScheduleMechanic(EVENT_4, _phase20 ? 18s : (_phase40 ? 23s : 31s), "Smoke Ambush");
                    break;
                case EVENT_5:
                    BeginFalseBlades();
                    _events.ScheduleEvent(EVENT_RESOLVE_5, 7200ms);
                    ScheduleMechanic(EVENT_5, _phase20 ? 25s : (_phase40 ? 32s : 42s), "False Blades");
                    break;
                case EVENT_RESOLVE_1:
                    ResolveVenomMark();
                    break;
                case EVENT_RESOLVE_2:
                    ResolveSmokeAmbush();
                    break;
                case EVENT_RESOLVE_3:
                    ResolveFanOfKnives();
                    break;
                case EVENT_RESOLVE_4:
                    ResolveTwinBlades();
                    break;
                case EVENT_RESOLVE_5:
                    ResolveFalseBlades();
                    break;
                default:
                    break;
            }
        }

        void OnPhase70() override
        {
            Say(SAY_PHASE_70, "Skarthis flicks venom across the stone. Keep moving.");
            ScheduleMechanic(EVENT_2, 4s, "Venom Mark");
        }

        void OnPhase40() override
        {
            Say(SAY_PHASE_40, "Skarthis begins ambushing from the smoke.");
            ScheduleMechanic(EVENT_4, 3s, "Smoke Ambush");
            ScheduleMechanic(EVENT_5, IsCapstoneAtLeast(10) ? 6s : 12s, "False Blades");
        }

        void OnPhase20() override
        {
            Say(SAY_PHASE_20, "Skarthis's decoys rush from the shadows.");
            BeginFalseBlades();
            _events.CancelEvent(EVENT_RESOLVE_5);
            _events.ScheduleEvent(EVENT_RESOLVE_5, 7200ms);
            ScheduleMechanic(EVENT_3, 6s, "Fan of Knives");
        }

        void OnSoftEnrage() override
        {
            Warn(me, "Skarthis coats both blades in venom.");
            ScheduleMechanic(EVENT_2, 2s, "Venom Mark");
            ScheduleMechanic(EVENT_1, 4s, "Twin Blades");
        }

        void ScheduleMechanic(uint32 eventId, Milliseconds delay, std::string const& name)
        {
            _events.CancelEvent(eventId);
            _events.ScheduleEvent(eventId, delay);
            SendMapMechanicTimer(me, BossNameSpellshade, name, delay);
        }

        std::vector<Player*> GetAlivePlayers(float range)
        {
            std::vector<Player*> players;
            if (!me->GetMap())
                return players;

            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
                if (Player* player = itr->GetSource())
                    if (player->IsAlive() && player->GetDistance(me) <= range && IsInsideBazzalanRoom(player))
                        players.push_back(player);

            return players;
        }

        std::vector<Player*> GetAlivePlayersNear(float x, float y, float z, float radius)
        {
            std::vector<Player*> players;
            if (!me->GetMap())
                return players;

            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
                if (Player* player = itr->GetSource())
                    if (player->IsAlive() && player->GetDistance(x, y, z) <= radius && IsInsideBazzalanRoom(player))
                        players.push_back(player);

            return players;
        }

        bool IsInsideBazzalanRoom(WorldObject const* object) const
        {
            if (!object || object->GetMapId() != MapRagefireChasm)
                return false;

            float const x = object->GetPositionX();
            float const y = object->GetPositionY();
            float const z = object->GetPositionZ();
            return x >= -425.0f && x <= -345.0f && y >= 105.0f && y <= 185.0f && z >= -5.0f && z <= 25.0f;
        }

        Player* SelectRoomPlayer(bool avoidTank)
        {
            std::vector<Player*> players = GetAlivePlayers(55.0f);
            if (players.empty())
                return nullptr;

            if (avoidTank && players.size() > 1)
                if (Unit* victim = me->GetVictim())
                    players.erase(std::remove(players.begin(), players.end(), victim), players.end());

            if (players.empty())
                return nullptr;

            return players[urand(0, players.size() - 1)];
        }

        void ClampToBazzalanRoom(float& x, float& y) const
        {
            x = std::clamp(x, -421.0f, -349.0f);
            y = std::clamp(y, 109.0f, 181.0f);
        }

        void DealBazzalanDamage(Player* player, uint8 healthPct, uint32 minimum, bool poison = true)
        {
            if (!player || !player->IsAlive())
                return;

            if (poison)
                player->CastSpell(player, SPELL_DEADLY_POISON, true);

            uint32 const damage = std::max<uint32>(minimum, player->CountPctFromMaxHealth(healthPct));
            Unit::DealDamage(me, player, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NATURE, nullptr, false);
        }

        void BeginTwinBlades()
        {
            if (Unit* victim = me->GetVictim())
                me->SetFacingToObject(victim);

            _fanO = me->GetOrientation();
            SpawnBladeLane(_fanO, 0.0f, 9.5f, 2.8f, 3s);
        }

        void ResolveTwinBlades()
        {
            uint32 hits = 0;
            float const fx = std::cos(_fanO);
            float const fy = std::sin(_fanO);
            float const lx = -std::sin(_fanO);
            float const ly = std::cos(_fanO);

            for (Player* player : GetAlivePlayers(18.0f))
            {
                float const dx = player->GetPositionX() - me->GetPositionX();
                float const dy = player->GetPositionY() - me->GetPositionY();
                float const along = dx * fx + dy * fy;
                float const lateral = std::fabs(dx * lx + dy * ly);
                if (along >= 0.5f && along <= 9.5f && lateral <= 2.8f)
                {
                    ++hits;
                    DealBazzalanDamage(player, _phase20 ? 19 : 14, 650);
                }
            }

            DoCastVictim(SPELL_SINISTER_STRIKE);
        }

        void BeginVenomMark()
        {
            _venomActive = false;
            Say(EMOTE_MAJOR_1, "Venom blooms on a player. Cleanse it or spread.");
            Unit* target = SelectRoomPlayer(true);
            if (!target)
                target = me->GetVictim();

            if (!target || !IsInsideBazzalanRoom(target))
                return;

            _venomX = target->GetPositionX();
            _venomY = target->GetPositionY();
            _venomZ = target->GetPositionZ();
            _venomActive = true;
            SpawnVisualOnUnit(me, target, GO_PSX_BLACK_SMOKE, 5s);
            SpawnVisualCircleAt(_venomX, _venomY, _venomZ, GO_PSX_BLACK_SMOKE, 2.8f, 5, 5s);
            DoCast(target, SPELL_DEADLY_POISON);
        }

        void ResolveVenomMark()
        {
            if (!_venomActive)
                return;

            _venomActive = false;
            float const radius = IsCapstoneAtLeast(7) ? 6.2f : 5.0f;
            std::vector<Player*> players = GetAlivePlayersNear(_venomX, _venomY, _venomZ, radius);
            SpawnTemporaryVisual(me, GO_PSX_BLACK_SMOKE, _venomX, _venomY, _venomZ, 0.0f, 5s);
            me->CastSpell(Position{_venomX, _venomY, _venomZ, 0.0f}, SPELL_GROUND_RUPTURE, true);

            for (Player* player : players)
                DealBazzalanDamage(player, players.size() > 1 ? 22 : 12, players.size() > 1 ? 950 : 500);

            if (IsCapstoneAtLeast(10))
                SpawnPoisonPools(_venomX, _venomY, _venomZ, 3);
        }

        void BeginFanOfKnives()
        {
            if (Unit* victim = me->GetVictim())
                me->SetFacingToObject(victim);

            _fanO = me->GetOrientation();
            float const laneSpacing = 2.6f;
            uint8 const lanes = IsCapstoneAtLeast(10) ? 5 : 3;
            for (uint8 lane = 0; lane < lanes; ++lane)
            {
                float const offset = (float(lane) - float(lanes - 1) / 2.0f) * laneSpacing;
                SpawnBladeLane(_fanO, offset, 20.0f, 0.95f, 3s);
            }
        }

        void ResolveFanOfKnives()
        {
            uint32 hits = 0;
            float const laneSpacing = 2.6f;
            uint8 const lanes = IsCapstoneAtLeast(10) ? 5 : 3;
            float const fx = std::cos(_fanO);
            float const fy = std::sin(_fanO);
            float const lx = -std::sin(_fanO);
            float const ly = std::cos(_fanO);

            for (Player* player : GetAlivePlayers(24.0f))
            {
                float const dx = player->GetPositionX() - me->GetPositionX();
                float const dy = player->GetPositionY() - me->GetPositionY();
                float const along = dx * fx + dy * fy;
                float const lateral = dx * lx + dy * ly;
                if (along < 2.0f || along > 20.0f)
                    continue;

                for (uint8 lane = 0; lane < lanes; ++lane)
                {
                    float const center = (float(lane) - float(lanes - 1) / 2.0f) * laneSpacing;
                    if (std::fabs(lateral - center) <= 0.95f)
                    {
                        ++hits;
                        DealBazzalanDamage(player, _phase20 ? 17 : 13, 600);
                        break;
                    }
                }
            }

        }

        void BeginSmokeAmbush()
        {
            _ambushActive = false;
            Say(EMOTE_MAJOR_2, "Skarthis vanishes into smoke. Watch your back.");
            Unit* target = SelectRoomPlayer(false);
            if (!target)
                target = me->GetVictim();

            if (!target || !IsInsideBazzalanRoom(target))
                return;

            _ambushTarget = target->GetGUID();
            float const angle = target->GetOrientation() + Pi;
            _ambushX = target->GetPositionX() + std::cos(angle) * 2.4f;
            _ambushY = target->GetPositionY() + std::sin(angle) * 2.4f;
            _ambushZ = target->GetPositionZ();

            ClampToBazzalanRoom(_ambushX, _ambushY);
            _ambushActive = true;
            me->SetReactState(REACT_PASSIVE);
            SpawnVisualCircle(me, GO_PSX_BLACK_SMOKE, 4.0f, 6, 4s);
            SpawnVisualCircleAt(_ambushX, _ambushY, _ambushZ, GO_PSX_BLACK_SMOKE, IsCapstoneAtLeast(7) ? 5.0f : 4.0f, 7, 4s);
            me->GetMotionMaster()->MoveCharge(_ambushX, _ambushY, _ambushZ, 18.0f, EVENT_CHARGE, true);
        }

        void ResolveSmokeAmbush()
        {
            if (!_ambushActive)
            {
                me->SetReactState(REACT_AGGRESSIVE);
                _ambushTarget.Clear();
                return;
            }

            _ambushActive = false;
            Unit* target = ObjectAccessor::GetUnit(*me, _ambushTarget);
            if (!target || !target->IsAlive() || !IsInsideBazzalanRoom(target))
                target = me->GetVictim();

            if (target)
                me->SetFacingToObject(target);

            SpawnTemporaryVisual(me, GO_PSX_BLACK_SMOKE, _ambushX, _ambushY, _ambushZ, 0.0f, 4s);
            for (Player* player : GetAlivePlayersNear(_ambushX, _ambushY, _ambushZ, IsCapstoneAtLeast(7) ? 5.0f : 4.0f))
                DealBazzalanDamage(player, _phase20 ? 22 : 17, 800);

            if (target)
            {
                DoCast(target, SPELL_SINISTER_STRIKE);
                me->GetMotionMaster()->MoveChase(target);
            }

            me->SetReactState(REACT_AGGRESSIVE);
            _ambushTarget.Clear();
        }

        void BeginFalseBlades()
        {
            Say(EMOTE_MAJOR_3, "Skarthis fills the room with false blades.");
            CleanupDecoys();
            SpawnVisualCircle(me, GO_PSX_BLACK_SMOKE, 6.5f, IsCapstoneAtLeast(10) ? 8 : 5, 6s);
            SummonDecoys(IsCapstoneAtLeast(10) ? 5 : (_phase40 ? 4 : 3));
        }

        void ResolveFalseBlades()
        {
            uint32 alive = 0;
            for (ObjectGuid const& guid : _decoys)
                if (Creature* decoy = ObjectAccessor::GetCreature(*me, guid))
                    if (decoy->IsAlive())
                        ++alive;

            if (!alive)
            {
                Warn(me, "The false blades are shattered.");
                CleanupDecoys();
                return;
            }

            Warn(me, "Surviving false blades erupt in poisoned steel.");
            for (Player* player : GetAlivePlayers(45.0f))
                DealBazzalanDamage(player, std::min<uint8>(26, 9 + alive * 5), 500 + alive * 250);

            SpawnVisualCircle(me, GO_PSX_BLACK_SMOKE, 6.5f, alive + 2, 5s);
            CleanupDecoys();
        }

        void SummonDecoys(uint8 count)
        {
            _summoningDecoy = true;
            for (uint8 i = 0; i < count; ++i)
            {
                float const angleOffset = Pi + (2.0f * Pi * float(i) / float(count));
                SpawnVisualNear(me, GO_PSX_BLACK_SMOKE, 6.0f, angleOffset, 6s);
                SummonNear(me, NPC_SEARING_BLADE_ENFORCER, 6.0f, angleOffset, 18s);
            }
            _summoningDecoy = false;
        }

        void SpawnBladeLane(float orientation, float lateralOffset, float maxDistance, float laneHalfWidth, Seconds duration)
        {
            float const fx = std::cos(orientation);
            float const fy = std::sin(orientation);
            float const lx = -std::sin(orientation);
            float const ly = std::cos(orientation);

            uint8 const markers = std::max<uint8>(3, uint8(maxDistance / 2.4f));
            for (uint8 i = 1; i <= markers; ++i)
            {
                float const distance = 1.5f + float(i) * (maxDistance / float(markers));
                float const x = me->GetPositionX() + fx * distance + lx * lateralOffset;
                float const y = me->GetPositionY() + fy * distance + ly * lateralOffset;
                SpawnTemporaryVisual(me, GO_PSX_WARNING_RUNE_A, x, y, me->GetPositionZ(), orientation, duration);
                if (laneHalfWidth > 1.0f && i % 2 == 0)
                {
                    SpawnTemporaryVisual(me, GO_PSX_BLACK_SMOKE, x + lx * laneHalfWidth, y + ly * laneHalfWidth, me->GetPositionZ(), orientation, duration);
                    SpawnTemporaryVisual(me, GO_PSX_BLACK_SMOKE, x - lx * laneHalfWidth, y - ly * laneHalfWidth, me->GetPositionZ(), orientation, duration);
                }
            }
        }

        void SpawnVisualCircleAt(float centerX, float centerY, float centerZ, uint32 entry, float radius, uint8 count, Seconds duration)
        {
            if (!count)
                return;

            for (uint8 i = 0; i < count; ++i)
            {
                float const angle = 2.0f * Pi * float(i) / float(count);
                float const x = centerX + std::cos(angle) * radius;
                float const y = centerY + std::sin(angle) * radius;
                SpawnTemporaryVisual(me, entry, x, y, centerZ, angle, duration);
            }
        }

        void CleanupDecoys()
        {
            for (ObjectGuid const& guid : _decoys)
                if (Creature* decoy = ObjectAccessor::GetCreature(*me, guid))
                    decoy->DespawnOrUnsummon(1s);

            _decoys.clear();
        }

        void SpawnPoisonPools(float centerX, float centerY, float centerZ, uint8 count)
        {
            for (uint8 i = 0; i < count; ++i)
            {
                float const angle = me->GetOrientation() + (2.0f * Pi * float(i) / float(count));
                float const x = centerX + std::cos(angle) * 3.0f;
                float const y = centerY + std::sin(angle) * 3.0f;
                SpawnTemporaryVisual(me, GO_PSX_BLACK_SMOKE, x, y, centerZ, angle, 7s);
            }
        }

        std::set<ObjectGuid> _decoys;
        ObjectGuid _ambushTarget;
        float _venomX = 0.0f;
        float _venomY = 0.0f;
        float _venomZ = 0.0f;
        float _fanO = 0.0f;
        float _ambushX = 0.0f;
        float _ambushY = 0.0f;
        float _ambushZ = 0.0f;
        bool _venomActive = false;
        bool _ambushActive = false;
        bool _summoningDecoy = false;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new boss_ns_rfc_bazzalanAI(creature);
    }
};

class npc_ns_rfc_trogg : public CreatureScript
{
public:
    npc_ns_rfc_trogg() : CreatureScript("npc_ns_rfc_trogg") { }

    struct npc_ns_rfc_troggAI : public ns_rfc_base_ai
    {
        using ns_rfc_base_ai::ns_rfc_base_ai;

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType damageType, SpellInfo const* spellInfo) override
        {
            ns_rfc_base_ai::DamageTaken(attacker, damage, damageType, spellInfo);

            if (!TaragamanImmortalCorehounds.count(me->GetGUID()))
                return;

            if (damage < me->GetHealth())
                return;

            damage = 0;
            me->SetHealth(std::max<uint32>(1, me->CountPctFromMaxHealth(35)));
            me->CastSpell(me, SPELL_FIRE_NOVA, true);
            Warn(me, "A Core Hound reignites and keeps fighting.");
        }

        void Schedule() override
        {
            _events.ScheduleEvent(EVENT_1, 3s, 5s);
            _events.ScheduleEvent(EVENT_2, 10s, 14s);
            _events.ScheduleEvent(EVENT_3, 18s, 24s);
        }

        void Execute(uint32 eventId) override
        {
            if (eventId == EVENT_1)
            {
                DoCastVictim(SPELL_STRIKE);
                _events.ScheduleEvent(EVENT_1, 6s, 9s);
            }
            else if (eventId == EVENT_2)
            {
                Warn(me, IsCapstoneAtLeast(7) ? "A Cindermaw Core Hound sweeps a Cinderwake frontal. Turn it away and spread." : "A Cindermaw Core Hound sweeps a frontal cleave.");
                SpawnFrontalTelegraph(me, GO_PSX_WARNING_RUNE_A, 3s);
                DoCastVictim(SPELL_CLEAVE);
                if (IsCapstoneAtLeast(7))
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 30.0f, true))
                    {
                        SpawnVisualOnUnit(me, target, GO_PSX_WARNING_RUNE_B, 3s);
                        DoCast(target, SPELL_STRIKE);
                    }
                _events.ScheduleEvent(EVENT_2, 14s, 18s);
            }
            else if (eventId == EVENT_3)
            {
                Warn(me, "A Cindermaw Core Hound slams upward at the tank.");
                SpawnVisualOnUnit(me, me->GetVictim(), GO_PSX_WARNING_RUNE_B, 3s);
                DoCastVictim(SPELL_UPPERCUT);
                _events.ScheduleEvent(EVENT_3, 20s, 26s);
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_ns_rfc_troggAI(creature);
    }
};

class npc_ns_rfc_shaman : public CreatureScript
{
public:
    npc_ns_rfc_shaman() : CreatureScript("npc_ns_rfc_shaman") { }

    struct npc_ns_rfc_shamanAI : public ns_rfc_base_ai
    {
        using ns_rfc_base_ai::ns_rfc_base_ai;

        void Reset() override
        {
            ns_rfc_base_ai::Reset();
            _panicHealed = false;
        }

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType damageType, SpellInfo const* spellInfo) override
        {
            ns_rfc_base_ai::DamageTaken(attacker, damage, damageType, spellInfo);

            if (!_panicHealed && me->HealthBelowPctDamaged(40, damage))
            {
                _panicHealed = true;
                Warn(me, "An Ashwake Firelord begins a desperate healing wave.");
                _events.ScheduleEvent(EVENT_2, 500ms);
            }
        }

        void Schedule() override
        {
            _events.ScheduleEvent(EVENT_1, 1s, 3s);
            _events.ScheduleEvent(EVENT_2, 8s, 12s);
            _events.ScheduleEvent(EVENT_3, 18s, 24s);
        }

        void Execute(uint32 eventId) override
        {
            switch (eventId)
            {
                case EVENT_1:
                    DoCastVictim(SPELL_LIGHTNING_BOLT);
                    _events.ScheduleEvent(EVENT_1, 4s, 6s);
                    break;
                case EVENT_2:
                    if (Unit* ally = DoSelectLowestHpFriendly(30.0f, 1))
                        DoCast(ally, SPELL_HEALING_WAVE);
                    _events.ScheduleEvent(EVENT_2, 16s, 22s);
                    break;
                case EVENT_3:
                    Warn(me, "An Ashwake Firelord calls down a burning shock. Move away.");
                    SpawnVisualCircle(me, GO_PSX_BIG_FLAME, 3.5f, 5, 4s);
                    _events.ScheduleEvent(EVENT_RESOLVE_1, 2200ms);
                    _events.ScheduleEvent(EVENT_3, 26s, 34s);
                    break;
                case EVENT_RESOLVE_1:
                    DoCastAOE(SPELL_FIRE_NOVA);
                    if (IsCapstoneAtLeast(7) || HasAffix(AffixMoltenCommand))
                        _events.ScheduleEvent(EVENT_RESOLVE_2, 1800ms);
                    break;
                case EVENT_RESOLVE_2:
                    DoCastAOE(SPELL_FIRE_NOVA);
                    break;
                default:
                    break;
            }
        }

        bool _panicHealed = false;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_ns_rfc_shamanAI(creature);
    }
};

class npc_ns_rfc_borer_elemental : public CreatureScript
{
public:
    npc_ns_rfc_borer_elemental() : CreatureScript("npc_ns_rfc_borer_elemental") { }

    struct npc_ns_rfc_borer_elementalAI : public ns_rfc_base_ai
    {
        using ns_rfc_base_ai::ns_rfc_base_ai;

        void Schedule() override
        {
            _events.ScheduleEvent(EVENT_1, 3s, 6s);
            _events.ScheduleEvent(EVENT_2, 14s, 20s);
        }

        void Execute(uint32 eventId) override
        {
            if (eventId == EVENT_1)
            {
                DoCastVictim(me->GetEntry() == NPC_EARTHBORER ? SPELL_EARTHBORER_ACID : SPELL_FIRE_NOVA);
                _events.ScheduleEvent(EVENT_1, 9s, 12s);
            }
            else if (eventId == EVENT_2)
            {
                Warn(me, me->GetEntry() == NPC_EARTHBORER ? "A Coreburrow Slagspawn locks onto a player with acid spray. Move away from allies." : "A Living Flame Imp pulses with unstable flame. Step out.");
                if (me->GetEntry() == NPC_EARTHBORER)
                {
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 35.0f, true))
                        SpawnVisualOnUnit(me, target, GO_PSX_WARNING_RUNE_A, 4s);
                }
                else
                    SpawnVisualCircle(me, GO_PSX_BIG_FLAME, 3.8f, 6, 4s);
                _events.ScheduleEvent(EVENT_RESOLVE_1, 1800ms);
                _events.ScheduleEvent(EVENT_2, 20s, 28s);
            }
            else if (eventId == EVENT_RESOLVE_1)
            {
                if (me->GetEntry() == NPC_EARTHBORER)
                {
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 35.0f, true))
                    {
                        SpawnVisualOnUnit(me, target, GO_PSX_WARNING_RUNE_A, 3s);
                        DoCast(target, SPELL_EARTHBORER_ACID);
                    }
                    else
                        DoCastVictim(SPELL_EARTHBORER_ACID);
                    if (IsCapstoneAtLeast(7))
                        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 35.0f, true))
                        {
                            SpawnVisualOnUnit(me, target, GO_PSX_WARNING_RUNE_B, 3s);
                            DoCast(target, SPELL_EARTHBORER_ACID);
                        }
                }
                else
                {
                    DoCastAOE(SPELL_FIRE_NOVA);
                    if (IsCapstoneAtLeast(7) || HasAffix(AffixCinderwake))
                        _events.ScheduleEvent(EVENT_RESOLVE_2, 1600ms);
                }
            }
            else if (eventId == EVENT_RESOLVE_2)
            {
                DoCastAOE(SPELL_FIRE_NOVA);
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_ns_rfc_borer_elementalAI(creature);
    }
};

class npc_ns_rfc_cultist : public CreatureScript
{
public:
    npc_ns_rfc_cultist() : CreatureScript("npc_ns_rfc_cultist") { }

    struct npc_ns_rfc_cultistAI : public ns_rfc_base_ai
    {
        using ns_rfc_base_ai::ns_rfc_base_ai;

        void Schedule() override
        {
            _events.ScheduleEvent(EVENT_1, 4s, 6s);
            _events.ScheduleEvent(EVENT_2, 12s, 18s);
            _events.ScheduleEvent(EVENT_3, 22s, 28s);
        }

        void Execute(uint32 eventId) override
        {
            if (eventId == EVENT_1)
            {
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 35.0f, true))
                    DoCast(target, SPELL_CURSE_OF_AGONY);
                _events.ScheduleEvent(EVENT_1, 14s, 18s);
            }
            else if (eventId == EVENT_2)
            {
                DoCastVictim(SPELL_IMMOLATE);
                _events.ScheduleEvent(EVENT_2, 18s, 24s);
            }
            else if (eventId == EVENT_3)
            {
                Warn(me, "An Ashenblade Flamewaker focuses a ritual flame. Interrupt or spread.");
                SpawnVisualAt(me, GO_PSX_RITUAL_CIRCLE, me->GetPosition(), 4s);
                _events.ScheduleEvent(EVENT_RESOLVE_1, 2200ms);
                _events.ScheduleEvent(EVENT_3, 28s, 36s);
            }
            else if (eventId == EVENT_RESOLVE_1)
            {
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 35.0f, true))
                    DoCast(target, SPELL_SHADOW_BOLT);
                if (IsCapstoneAtLeast(7))
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 35.0f, true))
                        DoCast(target, SPELL_CURSE_OF_AGONY);
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_ns_rfc_cultistAI(creature);
    }
};

class npc_ns_rfc_enforcer : public CreatureScript
{
public:
    npc_ns_rfc_enforcer() : CreatureScript("npc_ns_rfc_enforcer") { }

    struct npc_ns_rfc_enforcerAI : public ns_rfc_base_ai
    {
        using ns_rfc_base_ai::ns_rfc_base_ai;

        void Schedule() override
        {
            _events.ScheduleEvent(EVENT_1, 3s, 6s);
            _events.ScheduleEvent(EVENT_2, 11s, 15s);
            _events.ScheduleEvent(EVENT_3, 22s, 28s);
        }

        void Execute(uint32 eventId) override
        {
            if (eventId == EVENT_1)
            {
                DoCastVictim(SPELL_SHIELD_SLAM);
                _events.ScheduleEvent(EVENT_1, 8s, 12s);
            }
            else if (eventId == EVENT_2)
            {
                Warn(me, "An Obsidian Bladeguard winds up a shield burst.");
                SpawnFrontalTelegraph(me, GO_PSX_WARNING_RUNE_A, 3s);
                _events.ScheduleEvent(EVENT_RESOLVE_1, 1500ms);
                _events.ScheduleEvent(EVENT_2, 18s, 22s);
            }
            else if (eventId == EVENT_RESOLVE_1)
            {
                DoCastVictim(SPELL_CLEAVE);
            }
            else if (eventId == EVENT_3)
            {
                Warn(me, IsCapstoneAtLeast(7) ? "An Obsidian Bladeguard guards the caster line. Control the tank slam." : "An Obsidian Bladeguard checks the tank with a brutal slam.");
                SpawnVisualOnUnit(me, me->GetVictim(), GO_PSX_WARNING_RUNE_B, 3s);
                DoCastVictim(SPELL_UPPERCUT);
                if (IsCapstoneAtLeast(7))
                    DoCastVictim(SPELL_CLEAVE);
                _events.ScheduleEvent(EVENT_3, 24s, 32s);
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_ns_rfc_enforcerAI(creature);
    }
};

class npc_ns_rfc_warlock : public CreatureScript
{
public:
    npc_ns_rfc_warlock() : CreatureScript("npc_ns_rfc_warlock") { }

    struct npc_ns_rfc_warlockAI : public ns_rfc_base_ai
    {
        using ns_rfc_base_ai::ns_rfc_base_ai;

        void Reset() override
        {
            ns_rfc_base_ai::Reset();
            _summoned = false;
        }

        void Schedule() override
        {
            if (!_summoned)
            {
                Warn(me, "An Ashenblade Hierophant opens a void tear. Interrupt quickly.");
                DoCast(me, SPELL_SUMMON_VOIDWALKER);
                _summoned = true;
            }

            _events.ScheduleEvent(EVENT_1, 2s, 4s);
            _events.ScheduleEvent(EVENT_2, 10s, 14s);
            _events.ScheduleEvent(EVENT_3, 18s, 24s);
        }

        void Execute(uint32 eventId) override
        {
            if (eventId == EVENT_1)
            {
                DoCastVictim(SPELL_SHADOW_BOLT);
                _events.ScheduleEvent(EVENT_1, 4s, 6s);
            }
            else if (eventId == EVENT_2)
            {
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 35.0f, true))
                    DoCast(target, SPELL_CURSE_OF_WEAKNESS);
                _events.ScheduleEvent(EVENT_2, 18s, 24s);
            }
            else if (eventId == EVENT_3)
            {
                Warn(me, "An Ashenblade Hierophant channels a shadow ritual. Stop the cast.");
                SpawnVisualAt(me, GO_PSX_RITUAL_CIRCLE, me->GetPosition(), 5s);
                SpawnVisualNear(me, GO_PSX_DEMONIC_CRYSTAL, 3.2f, Pi, 5s);
                _events.ScheduleEvent(EVENT_RESOLVE_1, 2400ms);
                _events.ScheduleEvent(EVENT_3, 30s, 40s);
            }
            else if (eventId == EVENT_RESOLVE_1)
            {
                DoCastVictim(SPELL_SHADOW_BOLT);
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 35.0f, true))
                    DoCast(target, SPELL_CURSE_OF_AGONY);
                if (IsCapstoneAtLeast(7) || HasAffix(AffixMoltenCommand))
                    SummonNear(me, NPC_SEARING_BLADE_CULTIST, 5.0f, Pi, 24s);
            }
        }

        bool _summoned = false;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_ns_rfc_warlockAI(creature);
    }
};

class npc_ns_rfc_stonejaw_breaker : public CreatureScript
{
public:
    npc_ns_rfc_stonejaw_breaker() : CreatureScript("npc_ns_rfc_stonejaw_breaker") { }

    struct npc_ns_rfc_stonejaw_breakerAI : public ns_rfc_base_ai
    {
        using ns_rfc_base_ai::ns_rfc_base_ai;

        void Schedule() override
        {
            Say(SAY_AGGRO, "Obsidian Wardbreaker blocks the path with a jagged roar.");
            _events.ScheduleEvent(EVENT_1, 4s);
            _events.ScheduleEvent(EVENT_2, 11s);
            _events.ScheduleEvent(EVENT_3, 18s);
            _events.ScheduleEvent(EVENT_4, 14s);
            _events.ScheduleEvent(EVENT_5, 26s);
        }

        void Execute(uint32 eventId) override
        {
            switch (eventId)
            {
                case EVENT_1:
                    DoCastVictim(SPELL_SHIELD_SLAM);
                    _events.ScheduleEvent(EVENT_1, 8s, 11s);
                    break;
                case EVENT_2:
                    Say(EMOTE_MAJOR_1, "Obsidian Wardbreaker raises both fists for a tank knockback.");
                    SpawnVisualOnUnit(me, me->GetVictim(), GO_PSX_WARNING_RUNE_A, 4s);
                    SpawnFrontalTelegraph(me, GO_PSX_WARNING_RUNE_B, 4s);
                    _events.ScheduleEvent(EVENT_RESOLVE_1, 1800ms);
                    _events.ScheduleEvent(EVENT_2, 18s, 24s);
                    break;
                case EVENT_RESOLVE_1:
                    DoCastVictim(SPELL_UPPERCUT);
                    break;
                case EVENT_RESOLVE_2:
                    DoCastVictim(SPELL_CLEAVE);
                    break;
                case EVENT_3:
                    Say(EMOTE_MAJOR_2, "Obsidian Wardbreaker calls core hounds from the tunnel.");
                    SpawnVisualNear(me, GO_PSX_BLACK_SMOKE, 5.5f, Pi - 0.7f, 6s);
                    SpawnVisualNear(me, GO_PSX_BLACK_SMOKE, 5.5f, Pi + 0.7f, 6s);
                    SummonNear(me, NPC_RAGEFIRE_TROGG, 5.5f, Pi - 0.7f, 28s);
                    SummonNear(me, NPC_RAGEFIRE_TROGG, 5.5f, Pi + 0.7f, 28s);
                    _events.ScheduleEvent(EVENT_3, 34s, 42s);
                    break;
                case EVENT_4:
                    BeginObsidianFault();
                    _events.ScheduleEvent(EVENT_RESOLVE_3, 2200ms);
                    _events.ScheduleEvent(EVENT_4, _phase20 ? 18s : 27s);
                    break;
                case EVENT_RESOLVE_3:
                    ResolveObsidianFault();
                    break;
                case EVENT_5:
                    Say(EMOTE_MAJOR_3, "Obsidian Wardbreaker plates himself in wardstone. Break away before the quake.");
                    SpawnVisualCircle(me, GO_PSX_DEFILER_RUNE, 5.2f, 8, 5s);
                    SpawnVisualCircle(me, GO_PSX_BLACK_SMOKE, 3.4f, 6, 5s);
                    DoCast(me, SPELL_SHIELD_SLAM);
                    _events.ScheduleEvent(EVENT_RESOLVE_4, 2600ms);
                    _events.ScheduleEvent(EVENT_5, _phase20 ? 24s : 36s);
                    break;
                case EVENT_RESOLVE_4:
                    me->CastSpell(me, SPELL_SHOCKWAVE, true);
                    for (Player* player : GetAlivePlayers(7.0f))
                        Unit::DealDamage(me, player, ScaleLieutenantDamage(520, 45), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
                    break;
                default:
                    break;
            }
        }

        void OnPhase40() override
        {
            Say(SAY_PHASE_40, "Obsidian Wardbreaker hardens his stance and swings wider.");
            _events.ScheduleEvent(EVENT_RESOLVE_2, 2s);
        }

        void OnPhase20() override
        {
            Say(SAY_PHASE_20, "Obsidian Wardbreaker starts a final cave-in.");
            _events.ScheduleEvent(EVENT_3, 3s);
            _events.ScheduleEvent(EVENT_RESOLVE_2, 6s);
        }

        void BeginObsidianFault()
        {
            Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 35.0f, true);
            if (!target)
                target = me->GetVictim();

            if (!target)
                return;

            Say(EMOTE_MAJOR_2, "Obsidian Wardbreaker splits the ground under a player. Move.");
            _faultX = target->GetPositionX();
            _faultY = target->GetPositionY();
            _faultZ = target->GetPositionZ();
            SpawnTemporaryVisual(me, GO_PSX_LAVA_FISSURE, _faultX, _faultY, _faultZ, target->GetOrientation(), 5s);
            me->CastSpell(Position{_faultX, _faultY, _faultZ, target->GetOrientation()}, SPELL_GROUND_FISSURE, true);
        }

        void ResolveObsidianFault()
        {
            SpawnTemporaryVisual(me, GO_PSX_BLACK_SMOKE, _faultX, _faultY, _faultZ, 0.0f, 4s);
            me->CastSpell(Position{_faultX, _faultY, _faultZ, 0.0f}, SPELL_GROUND_RUPTURE, true);
            me->CastSpell(Position{_faultX, _faultY, _faultZ, 0.0f}, SPELL_ROCKY_GROUND_IMPACT, true);
            for (Player* player : GetAlivePlayersNear(_faultX, _faultY, _faultZ, IsCapstoneAtLeast(7) ? 5.2f : 4.2f))
                Unit::DealDamage(me, player, ScaleLieutenantDamage(680, 60), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        }

        std::vector<Player*> GetAlivePlayers(float range)
        {
            std::vector<Player*> players;
            if (!me->GetMap())
                return players;

            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
                if (Player* player = itr->GetSource())
                    if (player->IsAlive() && player->GetDistance(me) <= range)
                        players.push_back(player);

            return players;
        }

        std::vector<Player*> GetAlivePlayersNear(float x, float y, float z, float radius)
        {
            std::vector<Player*> players;
            if (!me->GetMap())
                return players;

            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
                if (Player* player = itr->GetSource())
                    if (player->IsAlive() && player->GetDistance(x, y, z) <= radius)
                        players.push_back(player);

            return players;
        }

        uint32 ScaleLieutenantDamage(uint32 baseDamage, uint32 perTierDamage)
        {
            return baseDamage + std::min<uint32>(10, GetCapstoneTier()) * perTierDamage + (_phase20 ? 180 : 0);
        }

        float _faultX = 0.0f;
        float _faultY = 0.0f;
        float _faultZ = 0.0f;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_ns_rfc_stonejaw_breakerAI(creature);
    }
};

class npc_ns_rfc_emberlash_pyromancer : public CreatureScript
{
public:
    npc_ns_rfc_emberlash_pyromancer() : CreatureScript("npc_ns_rfc_emberlash_pyromancer") { }

    struct npc_ns_rfc_emberlash_pyromancerAI : public ns_rfc_base_ai
    {
        using ns_rfc_base_ai::ns_rfc_base_ai;

        void Schedule() override
        {
            Say(SAY_AGGRO, "Cinderlash Firelord draws lava through the floor.");
            _events.ScheduleEvent(EVENT_1, 3s);
            _events.ScheduleEvent(EVENT_2, 10s);
            _events.ScheduleEvent(EVENT_3, 20s);
            _events.ScheduleEvent(EVENT_4, 15s);
            _events.ScheduleEvent(EVENT_5, 28s);
        }

        void Execute(uint32 eventId) override
        {
            switch (eventId)
            {
                case EVENT_1:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 40.0f, true))
                        DoCast(target, SPELL_IMMOLATE);
                    _events.ScheduleEvent(EVENT_1, 9s, 13s);
                    break;
                case EVENT_2:
                    Say(EMOTE_MAJOR_1, "Cinderlash Firelord expands a fire ring. Move out.");
                    SpawnVisualCircle(me, GO_PSX_BIG_FLAME, 4.5f, 6, 5s);
                    SpawnVisualCircle(me, GO_PSX_WARNING_RUNE_A, 3.5f, 8, 5s);
                    _events.ScheduleEvent(EVENT_RESOLVE_1, 2400ms);
                    _events.ScheduleEvent(EVENT_2, 18s, 24s);
                    break;
                case EVENT_RESOLVE_1:
                    DoCastAOE(SPELL_FIRE_NOVA);
                    break;
                case EVENT_3:
                    Say(EMOTE_MAJOR_2, "Cinderlash Firelord pulls molten guards from the chasm.");
                    SpawnVisualNear(me, GO_PSX_LAVA_FISSURE, 6.5f, Pi - 0.5f, 7s);
                    SpawnVisualNear(me, GO_PSX_LAVA_FISSURE, 6.5f, Pi + 0.5f, 7s);
                    SummonNear(me, NPC_RFC_MOLTEN_ELEMENTAL, 6.5f, Pi - 0.5f, 30s);
                    SummonNear(me, NPC_RFC_MOLTEN_ELEMENTAL, 6.5f, Pi + 0.5f, 30s);
                    _events.ScheduleEvent(EVENT_3, 36s, 46s);
                    break;
                case EVENT_4:
                    BeginCinderbrand();
                    _events.ScheduleEvent(EVENT_RESOLVE_2, 3400ms);
                    _events.ScheduleEvent(EVENT_4, _phase20 ? 17s : 25s);
                    break;
                case EVENT_RESOLVE_2:
                    ResolveCinderbrand();
                    break;
                case EVENT_5:
                    Say(EMOTE_MAJOR_3, "Cinderlash Firelord hurls lava spears in a line.");
                    SpawnFrontalTelegraph(me, GO_PSX_BIG_FLAME, 5s);
                    SpawnFrontalTelegraph(me, GO_PSX_LAVA_FISSURE, 5s);
                    _events.ScheduleEvent(EVENT_RESOLVE_3, 1900ms);
                    _events.ScheduleEvent(EVENT_5, _phase20 ? 20s : 31s);
                    break;
                case EVENT_RESOLVE_3:
                    ResolveLavaSpearLine();
                    break;
                default:
                    break;
            }
        }

        void OnPhase20() override
        {
            Say(SAY_PHASE_20, "Cinderlash Firelord loses control of the lava.");
            _events.ScheduleEvent(EVENT_2, 3s);
            _events.ScheduleEvent(EVENT_3, 7s);
        }

        void BeginCinderbrand()
        {
            Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 40.0f, true);
            if (!target)
                target = me->GetVictim();

            if (!target)
                return;

            Say(EMOTE_MAJOR_2, "Cinderlash Firelord brands a player with living flame. Spread.");
            _brandX = target->GetPositionX();
            _brandY = target->GetPositionY();
            _brandZ = target->GetPositionZ();
            _brandTarget = target->GetGUID();
            SpawnVisualOnUnit(me, target, GO_PSX_BIG_FLAME, 5s);
            SpawnVisualOnUnit(me, target, GO_PSX_WARNING_RUNE_A, 5s);
            me->CastSpell(target, SPELL_LIVING_BOMB, true);
        }

        void ResolveCinderbrand()
        {
            SpawnTemporaryVisual(me, GO_PSX_BIG_FLAME, _brandX, _brandY, _brandZ, 0.0f, 4s);
            me->CastSpell(Position{_brandX, _brandY, _brandZ, 0.0f}, SPELL_LIVING_BOMB_EXPLOSION, true);
            me->CastSpell(Position{_brandX, _brandY, _brandZ, 0.0f}, SPELL_FLAMESTRIKE, true);
            if (Unit* target = ObjectAccessor::GetUnit(*me, _brandTarget))
                me->CastSpell(target, SPELL_LAVA_BURST, true);
            _brandTarget.Clear();
        }

        void ResolveLavaSpearLine()
        {
            if (Unit* victim = me->GetVictim())
                me->SetFacingToObject(victim);

            float const orientation = me->GetOrientation();
            float const fx = std::cos(orientation);
            float const fy = std::sin(orientation);
            float const lx = -std::sin(orientation);
            float const ly = std::cos(orientation);

            for (uint8 i = 1; i <= 6; ++i)
            {
                float const x = me->GetPositionX() + fx * 2.4f * float(i);
                float const y = me->GetPositionY() + fy * 2.4f * float(i);
                me->CastSpell(Position{x, y, me->GetPositionZ(), orientation}, SPELL_LAVA_BURST, true);
            }

            if (!me->GetMap())
                return;

            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
                if (Player* player = itr->GetSource())
                    if (player->IsAlive() && player->GetDistance(me) <= 18.0f)
                    {
                        float const dx = player->GetPositionX() - me->GetPositionX();
                        float const dy = player->GetPositionY() - me->GetPositionY();
                        float const along = dx * fx + dy * fy;
                        float const lateral = std::fabs(dx * lx + dy * ly);
                        if (along >= 1.5f && along <= 16.0f && lateral <= 2.3f)
                            Unit::DealDamage(me, player, 620 + std::min<uint32>(10, GetCapstoneTier()) * 55, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE, nullptr, false);
                    }
        }

        ObjectGuid _brandTarget;
        float _brandX = 0.0f;
        float _brandY = 0.0f;
        float _brandZ = 0.0f;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_ns_rfc_emberlash_pyromancerAI(creature);
    }
};

class npc_ns_rfc_riftcaller : public CreatureScript
{
public:
    npc_ns_rfc_riftcaller() : CreatureScript("npc_ns_rfc_riftcaller") { }

    struct npc_ns_rfc_riftcallerAI : public ns_rfc_base_ai
    {
        using ns_rfc_base_ai::ns_rfc_base_ai;

        void Schedule() override
        {
            Say(SAY_AGGRO, "Ember Riftcaller begins opening a shadow breach.");
            _events.ScheduleEvent(EVENT_1, 2s);
            _events.ScheduleEvent(EVENT_2, 9s);
            _events.ScheduleEvent(EVENT_3, 18s);
            _events.ScheduleEvent(EVENT_4, 14s);
            _events.ScheduleEvent(EVENT_5, 27s);
        }

        void Execute(uint32 eventId) override
        {
            switch (eventId)
            {
                case EVENT_1:
                    DoCastVictim(SPELL_SHADOW_BOLT);
                    _events.ScheduleEvent(EVENT_1, 5s, 7s);
                    break;
                case EVENT_2:
                    Say(EMOTE_MAJOR_1, "Ember Riftcaller marks a player with shadow chains.");
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 40.0f, true))
                    {
                        SpawnVisualOnUnit(me, target, GO_PSX_DEFILER_RUNE, 5s);
                        DoCast(target, SPELL_CURSE_OF_AGONY);
                    }
                    _events.ScheduleEvent(EVENT_2, 16s, 22s);
                    break;
                case EVENT_3:
                    Say(EMOTE_MAJOR_2, "Ember Riftcaller summons Ashenblade servants. Burn them down.");
                    SpawnVisualNear(me, GO_PSX_RITUAL_CIRCLE, 5.5f, Pi - 0.6f, 6s);
                    SpawnVisualNear(me, GO_PSX_RITUAL_CIRCLE, 5.5f, Pi + 0.6f, 6s);
                    SummonNear(me, NPC_SEARING_BLADE_CULTIST, 5.5f, Pi - 0.6f, 30s);
                    SummonNear(me, NPC_SEARING_BLADE_WARLOCK, 5.5f, Pi + 0.6f, 30s);
                    _events.ScheduleEvent(EVENT_3, 32s, 42s);
                    break;
                case EVENT_4:
                    BeginRiftImplosion();
                    _events.ScheduleEvent(EVENT_RESOLVE_1, 3000ms);
                    _events.ScheduleEvent(EVENT_4, _phase20 ? 17s : 24s);
                    break;
                case EVENT_RESOLVE_1:
                    ResolveRiftImplosion();
                    break;
                case EVENT_5:
                    Say(EMOTE_MAJOR_3, "Ember Riftcaller tears open ember rifts around the group.");
                    SpawnRiftBolts();
                    _events.ScheduleEvent(EVENT_5, _phase20 ? 22s : 34s);
                    break;
                default:
                    break;
            }
        }

        void OnPhase20() override
        {
            Say(SAY_PHASE_20, "Ember Riftcaller tears the breach wide open.");
            _events.ScheduleEvent(EVENT_3, 3s);
            _events.ScheduleEvent(EVENT_1, 5s);
        }

        void BeginRiftImplosion()
        {
            Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 40.0f, true);
            if (!target)
                target = me->GetVictim();

            if (!target)
                return;

            Say(EMOTE_MAJOR_1, "A shadow rift forms under a player. Move before it implodes.");
            _riftX = target->GetPositionX();
            _riftY = target->GetPositionY();
            _riftZ = target->GetPositionZ();
            SpawnTemporaryVisual(me, GO_PSX_DEFILER_RUNE, _riftX, _riftY, _riftZ, target->GetOrientation(), 6s);
            SpawnTemporaryVisual(me, GO_PSX_BLACK_SMOKE, _riftX, _riftY, _riftZ, target->GetOrientation(), 6s);
            me->CastSpell(Position{_riftX, _riftY, _riftZ, target->GetOrientation()}, SPELL_GROUND_FISSURE, true);
        }

        void ResolveRiftImplosion()
        {
            SpawnTemporaryVisual(me, GO_PSX_DEMONIC_CRYSTAL, _riftX, _riftY, _riftZ, 0.0f, 4s);
            me->CastSpell(Position{_riftX, _riftY, _riftZ, 0.0f}, SPELL_SHADOW_BOLT, true);
            DamagePlayersNear(_riftX, _riftY, _riftZ, IsCapstoneAtLeast(7) ? 5.8f : 4.6f, 650 + std::min<uint32>(10, GetCapstoneTier()) * 60);
        }

        void SpawnRiftBolts()
        {
            uint8 const count = IsCapstoneAtLeast(7) ? 4 : 3;
            for (uint8 i = 0; i < count; ++i)
            {
                Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 40.0f, true);
                if (!target)
                    target = me->GetVictim();

                if (!target)
                    continue;

                SpawnVisualOnUnit(me, target, GO_PSX_DEFILER_RUNE, 4s);
                me->CastSpell(target, i % 2 ? SPELL_CURSE_OF_WEAKNESS : SPELL_CURSE_OF_AGONY, true);
                me->CastSpell(target, SPELL_SHADOW_BOLT, true);
            }
        }

        void DamagePlayersNear(float x, float y, float z, float radius, uint32 damage)
        {
            if (!me->GetMap())
                return;

            Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
                if (Player* player = itr->GetSource())
                    if (player->IsAlive() && player->GetDistance(x, y, z) <= radius)
                        Unit::DealDamage(me, player, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_SHADOW, nullptr, false);
        }

        float _riftX = 0.0f;
        float _riftY = 0.0f;
        float _riftZ = 0.0f;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_ns_rfc_riftcallerAI(creature);
    }
};

int8 GetTaragamanWardIndex(GameObject const* ward)
{
    if (!ward)
        return -1;

    ObjectGuid::LowType const spawnId = ward->GetSpawnId();
    for (uint8 i = 0; i < TaragamanWardNodes.size(); ++i)
        if (TaragamanWardNodes[i].Guid == spawnId)
            return int8(i);

    int8 nearestIndex = -1;
    float nearestDistSq = 36.0f;
    for (uint8 i = 0; i < TaragamanWardNodes.size(); ++i)
    {
        TaragamanWardNode const& node = TaragamanWardNodes[i];
        float const dx = ward->GetPositionX() - node.X;
        float const dy = ward->GetPositionY() - node.Y;
        float const dz = ward->GetPositionZ() - node.Z;
        float const distSq = dx * dx + dy * dy + dz * dz;
        if (distSq < nearestDistSq)
        {
            nearestDistSq = distSq;
            nearestIndex = int8(i);
        }
    }

    return nearestIndex;
}

bool IsTaragamanWardCreature(Creature* creature)
{
    if (!creature || !creature->IsAlive() || creature->IsSummon() || creature->GetEntry() == NPC_TARAGAMAN)
        return false;

    switch (creature->GetEntry())
    {
        case NPC_SEARING_BLADE_CULTIST:
        case NPC_SEARING_BLADE_ENFORCER:
        case NPC_SEARING_BLADE_WARLOCK:
        case NPC_EMBERLASH_PYROMANCER:
            return true;
        default:
            return false;
    }
}

uint32 CountAliveTaragamanWardCreatures(GameObject* ward, TaragamanWardNode const& node)
{
    uint32 alive = 0;
    for (uint32 entry : { NPC_SEARING_BLADE_CULTIST, NPC_SEARING_BLADE_ENFORCER, NPC_SEARING_BLADE_WARLOCK, NPC_EMBERLASH_PYROMANCER })
    {
        std::list<Creature*> creatures;
        GetCreatureListWithEntryInGrid(creatures, ward, entry, node.Radius);
        for (Creature* creature : creatures)
        {
            if (!IsTaragamanWardCreature(creature))
                continue;

            float const x = creature->GetPositionX();
            float const y = creature->GetPositionY();
            if (x >= -305.0f && x <= -180.0f && y >= 85.0f && y <= 170.0f)
                ++alive;
        }
    }

    return alive;
}

class go_ns_rfc_taragaman_flame_ward : public GameObjectScript
{
public:
    go_ns_rfc_taragaman_flame_ward() : GameObjectScript("go_ns_rfc_taragaman_flame_ward") { }

    struct go_ns_rfc_taragaman_flame_wardAI : public GameObjectAI
    {
        go_ns_rfc_taragaman_flame_wardAI(GameObject* go) : GameObjectAI(go) { }

        bool OnGossipHello(Player* player) override
        {
            if (!player || me->GetMapId() != MapRagefireChasm)
                return true;

            int8 const wardIndex = GetTaragamanWardIndex(me);
            if (wardIndex < 0)
            {
                player->GetSession()->SendNotification("This Flame Ward is not bound to Thar'goran.");
                return true;
            }

            uint32 const instanceKey = GetTaragamanInstanceKey(me);
            uint8 const wardMask = 1 << uint8(wardIndex);
            if (TaragamanDeactivatedWardsByInstance[instanceKey] & wardMask)
            {
                player->GetSession()->SendNotification("This Flame Ward has already been disabled.");
                return true;
            }

            TaragamanWardNode const& node = TaragamanWardNodes[wardIndex];
            uint32 const alive = CountAliveTaragamanWardCreatures(me, node);
            if (alive)
            {
                player->GetSession()->SendNotification("This Flame Ward is still protected by %u nearby enemies.", alive);
                SpawnTemporaryVisual(me, GO_PSX_BIG_FLAME, node.X, node.Y, node.Z, node.O, 4s);
                return true;
            }

            TaragamanDeactivatedWardsByInstance[instanceKey] |= wardMask;
            me->SetFlag(GO_FLAG_NOT_SELECTABLE);
            me->SetGoState(GO_STATE_ACTIVE);
            SpawnTemporaryVisual(me, GO_PSX_LAVA_FISSURE, node.X, node.Y, node.Z, node.O, 5s);
            SpawnTemporaryVisual(me, GO_PSX_BLACK_SMOKE, node.X, node.Y, node.Z, node.O, 5s);
            player->GetSession()->SendNotification("Flame Ward disabled: %u/4.", CountTaragamanWardMaskBits(TaragamanDeactivatedWardsByInstance[instanceKey]));

            if (Creature* taragaman = me->FindNearestCreature(NPC_TARAGAMAN, 125.0f, true))
                taragaman->AI()->DoAction(1);

            me->DespawnOrUnsummon(2s, 7_days);
            return true;
        }
    };

    GameObjectAI* GetAI(GameObject* go) const override
    {
        return new go_ns_rfc_taragaman_flame_wardAI(go);
    }
};
}

void AddSC_custom_rfc_overhaul()
{
    new boss_ns_rfc_oggleflint();
    new boss_ns_rfc_taragaman();
    new boss_ns_rfc_jergosh();
    new boss_ns_rfc_bazzalan();
    new npc_ns_rfc_trogg();
    new npc_ns_rfc_shaman();
    new npc_ns_rfc_borer_elemental();
    new npc_ns_rfc_cultist();
    new npc_ns_rfc_enforcer();
    new npc_ns_rfc_warlock();
    new npc_ns_rfc_stonejaw_breaker();
    new npc_ns_rfc_emberlash_pyromancer();
    new npc_ns_rfc_riftcaller();
    new go_ns_rfc_taragaman_flame_ward();
}
