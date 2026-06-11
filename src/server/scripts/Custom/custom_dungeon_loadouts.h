#ifndef CUSTOM_DUNGEON_LOADOUTS_H
#define CUSTOM_DUNGEON_LOADOUTS_H

#include "Define.h"
#include "ObjectGuid.h"
#include <string>

class Player;

namespace PSXLoadouts
{
    constexpr uint32 RoleMaskTank = 0x1;
    constexpr uint32 RoleMaskHealer = 0x2;
    constexpr uint32 RoleMaskDamage = 0x4;

    struct LoadoutInfo
    {
        uint64 LoadoutId = 0;
        uint64 GearTemplateId = 0;
        uint64 SnapshotId = 0;
        ObjectGuid::LowType CharacterGuid = 0;
        uint32 AccountId = 0;
        uint8 ClassId = 0;
        std::string Role = "unknown";
        std::string SpecKey = "role_default";
        std::string Name;
        std::string GearTemplateName;
        std::string GearHash;
        std::string TalentHash;
        std::string GlyphHash;
        std::string SnapshotHash;
        bool IsDefault = false;
        bool GearReady = false;
    };

    std::string NormalizeRole(std::string role);
    char const* RoleDisplayName(std::string const& role);
    uint32 GetAllowedRoleMaskForClass(uint8 playerClass);
    uint32 GetRoleMask(std::string const& role);
    bool IsRoleAllowedForClass(uint8 playerClass, std::string const& role);
    bool IsRoleAllowedForClass(Player const* player, std::string const& role);
    std::string GetOnlyAllowedRoleForClass(uint8 playerClass);

    std::string CurrentGearJson(Player const* player);
    std::string CurrentGearHash(Player const* player);
    bool EnsureDefaultLoadout(Player* player, std::string const& requestedRole, char const* source, LoadoutInfo* out = nullptr);
    bool GetDefaultLoadout(Player* player, LoadoutInfo& out);
    bool ValidateDefaultLoadout(Player* player, std::string& error, LoadoutInfo* out = nullptr);
    bool SetDefaultLoadout(Player* player, uint64 loadoutId, std::string& error);
    bool ApplyDefaultLoadoutGear(Player* player, std::string& error, LoadoutInfo* out = nullptr);
    uint64 SnapshotDefaultLoadout(Player* player, uint64 runId, char const* source, LoadoutInfo* out = nullptr);
    void SendAddonLoadoutState(Player* player, std::string const& notice = "");
}

#endif
