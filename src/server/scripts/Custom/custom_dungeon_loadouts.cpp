#include "custom_dungeon_loadouts.h"
#include "Bag.h"
#include "Chat.h"
#include "ChatPackets.h"
#include "DatabaseEnv.h"
#include "Item.h"
#include "Player.h"
#include "RBAC.h"
#include "ScriptMgr.h"
#include "WorldSession.h"
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <vector>

using namespace Trinity::ChatCommands;

void PSXWarmClientQueries(Player* player);

namespace
{
constexpr char const* MatchmakingPrefix = "NSM";

struct TemplateItem
{
    uint8 Slot = 0;
    uint32 ItemEntry = 0;
};

std::string Escape(std::string value)
{
    CharacterDatabase.EscapeString(value);
    return value;
}

bool CharacterTableExists(std::string const& tableName)
{
    std::string escaped = tableName;
    CharacterDatabase.EscapeString(escaped);
    return CharacterDatabase.PQuery("SHOW TABLES LIKE '{}'", escaped) != nullptr;
}

std::string HashString(std::string const& value)
{
    uint64 hash = 1469598103934665603ULL;
    for (unsigned char c : value)
    {
        hash ^= uint64(c);
        hash *= 1099511628211ULL;
    }

    std::ostringstream stream;
    stream << std::hex << std::setw(16) << std::setfill('0') << hash;
    return stream.str();
}

std::string RoleDefaultName(std::string const& role)
{
    if (role == "tank")
        return "Tank Default";
    if (role == "healer")
        return "Healer Default";
    return "DPS Default";
}

uint64 FindGearTemplate(uint8 playerClass, std::string const& role, std::string* specKey = nullptr, std::string* name = nullptr)
{
    if (!CharacterTableExists("dl_gear_templates"))
        return 0;

    std::string escapedRole = Escape(role);
    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT gear_template_id, spec_key, name FROM dl_gear_templates "
        "WHERE enabled = 1 AND season_id = 1 AND league_id = 1 AND class_id = {} AND role = '{}' "
        "ORDER BY gear_template_id ASC LIMIT 1",
        uint32(playerClass), escapedRole))
    {
        Field* fields = result->Fetch();
        if (specKey)
            *specKey = fields[1].GetString();
        if (name)
            *name = fields[2].GetString();
        return fields[0].GetUInt64();
    }

    return 0;
}

std::vector<TemplateItem> LoadTemplateItems(uint64 templateId)
{
    std::vector<TemplateItem> items;
    if (!templateId || !CharacterTableExists("dl_gear_template_items"))
        return items;

    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT equipment_slot, item_entry FROM dl_gear_template_items WHERE gear_template_id = {} ORDER BY equipment_slot ASC",
        templateId))
    {
        do
        {
            Field* fields = result->Fetch();
            TemplateItem item;
            item.Slot = fields[0].GetUInt8();
            item.ItemEntry = fields[1].GetUInt32();
            if (item.Slot < EQUIPMENT_SLOT_END && item.ItemEntry)
                items.push_back(item);
        } while (result->NextRow());
    }

    return items;
}

uint64 InsertApplyAudit(Player* player, PSXLoadouts::LoadoutInfo const& loadout, char const* result, std::string const& reason)
{
    if (!player || !CharacterTableExists("dl_loadout_apply_audit"))
        return 0;

    std::string escapedReason = Escape(reason);
    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_loadout_apply_audit "
        "(account_id, character_guid, loadout_id, gear_template_id, result, reason, map_id, instance_id) "
        "VALUES ({}, {}, {}, {}, '{}', {}, {}, {})",
        player->GetSession()->GetAccountId(), player->GetGUID().GetCounter(), loadout.LoadoutId,
        loadout.GearTemplateId, result ? result : "failed", escapedReason.empty() ? "NULL" : ("'" + escapedReason + "'"),
        player->GetMapId(), player->GetInstanceId());

    if (QueryResult id = CharacterDatabase.Query("SELECT LAST_INSERT_ID()"))
        return id->Fetch()[0].GetUInt64();

    return 0;
}

uint32 CountFreeBagSlots(Player* player)
{
    if (!player)
        return 0;

    uint32 freeSlots = 0;
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        if (!player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            ++freeSlots;

    for (uint8 bagSlot = INVENTORY_SLOT_BAG_START; bagSlot < INVENTORY_SLOT_BAG_END; ++bagSlot)
    {
        Bag const* bag = player->GetBagByPos(bagSlot);
        if (!bag)
            continue;

        for (uint32 slot = 0; slot < bag->GetBagSize(); ++slot)
            if (!bag->GetItemByPos(slot))
                ++freeSlots;
    }

    return freeSlots;
}

void InsertApplyAuditItem(uint64 applyId, uint8 slot, uint32 newItem, uint64 oldGuid, uint32 oldEntry, char const* result, std::string const& reason)
{
    if (!applyId || !CharacterTableExists("dl_loadout_apply_audit_items"))
        return;

    std::string escapedReason = Escape(reason);
    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_loadout_apply_audit_items "
        "(apply_id, equipment_slot, new_item_entry, old_item_guid, old_item_entry, result, reason) "
        "VALUES ({}, {}, {}, {}, {}, '{}', {}) "
        "ON DUPLICATE KEY UPDATE new_item_entry = VALUES(new_item_entry), old_item_guid = VALUES(old_item_guid), "
        "old_item_entry = VALUES(old_item_entry), result = VALUES(result), reason = VALUES(reason)",
        applyId, uint32(slot), newItem, oldGuid, oldEntry, result ? result : "failed",
        escapedReason.empty() ? "NULL" : ("'" + escapedReason + "'"));
}

void UpdateApplyAuditResult(uint64 applyId, char const* result, std::string const& reason)
{
    if (!applyId || !CharacterTableExists("dl_loadout_apply_audit"))
        return;

    std::string escapedReason = Escape(reason);
    CharacterDatabase.DirectPExecute(
        "UPDATE dl_loadout_apply_audit SET result = '{}', reason = {} WHERE apply_id = {}",
        result ? result : "failed", escapedReason.empty() ? "NULL" : ("'" + escapedReason + "'"), applyId);
}

std::string StripPrefix(std::string const& msg)
{
    std::string const tabPrefix = std::string(MatchmakingPrefix) + '\t';
    if (msg.rfind(tabPrefix, 0) == 0)
        return msg.substr(tabPrefix.size());

    std::string const plainPrefix = std::string(MatchmakingPrefix) + " ";
    if (msg.rfind(plainPrefix, 0) == 0)
        return msg.substr(plainPrefix.size());

    return msg;
}

bool IsLoadoutAddonCommand(std::string const& command)
{
    return command == "LOADOUT_REQ" ||
        command == "LOADOUT_AUTO_GEAR" ||
        command.rfind("LOADOUT_SET|", 0) == 0 ||
        command.rfind("LOADOUT_DEFAULT|", 0) == 0;
}
}

namespace PSXLoadouts
{
std::string NormalizeRole(std::string role)
{
    role.erase(role.begin(), std::find_if(role.begin(), role.end(), [](unsigned char c) { return !std::isspace(c); }));
    role.erase(std::find_if(role.rbegin(), role.rend(), [](unsigned char c) { return !std::isspace(c); }).base(), role.end());
    std::transform(role.begin(), role.end(), role.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    if (role == "dps")
        return "damage";
    if (role == "tank" || role == "healer" || role == "damage")
        return role;
    return "";
}

char const* RoleDisplayName(std::string const& role)
{
    if (role == "tank")
        return "Tank";
    if (role == "healer")
        return "Healer";
    if (role == "damage")
        return "DPS";
    return "Unassigned";
}

uint32 GetAllowedRoleMaskForClass(uint8 playerClass)
{
    switch (playerClass)
    {
        case CLASS_WARRIOR:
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

bool IsRoleAllowedForClass(uint8 playerClass, std::string const& role)
{
    return (GetAllowedRoleMaskForClass(playerClass) & GetRoleMask(role)) != 0;
}

bool IsRoleAllowedForClass(Player const* player, std::string const& role)
{
    return player && IsRoleAllowedForClass(player->GetClass(), role);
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

std::string CurrentGearJson(Player const* player)
{
    if (!player)
        return "{}";

    std::ostringstream stream;
    stream << "{";
    bool first = true;
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
    {
        if (!first)
            stream << ",";
        first = false;
        Item const* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        stream << "\"" << uint32(slot) << "\":" << (item ? item->GetEntry() : 0);
    }
    stream << "}";
    return stream.str();
}

std::string CurrentGearHash(Player const* player)
{
    return HashString(CurrentGearJson(player));
}

bool GetDefaultLoadout(Player* player, LoadoutInfo& out)
{
    if (!player || !CharacterTableExists("dl_loadouts"))
        return false;

    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT l.loadout_id, l.account_id, l.character_guid, l.class_id, l.role, l.spec_key, l.name, "
        "COALESCE(l.gear_template_id, 0), COALESCE(gt.name, ''), l.is_default "
        "FROM dl_loadouts l LEFT JOIN dl_gear_templates gt ON gt.gear_template_id = l.gear_template_id "
        "WHERE l.character_guid = {} AND l.default_slot = 1 ORDER BY l.updated_at DESC LIMIT 1",
        player->GetGUID().GetCounter()))
    {
        Field* fields = result->Fetch();
        out.LoadoutId = fields[0].GetUInt64();
        out.AccountId = fields[1].GetUInt32();
        out.CharacterGuid = fields[2].GetUInt32();
        out.ClassId = fields[3].GetUInt8();
        out.Role = fields[4].GetString();
        out.SpecKey = fields[5].GetString();
        out.Name = fields[6].GetString();
        out.GearTemplateId = fields[7].GetUInt64();
        out.GearTemplateName = fields[8].GetString();
        out.IsDefault = fields[9].GetBool();
        out.GearHash = CurrentGearHash(player);
        out.TalentHash = "pending";
        out.GlyphHash = "pending";
        out.SnapshotHash = HashString(out.Role + "|" + out.SpecKey + "|" + out.GearHash + "|" + out.TalentHash + "|" + out.GlyphHash);
        out.GearReady = out.GearTemplateId != 0;
        return true;
    }

    return false;
}

bool EnsureDefaultLoadout(Player* player, std::string const& requestedRole, char const* source, LoadoutInfo* out)
{
    if (!player || !CharacterTableExists("dl_loadouts"))
        return false;

    LoadoutInfo existing;
    std::string role = NormalizeRole(requestedRole);
    if (GetDefaultLoadout(player, existing))
    {
        if (!role.empty() && role != existing.Role)
        {
            if (!IsRoleAllowedForClass(player, role))
                return false;

            std::string specKey = "role_default";
            std::string templateName;
            uint64 const templateId = FindGearTemplate(player->GetClass(), role, &specKey, &templateName);
            std::string escapedRole = Escape(role);
            std::string escapedSpec = Escape(specKey);
            std::string escapedName = Escape(RoleDefaultName(role));
            std::string escapedSource = Escape(source ? source : "role_change");

            CharacterDatabase.DirectPExecute(
                "UPDATE dl_loadouts SET role = '{}', spec_key = '{}', name = '{}', gear_template_id = {}, source = '{}', "
                "gear_hash = NULL, talent_hash = NULL, glyph_hash = NULL, snapshot_hash = NULL, updated_at = NOW() "
                "WHERE loadout_id = {}",
                escapedRole, escapedSpec, escapedName, templateId ? std::to_string(templateId) : "NULL",
                escapedSource, existing.LoadoutId);

            CharacterDatabase.DirectPExecute(
                "INSERT INTO dl_character_role_preferences (character_guid, account_id, class, role, source, updated_at) "
                "VALUES ({}, {}, {}, '{}', '{}', NOW()) "
                "ON DUPLICATE KEY UPDATE account_id = VALUES(account_id), class = VALUES(class), role = VALUES(role), source = VALUES(source), updated_at = NOW()",
                player->GetGUID().GetCounter(), player->GetSession()->GetAccountId(), uint32(player->GetClass()), escapedRole, escapedSource);

            return GetDefaultLoadout(player, out ? *out : existing);
        }

        if (out)
            *out = existing;
        return true;
    }

    if (role.empty())
        role = GetOnlyAllowedRoleForClass(player->GetClass());
    if (role.empty() || !IsRoleAllowedForClass(player, role))
        return false;

    std::string specKey = "role_default";
    std::string templateName;
    uint64 const templateId = FindGearTemplate(player->GetClass(), role, &specKey, &templateName);
    std::string loadoutName = RoleDefaultName(role);
    std::string escapedRole = Escape(role);
    std::string escapedSpec = Escape(specKey);
    std::string escapedName = Escape(loadoutName);
    std::string escapedSource = Escape(source ? source : "default");

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_loadouts "
        "(account_id, character_guid, class_id, role, spec_key, name, is_default, default_slot, gear_template_id, source) "
        "VALUES ({}, {}, {}, '{}', '{}', '{}', 1, 1, {}, '{}') "
        "ON DUPLICATE KEY UPDATE role = VALUES(role), spec_key = VALUES(spec_key), gear_template_id = VALUES(gear_template_id), "
        "is_default = 1, default_slot = 1, source = VALUES(source), updated_at = NOW()",
        player->GetSession()->GetAccountId(), player->GetGUID().GetCounter(), uint32(player->GetClass()),
        escapedRole, escapedSpec, escapedName, templateId ? std::to_string(templateId) : "NULL", escapedSource);

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_character_role_preferences (character_guid, account_id, class, role, source, updated_at) "
        "VALUES ({}, {}, {}, '{}', '{}', NOW()) "
        "ON DUPLICATE KEY UPDATE account_id = VALUES(account_id), class = VALUES(class), role = VALUES(role), source = VALUES(source), updated_at = NOW()",
        player->GetGUID().GetCounter(), player->GetSession()->GetAccountId(), uint32(player->GetClass()), escapedRole, escapedSource);

    if (out)
        return GetDefaultLoadout(player, *out);

    return true;
}

bool ValidateDefaultLoadout(Player* player, std::string& error, LoadoutInfo* out)
{
    if (!player)
    {
        error = "Player is unavailable.";
        return false;
    }

    LoadoutInfo loadout;
    if (!GetDefaultLoadout(player, loadout) && !EnsureDefaultLoadout(player, "", "validate", &loadout))
    {
        error = "Choose or create a dungeon loadout before queueing.";
        return false;
    }

    if (!IsRoleAllowedForClass(player, loadout.Role))
    {
        error = "Your default loadout role is not available for your class.";
        return false;
    }

    if (!loadout.GearTemplateId)
    {
        error = "Your default loadout does not have an auto-gear template yet.";
        return false;
    }

    if (out)
        *out = loadout;

    PSXWarmClientQueries(player);

    return true;
}

bool SetDefaultLoadout(Player* player, uint64 loadoutId, std::string& error)
{
    if (!player || !loadoutId)
    {
        error = "Invalid loadout.";
        return false;
    }

    if (!CharacterTableExists("dl_loadouts"))
    {
        error = "Loadout tables are not installed.";
        return false;
    }

    if (!CharacterDatabase.PQuery(
        "SELECT 1 FROM dl_loadouts WHERE loadout_id = {} AND character_guid = {} AND account_id = {} LIMIT 1",
        loadoutId, player->GetGUID().GetCounter(), player->GetSession()->GetAccountId()))
    {
        error = "That loadout does not belong to this character.";
        return false;
    }

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    trans->PAppend("UPDATE dl_loadouts SET is_default = 0, default_slot = NULL WHERE character_guid = {}",
        player->GetGUID().GetCounter());
    trans->PAppend("UPDATE dl_loadouts SET is_default = 1, default_slot = 1, updated_at = NOW() WHERE loadout_id = {}",
        loadoutId);
    CharacterDatabase.DirectCommitTransaction(trans);
    return true;
}

bool ApplyDefaultLoadoutGear(Player* player, std::string& error, LoadoutInfo* out)
{
    LoadoutInfo loadout;
    if (!ValidateDefaultLoadout(player, error, &loadout))
    {
        if (player)
            InsertApplyAudit(player, loadout, "failed", error);
        return false;
    }

    if (!player->IsAlive())
    {
        error = "You must be alive to auto gear.";
        InsertApplyAudit(player, loadout, "failed", error);
        return false;
    }

    if (player->IsInCombat())
    {
        error = "Leave combat before using auto gear.";
        InsertApplyAudit(player, loadout, "failed", error);
        return false;
    }

    std::vector<TemplateItem> items = LoadTemplateItems(loadout.GearTemplateId);
    if (items.empty())
    {
        error = "This loadout does not have gear items configured yet.";
        InsertApplyAudit(player, loadout, "failed", error);
        return false;
    }

    uint32 equippedItemsToMove = 0;
    for (TemplateItem const& item : items)
    {
        uint16 equipDest = 0;
        InventoryResult equipResult = player->CanEquipNewItem(item.Slot, equipDest, item.ItemEntry, true);
        if (equipResult != EQUIP_ERR_OK)
        {
            error = "A template item cannot be equipped in the requested slot.";
            InsertApplyAudit(player, loadout, "failed", error);
            return false;
        }

        if (Item* oldItem = player->GetItemByPos(INVENTORY_SLOT_BAG_0, item.Slot))
        {
            ++equippedItemsToMove;
            ItemPosCountVec storeDest;
            InventoryResult storeResult = player->CanStoreItem(NULL_BAG, NULL_SLOT, storeDest, oldItem, false);
            if (storeResult != EQUIP_ERR_OK || storeDest.empty())
            {
                error = "Your bags need room before auto gear can move existing equipment.";
                InsertApplyAudit(player, loadout, "failed", error);
                return false;
            }
        }
    }

    if (CountFreeBagSlots(player) < equippedItemsToMove)
    {
        error = "Your bags need one free slot for each equipped item auto gear replaces.";
        InsertApplyAudit(player, loadout, "failed", error);
        return false;
    }

    uint64 const applyId = InsertApplyAudit(player, loadout, "success", "auto_gear");
    bool applySucceeded = true;
    for (TemplateItem const& item : items)
    {
        Item* oldItem = player->GetItemByPos(INVENTORY_SLOT_BAG_0, item.Slot);
        uint32 oldEntry = oldItem ? oldItem->GetEntry() : 0;
        uint64 oldGuid = oldItem ? oldItem->GetGUID().GetCounter() : 0;
        if (oldItem)
        {
            ItemPosCountVec storeDest;
            if (player->CanStoreItem(NULL_BAG, NULL_SLOT, storeDest, oldItem, false) != EQUIP_ERR_OK || storeDest.empty())
            {
                InsertApplyAuditItem(applyId, item.Slot, item.ItemEntry, oldGuid, oldEntry, "failed", "store_failed_after_preflight");
                applySucceeded = false;
                break;
            }

            player->RemoveItem(INVENTORY_SLOT_BAG_0, item.Slot, true);
            player->StoreItem(storeDest, oldItem, true);
        }

        uint16 equipDest = 0;
        if (player->CanEquipNewItem(item.Slot, equipDest, item.ItemEntry, false) != EQUIP_ERR_OK || !player->EquipNewItem(equipDest, item.ItemEntry, true))
        {
            InsertApplyAuditItem(applyId, item.Slot, item.ItemEntry, oldGuid, oldEntry, "failed", "equip_failed_after_preflight");
            applySucceeded = false;
            break;
        }

        InsertApplyAuditItem(applyId, item.Slot, item.ItemEntry, oldGuid, oldEntry, "equipped", "ok");
    }

    if (!applySucceeded)
    {
        error = "Auto gear could not finish after preflight. Check your equipment and bags before trying again.";
        UpdateApplyAuditResult(applyId, "failed", error);
        return false;
    }

    loadout.GearHash = CurrentGearHash(player);
    loadout.SnapshotHash = HashString(loadout.Role + "|" + loadout.SpecKey + "|" + loadout.GearHash + "|pending|pending");
    CharacterDatabase.DirectPExecute(
        "UPDATE dl_loadouts SET gear_hash = '{}', talent_hash = 'pending', glyph_hash = 'pending', snapshot_hash = '{}', updated_at = NOW() WHERE loadout_id = {}",
        loadout.GearHash, loadout.SnapshotHash, loadout.LoadoutId);

    if (out)
        *out = loadout;

    PSXWarmClientQueries(player);

    return true;
}

uint64 SnapshotDefaultLoadout(Player* player, uint64 runId, char const* source, LoadoutInfo* out)
{
    if (!player || !CharacterTableExists("dl_loadout_snapshots"))
        return 0;

    LoadoutInfo loadout;
    if (!GetDefaultLoadout(player, loadout) && !EnsureDefaultLoadout(player, "", source ? source : "snapshot", &loadout))
        return 0;

    loadout.GearHash = CurrentGearHash(player);
    loadout.TalentHash = "pending";
    loadout.GlyphHash = "pending";
    loadout.SnapshotHash = HashString(loadout.Role + "|" + loadout.SpecKey + "|" + loadout.GearHash + "|" + loadout.TalentHash + "|" + loadout.GlyphHash);
    std::string gearJson = Escape(CurrentGearJson(player));
    std::string escapedRole = Escape(loadout.Role);
    std::string escapedSpec = Escape(loadout.SpecKey);
    std::string escapedSource = Escape(source ? source : "run_start");

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_loadout_snapshots "
        "(loadout_id, account_id, character_guid, class_id, role, spec_key, gear_template_id, gear_json, talent_json, glyph_json, "
        "gear_hash, talent_hash, glyph_hash, snapshot_hash, source) "
        "VALUES ({}, {}, {}, {}, '{}', '{}', {}, '{}', '[]', '[]', '{}', '{}', '{}', '{}', '{}')",
        loadout.LoadoutId ? std::to_string(loadout.LoadoutId) : "NULL", player->GetSession()->GetAccountId(),
        player->GetGUID().GetCounter(), uint32(player->GetClass()), escapedRole, escapedSpec,
        loadout.GearTemplateId ? std::to_string(loadout.GearTemplateId) : "NULL", gearJson, loadout.GearHash,
        loadout.TalentHash, loadout.GlyphHash, loadout.SnapshotHash, escapedSource);

    uint64 snapshotId = 0;
    if (QueryResult id = CharacterDatabase.Query("SELECT LAST_INSERT_ID()"))
        snapshotId = id->Fetch()[0].GetUInt64();

    loadout.SnapshotId = snapshotId;

    if (runId && CharacterTableExists("dl_run_member_loadouts"))
    {
        CharacterDatabase.DirectPExecute(
            "INSERT INTO dl_run_member_loadouts "
            "(run_id, character_guid, account_id, loadout_id, snapshot_id, role, spec_key, gear_hash, talent_hash, glyph_hash, snapshot_hash, locked_at) "
            "VALUES ({}, {}, {}, {}, {}, '{}', '{}', '{}', '{}', '{}', '{}', NOW()) "
            "ON DUPLICATE KEY UPDATE loadout_id = VALUES(loadout_id), snapshot_id = VALUES(snapshot_id), role = VALUES(role), "
            "spec_key = VALUES(spec_key), gear_hash = VALUES(gear_hash), talent_hash = VALUES(talent_hash), glyph_hash = VALUES(glyph_hash), "
            "snapshot_hash = VALUES(snapshot_hash), locked_at = VALUES(locked_at)",
            runId, player->GetGUID().GetCounter(), player->GetSession()->GetAccountId(),
            loadout.LoadoutId ? std::to_string(loadout.LoadoutId) : "NULL", snapshotId ? std::to_string(snapshotId) : "NULL",
            escapedRole, escapedSpec, loadout.GearHash, loadout.TalentHash, loadout.GlyphHash, loadout.SnapshotHash);
    }

    if (out)
        *out = loadout;

    return snapshotId;
}

void SendAddonLoadoutState(Player* player, std::string const& notice)
{
    if (!player)
        return;

    LoadoutInfo loadout;
    EnsureDefaultLoadout(player, "", "addon_state", &loadout);
    std::ostringstream payload;
    payload << "LOADOUT_STATE|"
        << loadout.LoadoutId << '|'
        << loadout.Name << '|'
        << loadout.Role << '|'
        << loadout.SpecKey << '|'
        << (loadout.GearTemplateId ? 1 : 0) << '|'
        << 0 << '|'
        << (notice.empty() ? loadout.GearTemplateName : notice);

    WorldPackets::Chat::Chat packet;
    packet.Initialize(CHAT_MSG_WHISPER, LANG_ADDON, player, player, payload.str(), 0, "", DEFAULT_LOCALE, MatchmakingPrefix);
    player->SendDirectMessage(packet.Write());
}
}

class custom_dungeon_loadouts_player : public PlayerScript
{
public:
    custom_dungeon_loadouts_player() : PlayerScript("custom_dungeon_loadouts_player") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (!player)
            return;

        PSXLoadouts::EnsureDefaultLoadout(player, "", "login");
        PSXWarmClientQueries(player);
    }

    void OnChat(Player* player, uint32 type, uint32 lang, std::string& msg, Player* /*receiver*/) override
    {
        if (type != CHAT_MSG_WHISPER || lang != LANG_ADDON || !player)
            return;

        // Gameplay loadout control is server-owned now; use .loadout auto/status.
        return;

        std::string command = StripPrefix(msg);
        if (!IsLoadoutAddonCommand(command))
            return;

        if (command == "LOADOUT_REQ")
        {
            PSXLoadouts::SendAddonLoadoutState(player);
            return;
        }

        if (command == "LOADOUT_AUTO_GEAR")
        {
            std::string error;
            PSXLoadouts::LoadoutInfo loadout;
            if (PSXLoadouts::ApplyDefaultLoadoutGear(player, error, &loadout))
            {
                player->GetSession()->SendNotification("Auto gear applied: %s.", loadout.Name.c_str());
                PSXLoadouts::SendAddonLoadoutState(player, "Auto gear applied");
            }
            else
            {
                player->GetSession()->SendNotification("%s", error.c_str());
                PSXLoadouts::SendAddonLoadoutState(player, error);
            }
            return;
        }

        if (command.rfind("LOADOUT_DEFAULT|", 0) == 0 || command.rfind("LOADOUT_SET|", 0) == 0)
        {
            uint64 loadoutId = 0;
            try
            {
                loadoutId = std::stoull(command.substr(command.find('|') + 1));
            }
            catch (...) { }

            std::string error;
            if (!PSXLoadouts::SetDefaultLoadout(player, loadoutId, error))
                player->GetSession()->SendNotification("%s", error.c_str());
            PSXLoadouts::SendAddonLoadoutState(player, error);
        }
    }
};

class custom_dungeon_loadouts_commandscript : public CommandScript
{
public:
    custom_dungeon_loadouts_commandscript() : CommandScript("custom_dungeon_loadouts_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable loadoutCommandTable =
        {
            { "auto", HandleLoadoutAutoCommand, rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No },
            { "status", HandleLoadoutStatusCommand, rbac::RBAC_PERM_COMMAND_DUNGEON, Console::No }
        };

        static ChatCommandTable commandTable =
        {
            { "loadout", loadoutCommandTable }
        };

        return commandTable;
    }

    static bool HandleLoadoutAutoCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        std::string error;
        PSXLoadouts::LoadoutInfo loadout;
        if (!PSXLoadouts::ApplyDefaultLoadoutGear(player, error, &loadout))
            handler->SendSysMessage(error.c_str());
        else
            handler->PSendSysMessage("Auto gear applied: %s (%s).", loadout.Name.c_str(), PSXLoadouts::RoleDisplayName(loadout.Role));

        return true;
    }

    static bool HandleLoadoutStatusCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        PSXLoadouts::LoadoutInfo loadout;
        if (!PSXLoadouts::EnsureDefaultLoadout(player, "", "status", &loadout))
        {
            handler->SendSysMessage("No loadout is available for this character.");
            return true;
        }

        handler->PSendSysMessage("Default loadout: %s | Role: %s | Spec: %s | Gear: %s",
            loadout.Name.c_str(), PSXLoadouts::RoleDisplayName(loadout.Role), loadout.SpecKey.c_str(),
            loadout.GearTemplateName.empty() ? "not configured" : loadout.GearTemplateName.c_str());
        return true;
    }
};

void AddSC_custom_dungeon_loadouts()
{
    new custom_dungeon_loadouts_player();
    new custom_dungeon_loadouts_commandscript();
}
