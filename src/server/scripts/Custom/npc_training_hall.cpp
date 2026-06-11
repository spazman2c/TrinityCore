/*
 * Private Server X - first-run Training Hall.
 */

#include "Config.h"
#include "custom_dungeon_loadouts.h"
#include "DatabaseEnv.h"
#include "EventMap.h"
#include "GameTime.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "WorldSession.h"
#include <algorithm>
#include <array>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>

namespace
{
constexpr uint32 GossipTextId = 910010;
constexpr uint32 DefaultTrainingMap = 1;
constexpr float DefaultTrainingX = 2161.190430f;
constexpr float DefaultTrainingY = -5219.129395f;
constexpr float DefaultTrainingZ = 251.284897f;
constexpr float DefaultTrainingO = 2.302065f;
constexpr uint32 RfcMap = 389;
constexpr float RfcStagingX = 2.144678f;
constexpr float RfcStagingY = -16.337450f;
constexpr float RfcStagingZ = -18.181616f;
constexpr float RfcStagingO = 4.728135f;
constexpr uint32 SpellFireball = 133;
constexpr uint32 WoundedTraineeResetDelayMs = 20000;
constexpr uint32 KeyDummyFirstEntry = 43296;
constexpr uint32 KeyDummyLastEntry = 43305;
constexpr uint32 KeyDummyBaseHealth = 3000000;
constexpr uint32 KeyDummyCompleteResetDelayMs = 7000;
constexpr uint32 KeyDummyIdleResetDelayMs = 18000;

enum TrainingAction : uint32
{
    ActionOverview = GOSSIP_ACTION_INFO_DEF + 1,
    ActionRoleTank,
    ActionRoleHealer,
    ActionRoleDamage,
    ActionAutoGear,
    ActionTankCheck,
    ActionHealerCheck,
    ActionDpsCheck,
    ActionOpenQueue,
    ActionTeleportRfc,
    ActionClose
};

constexpr uint32 RoleMaskTank = 0x1;
constexpr uint32 RoleMaskHealer = 0x2;
constexpr uint32 RoleMaskDamage = 0x4;

std::map<std::string, bool> CharacterTableCache;

void OpenDungeonFinder(Player* player, std::string const& notice = "")
{
    if (player)
    {
        if (!notice.empty())
            player->GetSession()->SendNotification("%s", notice.c_str());
        player->GetSession()->SendNotification("Dungeon Finder commands are available with .match status, .match queue solo, .match accept, and .match leave.");
    }
}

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

char const* GetRoleName(std::string const& role)
{
    if (role == "tank")
        return "Tank";
    if (role == "healer")
        return "Healer";
    if (role == "damage")
        return "DPS";

    return "Unassigned";
}

std::string NormalizeRole(std::string role)
{
    std::transform(role.begin(), role.end(), role.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    if (role == "dps")
        return "damage";
    if (role == "tank" || role == "healer" || role == "damage")
        return role;

    return "";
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

void SaveCharacterRolePreference(Player* player, std::string const& role, char const* source)
{
    if (!player || role.empty() || !CharacterTableExists("dl_character_role_preferences"))
        return;

    std::string escapedRole = NormalizeRole(role);
    std::string escapedSource = source ? source : "training_hall";
    CharacterDatabase.EscapeString(escapedRole);
    CharacterDatabase.EscapeString(escapedSource);

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_character_role_preferences "
        "(character_guid, account_id, class, role, source, updated_at) "
        "VALUES ({}, {}, {}, '{}', '{}', NOW()) "
        "ON DUPLICATE KEY UPDATE account_id = VALUES(account_id), class = VALUES(class), role = VALUES(role), source = VALUES(source), updated_at = NOW()",
        player->GetGUID().GetCounter(), player->GetSession()->GetAccountId(), uint32(player->GetClass()), escapedRole, escapedSource);
}

std::string GetSavedCharacterRolePreference(Player* player)
{
    if (!player)
        return "";

    if (std::string onlyRole = GetOnlyAllowedRoleForClass(player->GetClass()); !onlyRole.empty())
    {
        SaveCharacterRolePreference(player, onlyRole, "class_default");
        return onlyRole;
    }

    if (!CharacterTableExists("dl_character_role_preferences"))
        return "";

    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT role FROM dl_character_role_preferences WHERE character_guid = {} LIMIT 1",
        player->GetGUID().GetCounter()))
    {
        std::string role = NormalizeRole(result->Fetch()[0].GetString());
        if (!role.empty() && IsRoleAllowedForClass(player, role))
            return role;
    }

    return "";
}

void Whisper(Player* player, char const* text)
{
    if (player)
        player->Whisper(text, LANG_UNIVERSAL, player);
}

void Whisper(Player* player, std::string const& text)
{
    if (player)
        player->Whisper(text.c_str(), LANG_UNIVERSAL, player);
}

std::string FormatMultiplier(float value)
{
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(3) << value;
    return stream.str();
}

std::string FormatNumber(uint64 value)
{
    std::string text = std::to_string(value);
    for (int32 index = int32(text.size()) - 3; index > 0; index -= 3)
        text.insert(size_t(index), ",");

    return text;
}

uint32 GetKeyDummyTier(uint32 entry)
{
    if (entry < KeyDummyFirstEntry || entry > KeyDummyLastEntry)
        return 0;

    return entry - KeyDummyFirstEntry + 1;
}

struct KeyDummyProfile
{
    uint32 Tier = 0;
    std::string DisplayName;
    float HealthMultiplier = 1.0f;
    float DamageMultiplier = 1.0f;
    uint32 ThreeStarSeconds = 0;
    uint32 TwoStarSeconds = 0;
    uint32 OneStarSeconds = 0;
};

KeyDummyProfile GetFallbackKeyDummyProfile(uint32 tier)
{
    static constexpr std::array<float, 10> healthMultipliers =
    {
        1.000f, 1.040f, 1.090f, 1.150f, 1.220f,
        1.300f, 1.390f, 1.490f, 1.600f, 1.720f
    };
    static constexpr std::array<float, 10> damageMultipliers =
    {
        1.000f, 1.035f, 1.075f, 1.120f, 1.170f,
        1.225f, 1.285f, 1.350f, 1.420f, 1.500f
    };

    KeyDummyProfile profile;
    profile.Tier = std::clamp<uint32>(tier, 1, 10);
    profile.DisplayName = "Ragefire Capstone " + std::to_string(profile.Tier);
    profile.HealthMultiplier = healthMultipliers[profile.Tier - 1];
    profile.DamageMultiplier = damageMultipliers[profile.Tier - 1];
    profile.ThreeStarSeconds = 1080;
    profile.TwoStarSeconds = 1440;
    profile.OneStarSeconds = 1800;
    return profile;
}

KeyDummyProfile LoadKeyDummyProfile(uint32 tier)
{
    KeyDummyProfile profile = GetFallbackKeyDummyProfile(tier);

    if (QueryResult result = WorldDatabase.PQuery(
        "SELECT c.display_name, c.health_multiplier, c.damage_multiplier, c.three_star_time_seconds, c.two_star_time_seconds, c.one_star_time_seconds "
        "FROM dl_capstones c "
        "JOIN dl_seasons s ON s.season_id = c.season_id AND s.status = 'active' "
        "JOIN dl_dungeons d ON d.season_id = c.season_id AND d.dungeon_id = c.dungeon_id AND d.enabled = 1 "
        "WHERE c.tier = {} AND c.enabled = 1 "
        "ORDER BY d.is_capstone ASC, d.league_id ASC, d.dungeon_id ASC "
        "LIMIT 1",
        tier))
    {
        Field* fields = result->Fetch();
        profile.DisplayName = fields[0].GetString();
        profile.HealthMultiplier = std::max(1.0f, float(fields[1].GetDouble()));
        profile.DamageMultiplier = std::max(1.0f, float(fields[2].GetDouble()));
        profile.ThreeStarSeconds = fields[3].GetUInt32();
        profile.TwoStarSeconds = fields[4].GetUInt32();
        profile.OneStarSeconds = fields[5].GetUInt32();
    }

    return profile;
}
}

class npc_training_hall_queue_steward : public CreatureScript
{
public:
    npc_training_hall_queue_steward() : CreatureScript("npc_training_hall_queue_steward") { }

    struct npc_training_hall_queue_stewardAI : public ScriptedAI
    {
        npc_training_hall_queue_stewardAI(Creature* creature) : ScriptedAI(creature) { }

        bool OnGossipHello(Player* player) override
        {
            ShowMenu(player);
            return true;
        }

        bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
        {
            uint32 const action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);
            switch (action)
            {
                case ActionOverview:
                    Whisper(player, "Start Here path: speak to the Advisor beside the guide, choose a role, try the role station, open Dungeon Finder, then clear Ragefire Chasm.");
                    ShowMenu(player);
                    return true;
                case ActionRoleTank:
                case ActionRoleHealer:
                case ActionRoleDamage:
                    return SelectRole(player, action);
                case ActionTankCheck:
                    CloseGossipMenuFor(player);
                    Whisper(player, "Tank check: attack the Shieldbearer Dummy and keep it facing away from the hall. In RFC, pull cleanly and control positioning.");
                    return true;
                case ActionHealerCheck:
                    CloseGossipMenuFor(player);
                    Whisper(player, "Healer check: target the Wounded Trainee and practice fast single-target recovery. In RFC, watch triage and movement first.");
                    return true;
                case ActionDpsCheck:
                    CloseGossipMenuFor(player);
                    Whisper(player, "DPS check: attack the Casting Dummy for interrupts, then use the Capstone Trial Dummies +1 to +10 to compare your damage against each RFC key level.");
                    return true;
                case ActionOpenQueue:
                    CloseGossipMenuFor(player);
                    OpenDungeonFinder(player, "Use .match queue solo when you are ready for Ragefire Chasm.");
                    return true;
                case ActionAutoGear:
                {
                    CloseGossipMenuFor(player);
                    std::string error;
                    PSXLoadouts::LoadoutInfo loadout;
                    if (PSXLoadouts::ApplyDefaultLoadoutGear(player, error, &loadout))
                    {
                        player->GetSession()->SendNotification("Auto gear applied: %s.", loadout.Name.c_str());
                        OpenDungeonFinder(player, "Auto gear applied. Use .match queue solo when you are ready.");
                    }
                    else
                        player->GetSession()->SendNotification("%s", error.c_str());
                    ShowMenu(player);
                    return true;
                }
                case ActionTeleportRfc:
                    CloseGossipMenuFor(player);
                    player->TeleportTo(RfcMap, RfcStagingX, RfcStagingY, RfcStagingZ, RfcStagingO);
                    return true;
                case ActionClose:
                default:
                    CloseGossipMenuFor(player);
                    return true;
            }
        }

    private:
        bool SelectRole(Player* player, uint32 action) const
        {
            std::string role = action == ActionRoleTank ? "tank" : (action == ActionRoleHealer ? "healer" : "damage");
            if (!IsRoleAllowedForClass(player, role))
            {
                player->GetSession()->SendNotification("That role is not available for your class.");
                ShowMenu(player);
                return true;
            }

            SaveCharacterRolePreference(player, role, "training_hall");
            PSXLoadouts::EnsureDefaultLoadout(player, role, "training_hall");
            player->GetSession()->SendNotification("Training role saved: %s.", GetRoleName(role));
            OpenDungeonFinder(player, std::string("Role saved: ") + GetRoleName(role) + ". The platform will remember this character's role.");
            ShowMenu(player);
            return true;
        }

        void ShowMenu(Player* player) const
        {
            ClearGossipMenuFor(player);

            std::string savedRole = GetSavedCharacterRolePreference(player);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, ("Queue role: " + std::string(GetRoleName(savedRole))).c_str(), GOSSIP_SENDER_MAIN, ActionOverview);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Start Here: Advisor explains the season and next steps", GOSSIP_SENDER_MAIN, ActionOverview);

            uint32 const mask = GetAllowedRoleMaskForClass(player->GetClass());
            if (mask & RoleMaskTank)
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Set role: Tank", GOSSIP_SENDER_MAIN, ActionRoleTank);
            if (mask & RoleMaskHealer)
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Set role: Healer", GOSSIP_SENDER_MAIN, ActionRoleHealer);
            if (mask & RoleMaskDamage)
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Set role: DPS", GOSSIP_SENDER_MAIN, ActionRoleDamage);

            AddGossipItemFor(player, GOSSIP_ICON_VENDOR, "Auto Gear + Save Default Loadout", GOSSIP_SENDER_MAIN, ActionAutoGear);
            AddGossipItemFor(player, GOSSIP_ICON_TAXI, "Show Dungeon Finder commands", GOSSIP_SENDER_MAIN, ActionOpenQueue);
            AddGossipItemFor(player, GOSSIP_ICON_TAXI, "Go to Ragefire Chasm", GOSSIP_SENDER_MAIN, ActionTeleportRfc);
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Goodbye.", GOSSIP_SENDER_MAIN, ActionClose);

            SendGossipMenuFor(player, GossipTextId, me->GetGUID());
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_training_hall_queue_stewardAI(creature);
    }
};

class npc_training_hall_dummy : public CreatureScript
{
public:
    npc_training_hall_dummy() : CreatureScript("npc_training_hall_dummy") { }

    struct npc_training_hall_dummyAI : public ScriptedAI
    {
        npc_training_hall_dummyAI(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            _events.Reset();
            me->SetReactState(REACT_PASSIVE);
        }

        void JustEngagedWith(Unit* attacker) override
        {
            if (Player* player = attacker ? attacker->ToPlayer() : nullptr)
                Whisper(player, "Good. Keep pressure on the dummy and practice clean control before your first RFC queue.");

            if (me->GetEntry() == 43293)
                _events.ScheduleEvent(1, 2500ms);
        }

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
        {
            if (damage >= me->GetHealth())
                damage = me->GetHealth() > 1 ? me->GetHealth() - 1 : 0;

            if (!_coached && attacker)
            {
                if (Player* player = attacker->ToPlayer())
                {
                    _coached = true;
                    if (me->GetEntry() == 43292)
                        Whisper(player, "Tank check started. Imagine the group behind you, keep the target still, and be ready to pick up adds.");
                    else if (me->GetEntry() == 43293)
                        Whisper(player, "DPS check started. Watch for casts and interrupt when the dummy begins Fireball.");
                }
            }
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);
            while (uint32 eventId = _events.ExecuteEvent())
            {
                if (eventId == 1)
                {
                    if (Unit* victim = me->GetVictim())
                        me->CastSpell(victim, SpellFireball, false);

                    _events.ScheduleEvent(1, 8000ms);
                }
            }

            if (me->GetEntry() != 43293)
                return;

            DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;
        bool _coached = false;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_training_hall_dummyAI(creature);
    }
};

class npc_training_hall_healer_patient : public CreatureScript
{
public:
    npc_training_hall_healer_patient() : CreatureScript("npc_training_hall_healer_patient") { }

    struct npc_training_hall_healer_patientAI : public ScriptedAI
    {
        npc_training_hall_healer_patientAI(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            _coached = false;
            _recoveryResetTimer = 0;
            SetWoundedHealth();
            me->SetReactState(REACT_PASSIVE);
        }

        bool OnGossipHello(Player* player) override
        {
            Whisper(player, "Healer check: bring me back to full health, then practice swapping targets quickly. Your RFC group will feel much better for it.");
            CloseGossipMenuFor(player);
            return true;
        }

        void HealReceived(Unit* healer, uint32& /*heal*/) override
        {
            if (!_coached && healer)
            {
                if (Player* player = healer->ToPlayer())
                {
                    _coached = true;
                    Whisper(player, "Good recovery. In dungeon runs, save people first, then help with damage when the pull is stable.");
                }
            }

            _recoveryResetTimer = WoundedTraineeResetDelayMs;
        }

        void UpdateAI(uint32 diff) override
        {
            if (!_recoveryResetTimer)
                return;

            if (_recoveryResetTimer > diff)
            {
                _recoveryResetTimer -= diff;
                return;
            }

            _recoveryResetTimer = 0;
            if (!me->IsAlive())
                return;

            uint32 const woundedHealth = GetWoundedHealth();
            if (me->GetHealth() > woundedHealth)
            {
                me->SetHealth(woundedHealth);
                _coached = false;
            }
        }

    private:
        uint32 GetWoundedHealth() const
        {
            return std::max<uint32>(1, me->GetMaxHealth() / 3);
        }

        void SetWoundedHealth()
        {
            me->SetHealth(GetWoundedHealth());
        }

        uint32 _recoveryResetTimer = 0;
        bool _coached = false;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_training_hall_healer_patientAI(creature);
    }
};

class npc_training_hall_key_dummy : public CreatureScript
{
public:
    npc_training_hall_key_dummy() : CreatureScript("npc_training_hall_key_dummy") { }

    struct npc_training_hall_key_dummyAI : public ScriptedAI
    {
        npc_training_hall_key_dummyAI(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            _profile = LoadKeyDummyProfile(GetKeyDummyTier(me->GetEntry()));
            _startedAt = 0;
            _damageTaken = 0;
            _completed = false;
            _milestone75 = false;
            _milestone50 = false;
            _milestone25 = false;
            _resetTimer = 0;

            uint32 const maxHealth = std::max<uint32>(KeyDummyBaseHealth, uint32(float(KeyDummyBaseHealth) * _profile.HealthMultiplier + 0.5f));
            me->SetMaxHealth(maxHealth);
            me->SetHealth(maxHealth);
            me->SetReactState(REACT_PASSIVE);
            me->SetObjectScale(0.82f + 0.045f * float(_profile.Tier));
        }

        void JustEngagedWith(Unit* attacker) override
        {
            StartAttempt(attacker);
        }

        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
        {
            StartAttempt(attacker);

            uint32 const health = me->GetHealth();
            uint32 actualDamage = damage;
            if (actualDamage >= health)
            {
                actualDamage = health > 1 ? health - 1 : 0;
                damage = actualDamage;
            }

            _damageTaken += actualDamage;

            Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            uint32 const remainingHealth = health > actualDamage ? health - actualDamage : 1;
            uint32 const remainingPct = me->GetMaxHealth() ? uint32((uint64(remainingHealth) * 100) / me->GetMaxHealth()) : 100;

            SendMilestone(player, remainingPct);

            if (remainingHealth <= 1 && !_completed)
            {
                _completed = true;
                _resetTimer = KeyDummyCompleteResetDelayMs;
                Whisper(player, BuildResultLine("complete"));
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (_resetTimer)
            {
                if (_resetTimer > diff)
                {
                    _resetTimer -= diff;
                    return;
                }

                ResetDummy();
                return;
            }

            if (!_completed && _startedAt && !me->IsInCombat() && me->GetHealth() < me->GetMaxHealth())
                _resetTimer = KeyDummyIdleResetDelayMs;
        }

    private:
        void StartAttempt(Unit* attacker)
        {
            if (_startedAt)
                return;

            _startedAt = GameTime::GetGameTime();

            if (Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr)
            {
                Whisper(player,
                    "Capstone +" + std::to_string(_profile.Tier) + " dummy started: " +
                    FormatNumber(me->GetMaxHealth()) + " health, HP x" + FormatMultiplier(_profile.HealthMultiplier) +
                    ", damage x" + FormatMultiplier(_profile.DamageMultiplier) +
                    ". Burn it down to compare your output against this key level.");
            }
        }

        uint32 GetElapsedSeconds() const
        {
            if (!_startedAt)
                return 1;

            uint32 const now = GameTime::GetGameTime();
            return std::max<uint32>(1, now > _startedAt ? now - _startedAt : 1);
        }

        uint64 GetDps() const
        {
            return _damageTaken / GetElapsedSeconds();
        }

        std::string BuildResultLine(char const* label) const
        {
            return "Capstone +" + std::to_string(_profile.Tier) + " dummy " + label + ": " +
                FormatNumber(_damageTaken) + " damage in " + std::to_string(GetElapsedSeconds()) +
                " sec, approx " + FormatNumber(GetDps()) + " DPS.";
        }

        void SendMilestone(Player* player, uint32 remainingPct)
        {
            if (!_milestone75 && remainingPct <= 75)
            {
                _milestone75 = true;
                Whisper(player, BuildResultLine("75% checkpoint"));
            }

            if (!_milestone50 && remainingPct <= 50)
            {
                _milestone50 = true;
                Whisper(player, BuildResultLine("50% checkpoint"));
            }

            if (!_milestone25 && remainingPct <= 25)
            {
                _milestone25 = true;
                Whisper(player, BuildResultLine("25% checkpoint"));
            }
        }

        void ResetDummy()
        {
            me->CombatStop(true);
            Reset();
        }

        KeyDummyProfile _profile;
        uint32 _startedAt = 0;
        uint32 _resetTimer = 0;
        uint64 _damageTaken = 0;
        bool _completed = false;
        bool _milestone75 = false;
        bool _milestone50 = false;
        bool _milestone25 = false;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_training_hall_key_dummyAI(creature);
    }
};

class training_hall_player : public PlayerScript
{
public:
    training_hall_player() : PlayerScript("training_hall_player") { }

    void OnLogin(Player* player, bool firstLogin) override
    {
        if (!player)
            return;

        GetSavedCharacterRolePreference(player);

        if (!firstLogin)
            return;

        player->GetSession()->SendNotification("Welcome to Private Server X. Start here: speak to the Advisor beside the Training Hall Guide, then save a role with the Queue Steward.");
        player->TeleportTo(
            sConfigMgr->GetIntDefault("PrivateServerX.TrainingHall.TeleportMap", DefaultTrainingMap),
            sConfigMgr->GetFloatDefault("PrivateServerX.TrainingHall.TeleportX", DefaultTrainingX),
            sConfigMgr->GetFloatDefault("PrivateServerX.TrainingHall.TeleportY", DefaultTrainingY),
            sConfigMgr->GetFloatDefault("PrivateServerX.TrainingHall.TeleportZ", DefaultTrainingZ),
            sConfigMgr->GetFloatDefault("PrivateServerX.TrainingHall.TeleportO", DefaultTrainingO));
    }
};

void AddSC_npc_training_hall()
{
    new npc_training_hall_queue_steward();
    new npc_training_hall_dummy();
    new npc_training_hall_healer_patient();
    new npc_training_hall_key_dummy();
    new training_hall_player();
}
