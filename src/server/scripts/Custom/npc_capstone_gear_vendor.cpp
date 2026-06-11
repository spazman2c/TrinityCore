/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "ScriptMgr.h"
#include "ChatPackets.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Item.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "WorldSession.h"
#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

namespace
{
constexpr uint32 GossipTextId = 68;
constexpr uint32 ActionGearBase = GOSSIP_ACTION_INFO_DEF + 300;
constexpr uint32 ActionClose = GOSSIP_ACTION_INFO_DEF + 2;
constexpr uint32 ItemCinderSigil = 13652;
constexpr uint32 ItemArmorFoundingToken = 913301;
constexpr uint32 DungeonRagefireChasm = 1001;
constexpr char const* CinderCurrencyKey = "cinder_sigil";
constexpr char const* RewardShopPrefix = "NSR";

enum class GearCategory
{
    Gear,
    Weapons,
    Offpieces
};

struct GearShopEntry
{
    uint32 ItemEntry = 0;
    uint32 PreviousItemEntry = 0;
    uint8 ClassId = 0;
    uint8 GearRank = 0;
    uint8 KeyTier = 0;
    uint8 InventoryType = 0;
    std::string Name;
    GearCategory Category = GearCategory::Gear;
    uint32 CinderCost = 0;
};

uint32 GetActiveSeasonId()
{
    if (QueryResult result = WorldDatabase.Query("SELECT season_id FROM dl_seasons WHERE status = 'active' ORDER BY season_id DESC LIMIT 1"))
        return result->Fetch()[0].GetUInt32();

    return 1;
}

std::string Escape(std::string value)
{
    CharacterDatabase.EscapeString(value);
    return value;
}

std::string EscapeAddonField(std::string value)
{
    for (char& character : value)
        if (character == '|' || character == '\t' || character == '\n' || character == '\r')
            character = ' ';

    return value;
}

void SendRewardShopMessage(Player* player, std::string const& payload)
{
    if (!player)
        return;

    WorldPackets::Chat::Chat packet;
    packet.Initialize(CHAT_MSG_WHISPER, LANG_ADDON, player, player, payload, 0, "", DEFAULT_LOCALE, RewardShopPrefix);
    player->SendDirectMessage(packet.Write());
}

int64 GetAccountCurrencyBalance(uint32 accountId, uint32 seasonId, std::string const& currencyKey)
{
    std::string escapedKey = Escape(currencyKey);
    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT balance FROM dl_account_currency WHERE account_id = {} AND season_id = {} AND currency_key = '{}'",
        accountId, seasonId, escapedKey))
        return result->Fetch()[0].GetInt64();

    return 0;
}

int64 AddAccountCinderBalance(Player* player, uint32 seasonId, uint32 amount, char const* reason)
{
    if (!player || amount == 0)
        return player ? GetAccountCurrencyBalance(player->GetSession()->GetAccountId(), seasonId, CinderCurrencyKey) : 0;

    uint32 const accountId = player->GetSession()->GetAccountId();
    uint32 const characterGuid = player->GetGUID().GetCounter();
    std::string escapedReason = Escape(reason ? reason : "Converted physical Cinder Sigils into account balance");

    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_account_currency "
        "(account_id, season_id, currency_key, balance, total_earned, total_spent) "
        "VALUES ({}, {}, '{}', {}, {}, 0) "
        "ON DUPLICATE KEY UPDATE balance = balance + VALUES(balance), total_earned = total_earned + VALUES(total_earned)",
        accountId, seasonId, CinderCurrencyKey, amount, amount);

    int64 const balanceAfter = GetAccountCurrencyBalance(accountId, seasonId, CinderCurrencyKey);
    CharacterDatabase.DirectPExecute(
        "INSERT INTO dl_account_currency_ledger "
        "(account_id, character_guid, season_id, currency_key, delta_amount, balance_after, source_type, source_id, reason) "
        "VALUES ({}, {}, {}, '{}', {}, {}, 'script', NULL, '{}')",
        accountId, characterGuid, seasonId, CinderCurrencyKey, int64(amount), balanceAfter, escapedReason);

    return balanceAfter;
}

int64 AbsorbBagCinderSigils(Player* player, uint32 seasonId, bool notify)
{
    if (!player)
        return 0;

    uint32 const bagBalance = player->GetItemCount(ItemCinderSigil);
    if (bagBalance == 0)
        return GetAccountCurrencyBalance(player->GetSession()->GetAccountId(), seasonId, CinderCurrencyKey);

    int64 const balanceAfter = AddAccountCinderBalance(player, seasonId, bagBalance, "Converted physical Cinder Sigils into account balance");
    player->DestroyItemCount(ItemCinderSigil, bagBalance, true, false);

    if (notify)
        player->GetSession()->SendNotification("Added %u Cinder Sigils to your account balance.", bagBalance);

    return balanceAfter;
}

uint32 GetBestCapstoneTier(uint32 accountId, uint32 seasonId, uint32 dungeonId)
{
    if (QueryResult capstone = CharacterDatabase.PQuery(
        "SELECT MAX(capstone_tier) FROM dl_capstone_unlocks WHERE account_id = {} AND season_id = {} AND capstone_dungeon_id = {}",
        accountId, seasonId, dungeonId))
        return capstone->Fetch()[0].GetUInt32();

    return 0;
}

uint32 GetGearCinderCost(uint8 gearRank)
{
    if (gearRank <= 1)
        return 0;

    return uint32(gearRank - 1) * 25;
}

bool RequiresFoundingArmorToken(GearShopEntry const& gear)
{
    return gear.GearRank <= 1;
}

bool IsEquipmentInventoryType(uint8 inventoryType)
{
    switch (inventoryType)
    {
        case 1:  // Head
        case 2:  // Neck
        case 3:  // Shoulder
        case 5:  // Chest
        case 6:  // Waist
        case 7:  // Legs
        case 8:  // Feet
        case 9:  // Wrists
        case 10: // Hands
        case 11: // Finger
        case 12: // Trinket
        case 13: // One-hand
        case 14: // Shield
        case 15: // Ranged
        case 16: // Back
        case 17: // Two-hand
        case 19: // Tabard
        case 20: // Robe
        case 21: // Main-hand
        case 22: // Off-hand weapon
        case 23: // Held in off-hand
        case 25: // Thrown
        case 26: // Ranged right
        case 28: // Relic
            return true;
        default:
            return false;
    }
}

GearCategory GetGearCategory(uint8 inventoryType)
{
    switch (inventoryType)
    {
        case 13:
        case 17:
        case 21:
        case 22:
        case 25:
        case 26:
            return GearCategory::Weapons;
        case 2:
        case 11:
        case 12:
        case 14:
        case 15:
        case 16:
        case 19:
        case 23:
        case 28:
            return GearCategory::Offpieces;
        default:
            return GearCategory::Gear;
    }
}

char const* GetGearCategoryKey(GearCategory category)
{
    switch (category)
    {
        case GearCategory::Weapons:
            return "weapons";
        case GearCategory::Offpieces:
            return "offpieces";
        case GearCategory::Gear:
        default:
            return "gear";
    }
}

uint8 GetGearCategorySort(GearCategory category)
{
    switch (category)
    {
        case GearCategory::Gear:
            return 0;
        case GearCategory::Weapons:
            return 1;
        case GearCategory::Offpieces:
            return 2;
        default:
            return 3;
    }
}

std::vector<GearShopEntry> LoadGearShopEntries(Player* player)
{
    std::vector<GearShopEntry> gear;
    if (!player)
        return gear;

    QueryResult result = WorldDatabase.PQuery(
        "SELECT shop.item_entry, shop.class_id, shop.gear_rank, shop.key_tier, shop.InventoryType, shop.name "
        "FROM ("
        "    SELECT g.item_entry, g.class_id, g.gear_rank, g.key_tier, g.InventoryType, it.name "
        "    FROM psx_tier1_ranked_gear g "
        "    JOIN item_template it ON it.entry = g.item_entry "
        "    WHERE g.class_id = {} AND it.class IN (2, 4) "
        "      AND g.InventoryType IN (1,2,3,5,6,7,8,9,10,11,12,13,14,15,16,17,19,20,21,22,23,25,26,28) "
        "    UNION ALL "
        "    SELECT off.item_entry, 0 AS class_id, off.gear_rank, IF(off.gear_rank <= 1, 0, off.gear_rank - 1) AS key_tier, it.InventoryType, it.name "
        "    FROM psx_tier1_offpiece_gear off "
        "    JOIN item_template it ON it.entry = off.item_entry "
        "    WHERE it.class IN (2, 4) "
        "      AND it.InventoryType IN (2,11,12) "
        "    UNION ALL "
        "    SELECT weapon.item_entry, weapon.class_id, weapon.capstone_tier AS gear_rank, "
        "           IF(weapon.capstone_tier <= 1, 0, weapon.capstone_tier - 1) AS key_tier, it.InventoryType, it.name "
        "    FROM psx_capstone1_weapon_gear weapon "
        "    JOIN item_template it ON it.entry = weapon.item_entry "
        "    WHERE weapon.class_id = {} AND it.class = 2 "
        "      AND weapon.item_entry BETWEEN 945001 AND 954099 "
        "      AND it.InventoryType IN (13,15,17,21,22,25,26) "
        ") shop "
        "ORDER BY shop.gear_rank ASC, shop.InventoryType ASC, shop.item_entry ASC",
        uint32(player->GetClass()), uint32(player->GetClass()));

    if (!result)
        return gear;

    do
    {
        Field* fields = result->Fetch();
        GearShopEntry entry;
        entry.ItemEntry = fields[0].GetUInt32();
        entry.ClassId = fields[1].GetUInt8();
        entry.GearRank = fields[2].GetUInt8();
        entry.KeyTier = fields[3].GetUInt8();
        entry.InventoryType = fields[4].GetUInt8();
        entry.Name = fields[5].GetString();
        entry.PreviousItemEntry = entry.GearRank > 1 ? entry.ItemEntry - 1000 : 0;
        entry.Category = GetGearCategory(entry.InventoryType);
        entry.CinderCost = GetGearCinderCost(entry.GearRank);
        if (entry.ItemEntry && IsEquipmentInventoryType(entry.InventoryType))
            gear.push_back(entry);
    } while (result->NextRow());

    std::sort(gear.begin(), gear.end(), [](GearShopEntry const& left, GearShopEntry const& right)
    {
        if (left.GearRank != right.GearRank)
            return left.GearRank < right.GearRank;

        uint8 const leftCategory = GetGearCategorySort(left.Category);
        uint8 const rightCategory = GetGearCategorySort(right.Category);
        if (leftCategory != rightCategory)
            return leftCategory < rightCategory;

        if (left.InventoryType != right.InventoryType)
            return left.InventoryType < right.InventoryType;

        return left.ItemEntry < right.ItemEntry;
    });

    return gear;
}

bool MeetsGearRequirements(Player* player, uint32 seasonId, GearShopEntry const& gear, std::string& reason)
{
    if (!player)
    {
        reason = "Player unavailable.";
        return false;
    }

    if (gear.ClassId != 0 && gear.ClassId != player->GetClass())
    {
        reason = "That item is not for your class.";
        return false;
    }

    uint32 const bestTier = GetBestCapstoneTier(player->GetSession()->GetAccountId(), seasonId, DungeonRagefireChasm);
    if (gear.KeyTier > bestTier)
    {
        reason = "Clear Ragefire +" + std::to_string(gear.KeyTier) + " before buying this rank.";
        return false;
    }

    if (RequiresFoundingArmorToken(gear) && player->GetItemCount(ItemArmorFoundingToken) < 1)
    {
        reason = "Requires 1 Founding Armor Token.";
        return false;
    }

    if (gear.PreviousItemEntry && player->GetItemCount(gear.PreviousItemEntry) < 1)
    {
        reason = "Requires the previous rank item.";
        return false;
    }

    return true;
}

void SendGearShopWindow(Player* player, char const* notice = nullptr)
{
    if (!player)
        return;

    uint32 const seasonId = GetActiveSeasonId();
    int64 const cinderBalance = AbsorbBagCinderSigils(player, seasonId, true);
    std::vector<GearShopEntry> gear = LoadGearShopEntries(player);

    std::ostringstream open;
    open << "SHOP_OPEN|" << seasonId << '|'
         << EscapeAddonField("Capstone Gear Armory") << '|'
         << EscapeAddonField("Cinder Sigils") << '|'
         << cinderBalance << '|'
         << EscapeAddonField(notice ? notice : "Class-filtered equipment. Rank 1 costs 1 Founding Armor Token; upgrades consume the previous rank and Cinder Sigils.");
    SendRewardShopMessage(player, open.str());

    uint32 sent = 0;
    for (GearShopEntry const& item : gear)
    {
        std::string reason;
        bool const requirementsMet = MeetsGearRequirements(player, seasonId, item, reason);
        bool const hasCurrency = cinderBalance >= int64(item.CinderCost);
        bool const unlocked = requirementsMet && hasCurrency;
        if (requirementsMet && !hasCurrency)
            reason = "Need " + std::to_string(int64(item.CinderCost) - cinderBalance) + " more Cinder Sigils.";
        if (requirementsMet && hasCurrency)
        {
            if (RequiresFoundingArmorToken(item))
                reason = "Costs 1 Founding Armor Token.";
            else
                reason = "Costs previous rank and " + std::to_string(item.CinderCost) + " Cinder Sigils.";
        }

        std::ostringstream payload;
        payload << "SHOP_ITEM|"
            << item.ItemEntry << '|'
            << EscapeAddonField("gear:" + std::to_string(item.ItemEntry)) << '|'
            << EscapeAddonField(item.Name) << '|'
            << EscapeAddonField(GetGearCategoryKey(item.Category)) << '|'
            << EscapeAddonField(GetGearCategoryKey(item.Category)) << '|'
            << item.ItemEntry << '|'
            << 1 << '|'
            << CinderCurrencyKey << '|'
            << item.CinderCost << '|'
            << cinderBalance << '|'
            << 0 << '|'
            << 0 << '|'
            << (unlocked ? 1 : 0) << '|'
            << EscapeAddonField(reason);
        SendRewardShopMessage(player, payload.str());
        ++sent;
    }

    std::ostringstream end;
    end << "SHOP_END|" << sent;
    SendRewardShopMessage(player, end.str());
}

void ShowGearFallbackVendorMenu(Creature* creature, Player* player)
{
    uint32 const seasonId = GetActiveSeasonId();
    int64 const cinderBalance = AbsorbBagCinderSigils(player, seasonId, true);
    std::vector<GearShopEntry> gear = LoadGearShopEntries(player);

    ClearGossipMenuFor(player);
    AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Capstone Gear Armory", GOSSIP_SENDER_MAIN, ActionClose);
    AddGossipItemFor(player, GOSSIP_ICON_CHAT, ("Balance: " + std::to_string(cinderBalance) + " Cinder Sigils").c_str(), GOSSIP_SENDER_MAIN, ActionClose);

    if (gear.empty())
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "No class gear is available yet.", GOSSIP_SENDER_MAIN, ActionClose);

    for (uint32 index = 0; index < gear.size(); ++index)
    {
        GearShopEntry const& item = gear[index];
        std::string reason;
        bool const requirementsMet = MeetsGearRequirements(player, seasonId, item, reason);
        if (requirementsMet && cinderBalance < int64(item.CinderCost))
            reason = "need " + std::to_string(int64(item.CinderCost) - cinderBalance) + " more Cinder Sigils";

        std::string label = "+" + std::to_string(item.GearRank) + " " + item.Name;
        if (RequiresFoundingArmorToken(item))
            label += " - 1 Founding Armor Token";
        else
            label += " - previous rank + " + std::to_string(item.CinderCost) + " Cinder Sigils";
        if (!reason.empty())
            label += " (" + reason + ")";

        AddGossipItemFor(player, GOSSIP_ICON_VENDOR, label, GOSSIP_SENDER_MAIN, ActionGearBase + index);
    }

    AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Goodbye.", GOSSIP_SENDER_MAIN, ActionClose);
    SendGossipMenuFor(player, GossipTextId, creature->GetGUID());
}
}

void PurchaseCapstoneGearReward(Player* player, uint32 itemEntry)
{
    if (!player)
        return;

    uint32 const seasonId = GetActiveSeasonId();
    uint32 const accountId = player->GetSession()->GetAccountId();
    uint32 const characterGuid = player->GetGUID().GetCounter();
    std::vector<GearShopEntry> gear = LoadGearShopEntries(player);
    auto gearItr = std::find_if(gear.begin(), gear.end(), [itemEntry](GearShopEntry const& entry)
    {
        return entry.ItemEntry == itemEntry;
    });

    if (gearItr == gear.end())
    {
        player->GetSession()->SendNotification("That item is not available to your class.");
        SendGearShopWindow(player, "That item is not available to your class.");
        return;
    }

    GearShopEntry const& item = *gearItr;
    std::string reason;
    if (!MeetsGearRequirements(player, seasonId, item, reason))
    {
        player->GetSession()->SendNotification("%s", reason.c_str());
        SendGearShopWindow(player, reason.c_str());
        return;
    }

    int64 const balance = GetAccountCurrencyBalance(accountId, seasonId, CinderCurrencyKey);
    if (balance < int64(item.CinderCost))
    {
        player->GetSession()->SendNotification("You need %lld more Cinder Sigils.", static_cast<long long>(int64(item.CinderCost) - balance));
        SendGearShopWindow(player, "Not enough Cinder Sigils.");
        return;
    }

    ItemPosCountVec itemDest;
    InventoryResult inventoryResult = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, itemDest, item.ItemEntry, 1);
    if (inventoryResult != EQUIP_ERR_OK || itemDest.empty())
    {
        player->GetSession()->SendNotification("Make room in your bags before buying that item.");
        SendGearShopWindow(player, "Make room in your bags before buying that item.");
        return;
    }

    std::string rewardKey = Escape("gear:" + std::to_string(item.ItemEntry));
    std::string sourceKey = Escape("gear_vendor:" + std::to_string(seasonId) + ":" + std::to_string(item.ItemEntry) + ":" +
        std::to_string(characterGuid) + ":" + std::to_string(GameTime::GetGameTimeMS()));
    bool const spendsFoundingArmorToken = RequiresFoundingArmorToken(item);
    std::string purchaseReason = Escape("Purchased " + item.Name);

    CharacterDatabaseTransaction purchaseTrans = CharacterDatabase.BeginTransaction();
    purchaseTrans->PAppend("SET @dl_vendor_can_debit := {}", item.CinderCost ? 0 : 1);
    purchaseTrans->PAppend("SET @dl_vendor_balance_after := {}", balance);
    if (item.CinderCost)
    {
        purchaseTrans->PAppend(
            "UPDATE dl_account_currency SET "
            "balance = IF(balance >= {} AND (@dl_vendor_can_debit := 1), (@dl_vendor_balance_after := balance - {}), balance), "
            "total_spent = IF(@dl_vendor_can_debit = 1, total_spent + {}, total_spent) "
            "WHERE account_id = {} AND season_id = {} AND currency_key = '{}'",
            item.CinderCost, item.CinderCost, item.CinderCost, accountId, seasonId, CinderCurrencyKey);
    }

    purchaseTrans->PAppend(
        "INSERT INTO dl_reward_claims "
        "(claim_guid, account_id, character_guid, season_id, reward_id, reward_key, reward_type, currency_key, currency_amount, currency_cost, "
        "source_run_id, source_type, source_key, status, failure_reason, claimed_at, delivered_at) "
        "VALUES (UUID(), {}, {}, {}, NULL, '{}', 'item', '{}', 0, {}, NULL, 'gear_vendor_purchase', '{}', "
        "IF(@dl_vendor_can_debit = 1, 'pending', 'failed'), IF(@dl_vendor_can_debit = 1, NULL, 'currency_debit_failed'), NOW(), NULL)",
        accountId, characterGuid, seasonId, rewardKey, CinderCurrencyKey, item.CinderCost, sourceKey);

    if (item.CinderCost)
    {
        purchaseTrans->PAppend(
            "INSERT INTO dl_account_currency_ledger "
            "(account_id, character_guid, season_id, currency_key, delta_amount, balance_after, source_type, source_id, reason) "
            "SELECT {}, {}, {}, '{}', -{}, @dl_vendor_balance_after, 'reward_claim', claim_id, '{}' "
            "FROM dl_reward_claims WHERE account_id = {} AND season_id = {} AND reward_key = '{}' AND source_key = '{}' AND @dl_vendor_can_debit = 1",
            accountId, characterGuid, seasonId, CinderCurrencyKey, item.CinderCost, purchaseReason,
            accountId, seasonId, rewardKey, sourceKey);
    }
    CharacterDatabase.DirectCommitTransaction(purchaseTrans);

    QueryResult claimResult = CharacterDatabase.PQuery(
        "SELECT claim_id, status FROM dl_reward_claims WHERE account_id = {} AND season_id = {} AND reward_key = '{}' AND source_key = '{}' LIMIT 1",
        accountId, seasonId, rewardKey, sourceKey);
    if (!claimResult)
    {
        player->GetSession()->SendNotification("That item could not be claimed. Try again in a moment.");
        SendGearShopWindow(player, "That item could not be claimed. Try again in a moment.");
        return;
    }

    Field* claimFields = claimResult->Fetch();
    uint64 const claimId = claimFields[0].GetUInt64();
    std::string const claimStatus = claimFields[1].GetString();
    if (claimStatus != "pending")
    {
        player->GetSession()->SendNotification("That purchase could not be completed.");
        SendGearShopWindow(player, "That purchase could not be completed.");
        return;
    }

    if (spendsFoundingArmorToken)
        player->DestroyItemCount(ItemArmorFoundingToken, 1, true, false);
    if (item.PreviousItemEntry)
        player->DestroyItemCount(item.PreviousItemEntry, 1, true, false);

    Item* storedItem = player->StoreNewItem(itemDest, item.ItemEntry, true);
    bool const itemDelivered = storedItem != nullptr;
    if (storedItem)
        player->SendNewItem(storedItem, 1, true, false);

    CharacterDatabaseTransaction deliveryTrans = CharacterDatabase.BeginTransaction();
    deliveryTrans->PAppend(
        "INSERT INTO dl_reward_claim_items "
        "(claim_id, item_entry, quantity, delivery_method, delivered, delivered_at) "
        "VALUES ({}, {}, 1, '{}', {}, {})",
        claimId, item.ItemEntry, itemDelivered ? "bag" : "failed", itemDelivered ? 1 : 0, itemDelivered ? "NOW()" : "NULL");
    deliveryTrans->PAppend(
        "UPDATE dl_reward_claims SET status = '{}', delivered_at = {}, failure_reason = {} WHERE claim_id = {}",
        itemDelivered ? "delivered" : "failed", itemDelivered ? "NOW()" : "NULL", itemDelivered ? "NULL" : "'item_store_failed'", claimId);

    if (!itemDelivered)
    {
        if (item.CinderCost)
        {
            deliveryTrans->PAppend(
                "UPDATE dl_account_currency SET balance = balance + {}, total_spent = IF(total_spent >= {}, total_spent - {}, 0) "
                "WHERE account_id = {} AND season_id = {} AND currency_key = '{}'",
                item.CinderCost, item.CinderCost, item.CinderCost, accountId, seasonId, CinderCurrencyKey);
            deliveryTrans->PAppend(
                "INSERT INTO dl_account_currency_ledger "
                "(account_id, character_guid, season_id, currency_key, delta_amount, balance_after, source_type, source_id, reason) "
                "VALUES ({}, {}, {}, '{}', {}, {}, 'script', NULL, '{}')",
                accountId, characterGuid, seasonId, CinderCurrencyKey, int64(item.CinderCost), balance, Escape("Refunded failed purchase of " + item.Name));
        }
        CharacterDatabase.DirectCommitTransaction(deliveryTrans);
        if (spendsFoundingArmorToken)
            player->AddItem(ItemArmorFoundingToken, 1);
        if (item.PreviousItemEntry)
            player->AddItem(item.PreviousItemEntry, 1);
        player->GetSession()->SendNotification("The item could not be delivered, so the purchase was refunded.");
        SendGearShopWindow(player, "The item could not be delivered, so the purchase was refunded.");
        return;
    }

    CharacterDatabase.DirectCommitTransaction(deliveryTrans);
    player->GetSession()->SendNotification("Purchased %s.", item.Name.c_str());
    SendGearShopWindow(player, ("Purchased " + item.Name + ".").c_str());
}

class npc_capstone_gear_vendor : public CreatureScript
{
public:
    npc_capstone_gear_vendor() : CreatureScript("npc_capstone_gear_vendor") { }

    struct npc_capstone_gear_vendorAI : public ScriptedAI
    {
        npc_capstone_gear_vendorAI(Creature* creature) : ScriptedAI(creature) { }

        bool OnGossipHello(Player* player) override
        {
            ShowGearFallbackVendorMenu(me, player);
            return true;
        }

        bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
        {
            uint32 const action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);
            if (action < ActionGearBase)
            {
                CloseGossipMenuFor(player);
                return true;
            }

            std::vector<GearShopEntry> gear = LoadGearShopEntries(player);
            uint32 const gearIndex = action - ActionGearBase;
            if (gearIndex < gear.size())
                PurchaseCapstoneGearReward(player, gear[gearIndex].ItemEntry);

            ShowGearFallbackVendorMenu(me, player);
            return true;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_capstone_gear_vendorAI(creature);
    }
};

void AddSC_npc_capstone_gear_vendor()
{
    new npc_capstone_gear_vendor();
}
