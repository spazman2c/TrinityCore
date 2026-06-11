/*
 * Private Server X - Season 2 Deadmines: Iron Tide.
 */

#include "ScriptMgr.h"
#include "custom_dungeon_challenge_api.h"
#include "GameObject.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr uint32 MapDeadmines = 36;
constexpr uint32 DungeonDeadminesIronTide = 2002;
constexpr float Pi = 3.14159265359f;

enum DeadminesEntries : uint32
{
    NPC_GLUBTOK                = 644,
    NPC_HELIX_OAF              = 642,
    NPC_HELIX                  = 643,
    NPC_FOE_REAPER             = 1763,
    NPC_SMITE_DECK_ENFORCER    = 646,
    NPC_RIPSNARL               = 647,
    NPC_COOKIE                 = 645,
    NPC_VANESSA                = 639,

    NPC_DEFIAS_MINER           = 598,
    NPC_GOBLIN_ENGINEER        = 622,
    NPC_GOBLIN_WOODCARVER      = 641,
    NPC_DEFIAS_OVERSEER        = 634,
    NPC_DEFIAS_BLACKGUARD      = 636,
    NPC_DEFIAS_PIRATE          = 657,
    NPC_DEFIAS_EVOKER          = 1729,
    NPC_GOBLIN_CRAFTSMAN       = 1731,
    NPC_DEFIAS_SQUALLSHAPER    = 1732,
    NPC_GOBLIN_SHIPBUILDER     = 3947,
    NPC_DEFIAS_STRIP_MINER     = 4416,
    NPC_DEFIAS_TASKMASTER      = 4417,
    NPC_DEFIAS_WIZARD          = 4418,

    NPC_PSX_POWDER_RUNNER      = 920200,
    NPC_PSX_VANCLEEF_ASSASSIN  = 920201,
    NPC_PSX_BOARDING_PARTY     = 920202,
    NPC_PSX_MINE_RAT           = 920203,
    NPC_PSX_REAPER_PROTOTYPE   = 920204,
    NPC_PSX_REPAIR_BOT         = 920205,
    NPC_PSX_FREEZING_VAPOR     = 920206,
    NPC_PSX_NIGHTMARE_SHADE    = 920207
};

enum DeadminesSpells : uint32
{
    SPELL_STRIKE               = 11976,
    SPELL_CLEAVE               = 40505,
    SPELL_UPPERCUT             = 18072,
    SPELL_FIRE_NOVA            = 11970,
    SPELL_BLAST_WAVE           = 30600,
    SPELL_IMMOLATE             = 20800,
    SPELL_SHADOW_BOLT          = 20791,
    SPELL_ARCANE_BLAST         = 38881,
    SPELL_ARCANE_EXPLOSION     = 33237,
    SPELL_FROSTBOLT            = 15497,
    SPELL_FROST_NOVA           = 11831,
    SPELL_FROST_SHOCK          = 12548,
    SPELL_DEADLY_POISON        = 2818,
    SPELL_NECROTIC_POISON      = 36693,
    SPELL_DISARM               = 6713,
    SPELL_THRASH               = 3391,
    SPELL_WHIRLWIND            = 13736,
    SPELL_SHOOT                = 6660,
    SPELL_FIREBALL             = 9053,
    SPELL_PYROBLAST            = 33975,
    SPELL_CHAINED_ICE          = 113,
    SPELL_MOLTEN_METAL         = 5213,
    SPELL_ACID_SPLASH          = 6306,
    SPELL_COOKIES_COOKING      = 5174,
    SPELL_STOMP                = 6432,
    SPELL_SMITE_SLAM           = 6435,
    SPELL_REND                 = 6547,
    SPELL_BATTLE_SHOUT         = 5242,
    SPELL_SMOKE_BOMB           = 49075,
    SPELL_EXPLOSION            = 5255,
    SPELL_SEAFORIUM_BLAST      = 66676,
    SPELL_POISON_CLOUD         = 24319
};

enum DeadminesVisuals : uint32
{
    GO_WARNING_RUNE_A          = 244708,
    GO_WARNING_RUNE_B          = 244709,
    GO_SMOKE                   = 244703,
    GO_FLAME                   = 244704,
    GO_TRIAL_CIRCLE            = 244707,
    GO_POWDER_KEG              = 920200,
    GO_CANNON_MARKER           = 920201
};

enum BossProfile : uint8
{
    PROFILE_GLUBTOK,
    PROFILE_HELIX_OAF,
    PROFILE_HELIX,
    PROFILE_FOE_REAPER,
    PROFILE_SMITE,
    PROFILE_RIPSNARL,
    PROFILE_COOKIE,
    PROFILE_VANESSA
};

enum CommonEvents : uint32
{
    EVENT_PRIMARY = 1,
    EVENT_SECONDARY,
    EVENT_TERTIARY,
    EVENT_SPECIAL,
    EVENT_SUMMON,
    EVENT_RESOLVE_PRIMARY,
    EVENT_RESOLVE_SECONDARY
};

QuaternionData MakeRotation(float orientation)
{
    return QuaternionData(0.0f, 0.0f, std::sin(orientation / 2.0f), std::cos(orientation / 2.0f));
}

void Warn(Creature* creature, char const* text)
{
    if (creature && creature->GetMapId() == MapDeadmines)
        creature->TextEmote(text, nullptr, true);
}

void SpawnVisual(WorldObject* anchor, uint32 entry, float x, float y, float z, float orientation, Seconds duration)
{
    if (!anchor || !entry)
        return;

    if (GameObject* visual = anchor->SummonGameObject(entry, x, y, z + 0.03f, orientation, MakeRotation(orientation), duration, GO_SUMMON_TIMED_DESPAWN))
        visual->SetGoState(GO_STATE_READY);
}

void SpawnVisualOn(WorldObject* anchor, WorldObject* target, uint32 entry, Seconds duration = 5s)
{
    if (!anchor || !target)
        return;

    SpawnVisual(anchor, entry, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), target->GetOrientation(), duration);
}

void SpawnVisualNear(Creature* creature, uint32 entry, float distance, float angleOffset, Seconds duration = 5s)
{
    if (!creature)
        return;

    float const angle = creature->GetOrientation() + angleOffset;
    SpawnVisual(creature, entry, creature->GetPositionX() + std::cos(angle) * distance,
        creature->GetPositionY() + std::sin(angle) * distance, creature->GetPositionZ(), angle, duration);
}

void SpawnVisualCircle(Creature* creature, uint32 entry, float radius, uint8 count, Seconds duration = 5s)
{
    if (!creature || !count)
        return;

    for (uint8 i = 0; i < count; ++i)
    {
        float const angle = creature->GetOrientation() + 2.0f * Pi * float(i) / float(count);
        SpawnVisual(creature, entry, creature->GetPositionX() + std::cos(angle) * radius,
            creature->GetPositionY() + std::sin(angle) * radius, creature->GetPositionZ(), angle, duration);
    }
}

Creature* SummonNear(Creature* summoner, uint32 entry, float distance, float angleOffset, Milliseconds duration = 30s)
{
    if (!summoner)
        return nullptr;

    float const angle = summoner->GetOrientation() + angleOffset;
    Creature* summon = summoner->SummonCreature(entry, summoner->GetPositionX() + std::cos(angle) * distance,
        summoner->GetPositionY() + std::sin(angle) * distance, summoner->GetPositionZ(), angle, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, duration);
    if (summon && summoner->GetVictim())
        summon->AI()->AttackStart(summoner->GetVictim());

    return summon;
}

struct psx_dm_base_ai : public ScriptedAI
{
    psx_dm_base_ai(Creature* creature) : ScriptedAI(creature), _summons(me) { }

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
        _phase75 = false;
        _phase50 = false;
        _phase25 = false;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        RefreshChallengeSnapshot();
        _events.Reset();
        if (!IsSeasonTwoRun())
            return;

        Schedule();
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
        if (me->GetVictim())
            summon->AI()->AttackStart(me->GetVictim());
    }

    void JustDied(Unit* /*killer*/) override
    {
        _summons.DespawnAll();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        _summons.DespawnAll();
        ScriptedAI::EnterEvadeMode(why);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!IsSeasonTwoRun())
            return;

        if (!_phase75 && me->HealthBelowPctDamaged(75, damage))
        {
            _phase75 = true;
            OnPhase75();
        }

        if (!_phase50 && me->HealthBelowPctDamaged(50, damage))
        {
            _phase50 = true;
            OnPhase50();
        }

        if (!_phase25 && me->HealthBelowPctDamaged(25, damage))
        {
            _phase25 = true;
            OnPhase25();
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (!IsSeasonTwoRun())
        {
            DoMeleeAttackIfReady();
            return;
        }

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
    virtual void OnPhase75() { }
    virtual void OnPhase50() { }
    virtual void OnPhase25() { }

    void RefreshChallengeSnapshot()
    {
        _challenge = {};
        GetDungeonChallengeRunSnapshot(me ? me->GetMap() : nullptr, _challenge);
    }

    bool IsSeasonTwoRun()
    {
        RefreshChallengeSnapshot();
        return me->GetMapId() == MapDeadmines && _challenge.Active && _challenge.DungeonId == DungeonDeadminesIronTide;
    }

    uint32 CapstoneTier()
    {
        RefreshChallengeSnapshot();
        return _challenge.DungeonId == DungeonDeadminesIronTide ? _challenge.CapstoneTier : 0;
    }

    void CastRandom(uint32 spellId, float range = 45.0f)
    {
        if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, range, true))
            DoCast(target, spellId);
    }

    void PowderBlast(uint8 count)
    {
        Warn(me, "Powder kegs are armed. Move away from the marked blasts.");
        for (uint8 i = 0; i < count; ++i)
        {
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 45.0f, true))
                SpawnVisualOn(me, target, GO_POWDER_KEG, 4s);
        }
        _events.ScheduleEvent(EVENT_RESOLVE_PRIMARY, 2800ms);
    }

    EventMap _events;
    SummonList _summons;
    DungeonChallengeRunSnapshot _challenge;
    bool _phase75 = false;
    bool _phase50 = false;
    bool _phase25 = false;
};

struct psx_dm_boss_ai : public psx_dm_base_ai
{
    psx_dm_boss_ai(Creature* creature, BossProfile profile) : psx_dm_base_ai(creature), _profile(profile) { }

    void Schedule() override
    {
        switch (_profile)
        {
            case PROFILE_GLUBTOK:
                Warn(me, "Glubtok ignites the mine. Watch the fire wall and arcane blasts.");
                _events.ScheduleEvent(EVENT_PRIMARY, 4s);
                _events.ScheduleEvent(EVENT_SECONDARY, 12s);
                _events.ScheduleEvent(EVENT_SPECIAL, 22s);
                break;
            case PROFILE_HELIX_OAF:
                Warn(me, "Helix's oaf charges through the workers' line.");
                _events.ScheduleEvent(EVENT_PRIMARY, 5s);
                _events.ScheduleEvent(EVENT_SECONDARY, 12s);
                _events.ScheduleEvent(EVENT_SUMMON, 18s);
                break;
            case PROFILE_HELIX:
                Warn(me, "Helix Gearbreaker arms bombs and calls the rat pack.");
                _events.ScheduleEvent(EVENT_PRIMARY, 5s);
                _events.ScheduleEvent(EVENT_SECONDARY, 11s);
                _events.ScheduleEvent(EVENT_SUMMON, 16s);
                break;
            case PROFILE_FOE_REAPER:
                Warn(me, "The Iron Reaper powers up. Protect the prototype and stop repairs.");
                _events.ScheduleEvent(EVENT_PRIMARY, 4s);
                _events.ScheduleEvent(EVENT_SECONDARY, 10s);
                _events.ScheduleEvent(EVENT_SUMMON, 18s);
                break;
            case PROFILE_SMITE:
                Warn(me, "Mr. Smite locks down the gangplank as a deck enforcer.");
                _events.ScheduleEvent(EVENT_PRIMARY, 6s);
                _events.ScheduleEvent(EVENT_SECONDARY, 14s);
                _events.ScheduleEvent(EVENT_SPECIAL, 28s);
                break;
            case PROFILE_RIPSNARL:
                Warn(me, "Admiral Ripsnarl rolls freezing fog across the deck.");
                _events.ScheduleEvent(EVENT_PRIMARY, 4s);
                _events.ScheduleEvent(EVENT_SECONDARY, 12s);
                _events.ScheduleEvent(EVENT_SUMMON, 20s);
                break;
            case PROFILE_COOKIE:
                Warn(me, "Cookie scatters good meals and bad batches across the deck.");
                _events.ScheduleEvent(EVENT_PRIMARY, 5s);
                _events.ScheduleEvent(EVENT_SECONDARY, 11s);
                _events.ScheduleEvent(EVENT_SPECIAL, 20s);
                break;
            case PROFILE_VANESSA:
                Warn(me, "Vanessa VanCleef forces the party through a waking nightmare.");
                _events.ScheduleEvent(EVENT_PRIMARY, 5s);
                _events.ScheduleEvent(EVENT_SECONDARY, 15s);
                _events.ScheduleEvent(EVENT_SPECIAL, 20s);
                _events.ScheduleEvent(EVENT_SUMMON, 26s);
                break;
        }
    }

    void Execute(uint32 eventId) override
    {
        switch (eventId)
        {
            case EVENT_PRIMARY:
                ExecutePrimary();
                break;
            case EVENT_SECONDARY:
                ExecuteSecondary();
                break;
            case EVENT_TERTIARY:
                ExecuteTertiary();
                break;
            case EVENT_SPECIAL:
                ExecuteSpecial();
                break;
            case EVENT_SUMMON:
                ExecuteSummon();
                break;
            case EVENT_RESOLVE_PRIMARY:
                DoCastAOE(_profile == PROFILE_GLUBTOK ? SPELL_BLAST_WAVE : SPELL_FIRE_NOVA);
                break;
            case EVENT_RESOLVE_SECONDARY:
                DoCastVictim(SPELL_CLEAVE);
                break;
        }
    }

    void OnPhase75() override
    {
        if (_profile == PROFILE_VANESSA)
            NightmareWave(2);
        if (_profile == PROFILE_FOE_REAPER)
            SummonPrototype();
        if (_profile == PROFILE_RIPSNARL)
            VaporWave(CapstoneTier() >= 4 ? 3 : 2);
    }

    void OnPhase50() override
    {
        switch (_profile)
        {
            case PROFILE_HELIX:
                Warn(me, "Helix triggers the Rat Pack protocol.");
                RatPack(CapstoneTier() >= 6 ? 12 : 8);
                break;
            case PROFILE_SMITE:
                Warn(me, "Mr. Smite swaps weapons and stomps the deck.");
                DoCastAOE(SPELL_STOMP);
                break;
            case PROFILE_VANESSA:
                NightmareWave(3);
                break;
            case PROFILE_GLUBTOK:
                Warn(me, "Glubtok splits fire and frost across the room.");
                DoCastAOE(SPELL_ARCANE_EXPLOSION);
                SpawnVisualCircle(me, GO_FLAME, 7.0f, 8, 8s);
                break;
            default:
                PowderBlast(CapstoneTier() >= 5 ? 4 : 2);
                break;
        }
    }

    void OnPhase25() override
    {
        if (_profile == PROFILE_VANESSA)
        {
            Warn(me, "Final nightmare! Vanessa calls every remaining memory.");
            DoCast(me, SPELL_BATTLE_SHOUT);
            NightmareWave(CapstoneTier() >= 8 ? 5 : 3);
        }
        else
            _events.ScheduleEvent(EVENT_SPECIAL, 2s);
    }

    void ExecutePrimary()
    {
        switch (_profile)
        {
            case PROFILE_GLUBTOK:
                CastRandom(RAND(SPELL_FIREBALL, SPELL_FROSTBOLT, SPELL_ARCANE_BLAST));
                _events.ScheduleEvent(EVENT_PRIMARY, 9s, 12s);
                break;
            case PROFILE_HELIX_OAF:
                Warn(me, "The oaf winds up a body slam. Move from the line.");
                SpawnVisualNear(me, GO_CANNON_MARKER, 5.0f, 0.0f, 4s);
                DoCastVictim(SPELL_UPPERCUT);
                _events.ScheduleEvent(EVENT_PRIMARY, 12s, 15s);
                break;
            case PROFILE_HELIX:
                PowderBlast(CapstoneTier() >= 5 ? 3 : 2);
                _events.ScheduleEvent(EVENT_PRIMARY, 10s, 13s);
                break;
            case PROFILE_FOE_REAPER:
                Warn(me, "Harvest sweep. Step away from the marked arc.");
                SpawnVisualCircle(me, GO_CANNON_MARKER, 4.5f, 5, 4s);
                DoCastAOE(SPELL_WHIRLWIND);
                _events.ScheduleEvent(EVENT_PRIMARY, 12s, 16s);
                break;
            case PROFILE_SMITE:
                DoCastAOE(SPELL_STOMP);
                _events.ScheduleEvent(EVENT_PRIMARY, 16s, 20s);
                break;
            case PROFILE_RIPSNARL:
                CastRandom(SPELL_SHOOT);
                _events.ScheduleEvent(EVENT_PRIMARY, 6s, 8s);
                break;
            case PROFILE_COOKIE:
                CastRandom(RAND(SPELL_ACID_SPLASH, SPELL_NECROTIC_POISON));
                _events.ScheduleEvent(EVENT_PRIMARY, 9s, 12s);
                break;
            case PROFILE_VANESSA:
                DoCastVictim(SPELL_THRASH);
                _events.ScheduleEvent(EVENT_PRIMARY, 8s, 11s);
                break;
            default:
                DoCastVictim(SPELL_DISARM);
                _events.ScheduleEvent(EVENT_PRIMARY, 11s, 14s);
                break;
        }
    }

    void ExecuteSecondary()
    {
        switch (_profile)
        {
            case PROFILE_GLUBTOK:
                Warn(me, "Fire wall crossing. Pass through the gap.");
                FireWall(CapstoneTier() >= 7 ? 7 : 5);
                _events.ScheduleEvent(EVENT_SECONDARY, 18s, 24s);
                break;
            case PROFILE_HELIX_OAF:
                DoCastAOE(SPELL_STOMP);
                SummonNear(me, NPC_PSX_MINE_RAT, 5.0f, Pi - 0.5f, 20s);
                SummonNear(me, NPC_PSX_MINE_RAT, 5.0f, Pi + 0.5f, 20s);
                _events.ScheduleEvent(EVENT_SECONDARY, 20s, 25s);
                break;
            case PROFILE_HELIX:
                RatPack(CapstoneTier() >= 8 ? 10 : 6);
                _events.ScheduleEvent(EVENT_SECONDARY, 18s, 22s);
                break;
            case PROFILE_FOE_REAPER:
                Warn(me, "Overdrive pulse. The Iron Reaper vents unstable energy.");
                SpawnVisualCircle(me, GO_TRIAL_CIRCLE, 6.0f, 6, 5s);
                DoCastAOE(SPELL_ARCANE_EXPLOSION);
                _events.ScheduleEvent(EVENT_SECONDARY, 18s, 24s);
                break;
            case PROFILE_SMITE:
                Warn(me, "Gangplank charge. Clear the marked line.");
                SpawnVisualNear(me, GO_CANNON_MARKER, 4.0f, 0.0f, 4s);
                SpawnVisualNear(me, GO_CANNON_MARKER, 8.0f, 0.0f, 4s);
                _events.ScheduleEvent(EVENT_RESOLVE_SECONDARY, 2500ms);
                _events.ScheduleEvent(EVENT_SECONDARY, 20s, 26s);
                break;
            case PROFILE_RIPSNARL:
                Warn(me, "Freezing vapor coalesces in the fog.");
                VaporWave(CapstoneTier() >= 6 ? 3 : 2);
                _events.ScheduleEvent(EVENT_SECONDARY, 18s, 22s);
                break;
            case PROFILE_COOKIE:
                FoodThrow(CapstoneTier() >= 6 ? 7 : 5);
                _events.ScheduleEvent(EVENT_SECONDARY, 18s, 24s);
                break;
            case PROFILE_VANESSA:
                Warn(me, "Nightmare smoke covers the deck.");
                SpawnVisualCircle(me, GO_SMOKE, 6.0f, 6, 8s);
                CastRandom(SPELL_DEADLY_POISON);
                _events.ScheduleEvent(EVENT_SECONDARY, 18s, 23s);
                break;
            default:
                CastRandom(SPELL_STRIKE);
                _events.ScheduleEvent(EVENT_SECONDARY, 12s, 16s);
                break;
        }
    }

    void ExecuteTertiary()
    {
        DoCastAOE(SPELL_FIRE_NOVA);
        _events.ScheduleEvent(EVENT_TERTIARY, 24s, 32s);
    }

    void ExecuteSpecial()
    {
        switch (_profile)
        {
            case PROFILE_GLUBTOK:
                Warn(me, "Arcane feedback detonates under the party.");
                SpawnVisualCircle(me, GO_WARNING_RUNE_A, 5.0f, CapstoneTier() >= 6 ? 8 : 5, 5s);
                DoCastAOE(SPELL_ARCANE_EXPLOSION);
                _events.ScheduleEvent(EVENT_SPECIAL, 24s, 30s);
                break;
            case PROFILE_FOE_REAPER:
                SummonRepairBots(CapstoneTier() >= 5 ? 3 : 2);
                _events.ScheduleEvent(EVENT_SPECIAL, 24s, 32s);
                break;
            case PROFILE_SMITE:
                DoCastVictim(SPELL_SMITE_SLAM);
                DoCast(me, SPELL_BATTLE_SHOUT);
                _events.ScheduleEvent(EVENT_SPECIAL, 30s, 38s);
                break;
            case PROFILE_COOKIE:
                FoodThrow(CapstoneTier() >= 8 ? 8 : 5);
                DoCastAOE(SPELL_POISON_CLOUD);
                _events.ScheduleEvent(EVENT_SPECIAL, 24s, 30s);
                break;
            case PROFILE_VANESSA:
                Warn(me, "Nightmare Elixir burns. Reach Vanessa before the ship collapses.");
                SpawnVisualCircle(me, GO_FLAME, 8.0f, CapstoneTier() >= 9 ? 10 : 7, 8s);
                NightmareWave(CapstoneTier() >= 7 ? 4 : 2);
                _events.ScheduleEvent(EVENT_SPECIAL, 28s, 34s);
                break;
            default:
                PowderBlast(CapstoneTier() >= 8 ? 4 : 2);
                _events.ScheduleEvent(EVENT_SPECIAL, 28s, 36s);
                break;
        }
    }

    void ExecuteSummon()
    {
        switch (_profile)
        {
            case PROFILE_HELIX_OAF:
            case PROFILE_HELIX:
                RatPack(CapstoneTier() >= 4 ? 8 : 5);
                _events.ScheduleEvent(EVENT_SUMMON, 30s, 38s);
                break;
            case PROFILE_FOE_REAPER:
                SummonRepairBots(CapstoneTier() >= 6 ? 3 : 2);
                _events.ScheduleEvent(EVENT_SUMMON, 32s, 40s);
                break;
            case PROFILE_RIPSNARL:
                VaporWave(CapstoneTier() >= 7 ? 4 : 2);
                _events.ScheduleEvent(EVENT_SUMMON, 28s, 36s);
                break;
            case PROFILE_VANESSA:
                NightmareWave(CapstoneTier() >= 6 ? 4 : 2);
                _events.ScheduleEvent(EVENT_SUMMON, 32s, 40s);
                break;
            default:
                PowderBlast(2);
                _events.ScheduleEvent(EVENT_SUMMON, 30s, 40s);
                break;
        }
    }

    void RatPack(uint8 count)
    {
        Warn(me, "Mine rats flood the room. Burn them before they overwhelm the party.");
        for (uint8 i = 0; i < count; ++i)
        {
            float const offset = (float(i) - float(count - 1) / 2.0f) * 0.35f;
            SummonNear(me, NPC_PSX_MINE_RAT, 7.0f + float(i % 3), Pi + offset, 25s);
        }
    }

    void SummonPrototype()
    {
        Warn(me, "A battered prototype reaper joins the fight. Keep it alive for the clean clear.");
        SummonNear(me, NPC_PSX_REAPER_PROTOTYPE, 9.0f, Pi, 45s);
    }

    void SummonRepairBots(uint8 count)
    {
        Warn(me, "Repair bots move to restore the Iron Reaper. Kill them quickly.");
        for (uint8 i = 0; i < count; ++i)
        {
            float const offset = (float(i) - float(count - 1) / 2.0f) * 0.6f;
            SummonNear(me, NPC_PSX_REPAIR_BOT, 7.0f, Pi + offset, 30s);
        }
    }

    void VaporWave(uint8 count)
    {
        Warn(me, "Freezing vapors drift through the fog.");
        for (uint8 i = 0; i < count; ++i)
        {
            float const offset = (float(i) - float(count - 1) / 2.0f) * 0.7f;
            SummonNear(me, NPC_PSX_FREEZING_VAPOR, 8.0f, Pi + offset, 35s);
        }
    }

    void NightmareWave(uint8 count)
    {
        Warn(me, "Nightmare shades mark players for execution.");
        for (uint8 i = 0; i < count; ++i)
        {
            float const offset = (float(i) - float(count - 1) / 2.0f) * 0.7f;
            SummonNear(me, NPC_PSX_NIGHTMARE_SHADE, 8.0f, Pi + offset, 35s);
        }
    }

    void FireWall(uint8 markers)
    {
        for (uint8 i = 0; i < markers; ++i)
        {
            float const offset = (float(i) - float(markers - 1) / 2.0f) * 2.0f;
            SpawnVisual(me, GO_FLAME, me->GetPositionX() + std::cos(me->GetOrientation() + Pi / 2.0f) * offset,
                me->GetPositionY() + std::sin(me->GetOrientation() + Pi / 2.0f) * offset,
                me->GetPositionZ(), me->GetOrientation(), 6s);
        }
        _events.ScheduleEvent(EVENT_RESOLVE_PRIMARY, 2500ms);
    }

    void FoodThrow(uint8 count)
    {
        Warn(me, "Cookie throws meals. Good food helps; bad batches rot fast.");
        for (uint8 i = 0; i < count; ++i)
        {
            uint32 const visual = (i % 3 == 0) ? GO_SMOKE : GO_TRIAL_CIRCLE;
            float const angle = me->GetOrientation() + 2.0f * Pi * float(i) / float(count);
            SpawnVisual(me, visual, me->GetPositionX() + std::cos(angle) * 5.0f,
                me->GetPositionY() + std::sin(angle) * 5.0f, me->GetPositionZ(), angle, 8s);
        }
        CastRandom(SPELL_COOKIES_COOKING);
    }

    BossProfile _profile;
};

struct psx_dm_trash_ai : public psx_dm_base_ai
{
    psx_dm_trash_ai(Creature* creature, uint8 archetype) : psx_dm_base_ai(creature), _archetype(archetype) { }

    void Schedule() override
    {
        _events.ScheduleEvent(EVENT_PRIMARY, 3s, 6s);
        _events.ScheduleEvent(EVENT_SECONDARY, 10s, 16s);
    }

    void Execute(uint32 eventId) override
    {
        if (eventId == EVENT_RESOLVE_PRIMARY)
        {
            DoCastAOE(SPELL_FIRE_NOVA);
            return;
        }

        if (eventId == EVENT_PRIMARY)
        {
            switch (_archetype)
            {
                case 1:
                    Warn(me, "A Defias Lookout reaches for the alarm bell. Interrupt it.");
                    DoCast(me, SPELL_BATTLE_SHOUT);
                    break;
                case 2:
                    SpawnVisualOn(me, me, GO_POWDER_KEG, 4s);
                    _events.ScheduleEvent(EVENT_RESOLVE_PRIMARY, 2500ms);
                    break;
                case 3:
                    CastRandom(SPELL_FIREBALL);
                    break;
                case 4:
                    CastRandom(SPELL_SHOOT);
                    break;
                case 5:
                    DoCastVictim(SPELL_REND);
                    break;
                case 6:
                    DoCastVictim(SPELL_FROST_SHOCK);
                    break;
                case 7:
                    CastRandom(SPELL_SHADOW_BOLT);
                    break;
                case 8:
                    DoCastVictim(SPELL_ARCANE_BLAST);
                    break;
                default:
                    DoCastVictim(SPELL_STRIKE);
                    break;
            }
            _events.ScheduleEvent(EVENT_PRIMARY, 8s, 12s);
            return;
        }

        switch (_archetype)
        {
            case 1:
                SummonNear(me, NPC_DEFIAS_MINER, 6.0f, Pi, 25s);
                break;
            case 2:
                PowderBlast(1);
                break;
            case 3:
                DoCastVictim(SPELL_CHAINED_ICE);
                break;
            case 4:
                SpawnVisualNear(me, GO_CANNON_MARKER, 6.0f, 0.0f, 4s);
                CastRandom(SPELL_SHOOT);
                break;
            case 5:
                DoCastAOE(SPELL_SEAFORIUM_BLAST);
                break;
            case 6:
                DoCastAOE(SPELL_FROST_NOVA);
                break;
            case 7:
                CastRandom(SPELL_DEADLY_POISON);
                break;
            case 8:
                DoCast(me, SPELL_BATTLE_SHOUT);
                break;
            default:
                DoCastVictim(SPELL_CLEAVE);
                break;
        }
        _events.ScheduleEvent(EVENT_SECONDARY, 14s, 20s);
    }

    uint8 _archetype;
};

class boss_psx_dm_glubtok : public CreatureScript
{
public:
    boss_psx_dm_glubtok() : CreatureScript("boss_psx_dm_glubtok") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_boss_ai(creature, PROFILE_GLUBTOK); }
};

class boss_psx_dm_helix_oaf : public CreatureScript
{
public:
    boss_psx_dm_helix_oaf() : CreatureScript("boss_psx_dm_helix_oaf") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_boss_ai(creature, PROFILE_HELIX_OAF); }
};

class boss_psx_dm_helix : public CreatureScript
{
public:
    boss_psx_dm_helix() : CreatureScript("boss_psx_dm_helix") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_boss_ai(creature, PROFILE_HELIX); }
};

class boss_psx_dm_foe_reaper : public CreatureScript
{
public:
    boss_psx_dm_foe_reaper() : CreatureScript("boss_psx_dm_foe_reaper") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_boss_ai(creature, PROFILE_FOE_REAPER); }
};

class boss_psx_dm_mr_smite : public CreatureScript
{
public:
    boss_psx_dm_mr_smite() : CreatureScript("boss_psx_dm_mr_smite") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_boss_ai(creature, PROFILE_SMITE); }
};

class boss_psx_dm_ripsnarl : public CreatureScript
{
public:
    boss_psx_dm_ripsnarl() : CreatureScript("boss_psx_dm_ripsnarl") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_boss_ai(creature, PROFILE_RIPSNARL); }
};

class boss_psx_dm_cookie : public CreatureScript
{
public:
    boss_psx_dm_cookie() : CreatureScript("boss_psx_dm_cookie") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_boss_ai(creature, PROFILE_COOKIE); }
};

class boss_psx_dm_vanessa : public CreatureScript
{
public:
    boss_psx_dm_vanessa() : CreatureScript("boss_psx_dm_vanessa") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_boss_ai(creature, PROFILE_VANESSA); }
};

class npc_psx_dm_lookout : public CreatureScript
{
public:
    npc_psx_dm_lookout() : CreatureScript("npc_psx_dm_lookout") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_trash_ai(creature, 1); }
};

class npc_psx_dm_powder_runner : public CreatureScript
{
public:
    npc_psx_dm_powder_runner() : CreatureScript("npc_psx_dm_powder_runner") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_trash_ai(creature, 2); }
};

class npc_psx_dm_saboteur : public CreatureScript
{
public:
    npc_psx_dm_saboteur() : CreatureScript("npc_psx_dm_saboteur") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_trash_ai(creature, 2); }
};

class npc_psx_dm_caster : public CreatureScript
{
public:
    npc_psx_dm_caster() : CreatureScript("npc_psx_dm_caster") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_trash_ai(creature, 3); }
};

class npc_psx_dm_cannoneer : public CreatureScript
{
public:
    npc_psx_dm_cannoneer() : CreatureScript("npc_psx_dm_cannoneer") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_trash_ai(creature, 4); }
};

class npc_psx_dm_brawler : public CreatureScript
{
public:
    npc_psx_dm_brawler() : CreatureScript("npc_psx_dm_brawler") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_trash_ai(creature, 0); }
};

class npc_psx_dm_mine_rat : public CreatureScript
{
public:
    npc_psx_dm_mine_rat() : CreatureScript("npc_psx_dm_mine_rat") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_trash_ai(creature, 5); }
};

class npc_psx_dm_freezing_vapor : public CreatureScript
{
public:
    npc_psx_dm_freezing_vapor() : CreatureScript("npc_psx_dm_freezing_vapor") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_trash_ai(creature, 6); }
};

class npc_psx_dm_nightmare_shade : public CreatureScript
{
public:
    npc_psx_dm_nightmare_shade() : CreatureScript("npc_psx_dm_nightmare_shade") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_trash_ai(creature, 7); }
};

class npc_psx_dm_reaper_support : public CreatureScript
{
public:
    npc_psx_dm_reaper_support() : CreatureScript("npc_psx_dm_reaper_support") { }
    CreatureAI* GetAI(Creature* creature) const override { return new psx_dm_trash_ai(creature, 8); }
};

}

void AddSC_custom_deadmines_iron_tide()
{
    new boss_psx_dm_glubtok();
    new boss_psx_dm_helix_oaf();
    new boss_psx_dm_helix();
    new boss_psx_dm_foe_reaper();
    new boss_psx_dm_mr_smite();
    new boss_psx_dm_ripsnarl();
    new boss_psx_dm_cookie();
    new boss_psx_dm_vanessa();

    new npc_psx_dm_lookout();
    new npc_psx_dm_powder_runner();
    new npc_psx_dm_saboteur();
    new npc_psx_dm_caster();
    new npc_psx_dm_cannoneer();
    new npc_psx_dm_brawler();
    new npc_psx_dm_mine_rat();
    new npc_psx_dm_freezing_vapor();
    new npc_psx_dm_nightmare_shade();
    new npc_psx_dm_reaper_support();
}
