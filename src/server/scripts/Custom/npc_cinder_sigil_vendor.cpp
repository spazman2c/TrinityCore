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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "ScriptMgr.h"
#include "ChatPackets.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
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
constexpr uint32 ActionRewardBase = GOSSIP_ACTION_INFO_DEF + 100;
constexpr uint32 ActionClose = GOSSIP_ACTION_INFO_DEF + 2;
constexpr uint32 ItemCinderSigil = 13652;
constexpr uint32 SpellCinderTiger = 90001;
constexpr char const* CinderCurrencyKey = "cinder_sigil";
constexpr char const* RewardShopPrefix = "NSR";
constexpr uint32 DungeonRagefireChasm = 1001;

struct RewardShopEntry
{
    uint32 RewardId = 0;
    std::string RewardKey;
    std::string Name;
    std::string RewardType;
    std::string Category;
    std::string CurrencyKey;
    uint32 CurrencyCost = 0;
    uint32 ItemEntry = 0;
    uint32 TitleId = 0;
    uint32 Quantity = 1;
    uint32 ClaimLimit = 0;
    uint32 RequiredLeagueId = 0;
    uint32 RequiredDungeonId = 0;
    uint32 RequiredRating = 0;
    uint32 RequiredCapstoneTier = 0;
    bool RequireTimedClear = false;
    bool RequireZeroDeath = false;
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

std::string StripAddonPrefix(std::string const& msg)
{
    std::string const tabPrefix = std::string(RewardShopPrefix) + '\t';
    if (msg.rfind(tabPrefix, 0) == 0)
        return msg.substr(tabPrefix.size());

    std::string const plainPrefix = std::string(RewardShopPrefix) + " ";
    if (msg.rfind(plainPrefix, 0) == 0)
        return msg.substr(plainPrefix.size());

    return msg;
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

std::vector<RewardShopEntry> LoadShopEntries(uint32 seasonId)
{
    std::vector<RewardShopEntry> rewards;
    QueryResult result = WorldDatabase.PQuery(
        "SELECT reward_id, reward_key, name, reward_type, COALESCE(reward_category, 'general'), "
        "COALESCE(currency_key, ''), currency_cost, COALESCE(item_entry, 0), COALESCE(title_id, 0), quantity, "
        "COALESCE(claim_limit_per_account, 0), COALESCE(required_league_id, 0), COALESCE(required_dungeon_id, 0), "
        "required_rating, COALESCE(required_capstone_tier, 0), COALESCE(require_timed_clear, 0), COALESCE(require_zero_death, 0) "
        "FROM dl_reward_catalog "
        "WHERE season_id = {} AND enabled = 1 AND purchase_enabled = 1 AND currency_cost > 0 "
        "ORDER BY sort_order ASC, reward_id ASC",
        seasonId);

    if (!result)
        return rewards;

    do
    {
        Field* fields = result->Fetch();
        RewardShopEntry reward;
        reward.RewardId = fields[0].GetUInt32();
        reward.RewardKey = fields[1].GetString();
        reward.Name = fields[2].GetString();
        reward.RewardType = fields[3].GetString();
        reward.Category = fields[4].GetString();
        reward.CurrencyKey = fields[5].GetString();
        reward.CurrencyCost = fields[6].GetUInt32();
        reward.ItemEntry = fields[7].GetUInt32();
        reward.TitleId = fields[8].GetUInt32();
        reward.Quantity = std::max<uint32>(1, fields[9].GetUInt32());
        reward.ClaimLimit = fields[10].GetUInt32();
        reward.RequiredLeagueId = fields[11].GetUInt32();
        reward.RequiredDungeonId = fields[12].GetUInt32();
        reward.RequiredRating = fields[13].GetUInt32();
        reward.RequiredCapstoneTier = fields[14].GetUInt32();
        reward.RequireTimedClear = fields[15].GetBool();
        reward.RequireZeroDeath = fields[16].GetBool();
        if (!reward.CurrencyKey.empty() && (reward.ItemEntry || reward.TitleId))
            rewards.push_back(reward);
    } while (result->NextRow());

    return rewards;
}

uint32 CountDeliveredClaims(uint32 accountId, uint32 seasonId, RewardShopEntry const& reward)
{
    std::string rewardKey = Escape(reward.RewardKey);
    if (QueryResult result = CharacterDatabase.PQuery(
        "SELECT COUNT(*) FROM dl_reward_claims "
        "WHERE account_id = {} AND season_id = {} AND reward_key = '{}' AND status IN ('pending', 'claimed', 'delivered')",
        accountId, seasonId, rewardKey))
        return result->Fetch()[0].GetUInt32();

    return 0;
}

bool IsCapstoneGearItemEntry(uint32 itemEntry)
{
    return (itemEntry >= 925101 && itemEntry <= 934198)
        || (itemEntry >= 935001 && itemEntry <= 944099)
        || (itemEntry >= 945001 && itemEntry <= 954099);
}

uint32 GetBestCapstoneTier(uint32 accountId, uint32 seasonId, uint32 dungeonId)
{
    if (QueryResult capstone = CharacterDatabase.PQuery(
        "SELECT MAX(capstone_tier) FROM dl_capstone_unlocks WHERE account_id = {} AND season_id = {} AND capstone_dungeon_id = {}",
        accountId, seasonId, dungeonId))
        return capstone->Fetch()[0].GetUInt32();

    return 0;
}

bool MeetsRewardRequirements(Player* player, uint32 seasonId, RewardShopEntry const& reward, std::string& reason)
{
    uint32 const accountId = player->GetSession()->GetAccountId();

    if (reward.ClaimLimit && CountDeliveredClaims(accountId, seasonId, reward) >= reward.ClaimLimit)
    {
        reason = "You have already claimed that reward.";
        return false;
    }

    if (reward.RewardKey == "cinder_tiger" && player->HasSpell(SpellCinderTiger))
    {
        reason = "You already know this mount.";
        return false;
    }

    if (reward.RewardType == "title")
    {
        CharTitlesEntry const* title = sCharTitlesStore.LookupEntry(reward.TitleId);
        if (!title)
        {
            reason = "That title is not configured yet.";
            return false;
        }

        if (player->HasTitle(title))
        {
            reason = "You already know that title.";
            return false;
        }
    }

    if (reward.RequiredLeagueId || reward.RequiredRating)
    {
        uint32 highestLeague = 1;
        uint32 rating = 0;
        if (QueryResult progress = CharacterDatabase.PQuery(
            "SELECT highest_league_id, rating FROM dl_account_season_progress WHERE account_id = {} AND season_id = {} LIMIT 1",
            accountId, seasonId))
        {
            Field* fields = progress->Fetch();
            highestLeague = std::max<uint32>(1, fields[0].GetUInt32());
            rating = fields[1].GetUInt32();
        }

        if (reward.RequiredLeagueId && highestLeague < reward.RequiredLeagueId)
        {
            reason = "Reach the required league before buying that reward.";
            return false;
        }

        if (reward.RequiredRating && rating < reward.RequiredRating)
        {
            reason = "Increase your rating before buying that reward.";
            return false;
        }
    }

    if (reward.RequiredCapstoneTier)
    {
        uint32 bestTier = 0;
        bestTier = GetBestCapstoneTier(accountId, seasonId, reward.RequiredDungeonId ? reward.RequiredDungeonId : DungeonRagefireChasm);

        if (bestTier < reward.RequiredCapstoneTier)
        {
            reason = "Clear a higher capstone tier before buying that reward.";
            return false;
        }
    }

    if (reward.RequireTimedClear || reward.RequireZeroDeath)
    {
        std::string extra;
        if (reward.RequireTimedClear)
            extra += " AND stars > 0";
        if (reward.RequireZeroDeath)
            extra += " AND deaths = 0";

        if (!CharacterDatabase.PQuery(
            "SELECT 1 FROM dl_runs r JOIN dl_run_members m ON m.run_id = r.run_id "
            "WHERE m.account_id = {} AND r.season_id = {} AND r.dungeon_id = {} AND r.state = 'completed' AND r.is_valid = 1{} LIMIT 1",
            accountId, seasonId, reward.RequiredDungeonId ? reward.RequiredDungeonId : 1001, extra))
        {
            reason = reward.RequireZeroDeath ? "Complete a zero-death valid timed run first." : "Complete a valid timed run first.";
            return false;
        }
    }

    return true;
}

void SendRewardShopWindow(Player* player, char const* notice = nullptr)
{
    if (!player)
        return;

    uint32 const seasonId = GetActiveSeasonId();
    int64 const cinderBalance = AbsorbBagCinderSigils(player, seasonId, true);
    std::vector<RewardShopEntry> rewards = LoadShopEntries(seasonId);
    uint32 const accountId = player->GetSession()->GetAccountId();

    std::ostringstream open;
    open << "SHOP_OPEN|" << seasonId << '|'
         << EscapeAddonField("Syndralis the Ember Broker") << '|'
         << EscapeAddonField("Cinder Sigils") << '|'
         << cinderBalance << '|'
         << EscapeAddonField(notice ? notice : "");
    SendRewardShopMessage(player, open.str());

    uint32 sent = 0;
    for (RewardShopEntry const& reward : rewards)
    {
        std::string reason;
        bool const unlocked = MeetsRewardRequirements(player, seasonId, reward, reason);
        int64 const balance = GetAccountCurrencyBalance(accountId, seasonId, reward.CurrencyKey);
        uint32 const claimed = CountDeliveredClaims(accountId, seasonId, reward);

        std::ostringstream payload;
        payload << "SHOP_ITEM|"
            << reward.RewardId << '|'
            << EscapeAddonField(reward.RewardKey) << '|'
            << EscapeAddonField(reward.Name) << '|'
            << EscapeAddonField(reward.Category.empty() ? "general" : reward.Category) << '|'
            << EscapeAddonField(reward.RewardType.empty() ? "item" : reward.RewardType) << '|'
            << reward.ItemEntry << '|'
            << reward.Quantity << '|'
            << EscapeAddonField(reward.CurrencyKey) << '|'
            << reward.CurrencyCost << '|'
            << balance << '|'
            << reward.ClaimLimit << '|'
            << claimed << '|'
            << (unlocked ? 1 : 0) << '|'
            << EscapeAddonField(unlocked ? "" : reason);
        SendRewardShopMessage(player, payload.str());
        ++sent;
    }

    std::ostringstream end;
    end << "SHOP_END|" << sent;
    SendRewardShopMessage(player, end.str());
}

void ShowFallbackVendorMenu(Creature* creature, Player* player);

void ShowVendorMenu(Creature* creature, Player* player)
{
    ShowFallbackVendorMenu(creature, player);
}

void ShowFallbackVendorMenu(Creature* creature, Player* player)
{
    uint32 const seasonId = GetActiveSeasonId();
    AbsorbBagCinderSigils(player, seasonId, true);
    std::vector<RewardShopEntry> rewards = LoadShopEntries(seasonId);

    ClearGossipMenuFor(player);
    AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Season 1 Reward Broker", GOSSIP_SENDER_MAIN, ActionClose);

    if (rewards.empty())
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "No rewards are available yet.", GOSSIP_SENDER_MAIN, ActionClose);

    uint32 index = 0;
    for (RewardShopEntry const& reward : rewards)
    {
        int64 const balance = GetAccountCurrencyBalance(player->GetSession()->GetAccountId(), seasonId, reward.CurrencyKey);
        std::string label = reward.Name + " - " + std::to_string(reward.CurrencyCost) + " " + reward.CurrencyKey;
        if (balance < int64(reward.CurrencyCost))
            label += " (need " + std::to_string(int64(reward.CurrencyCost) - balance) + ")";
        AddGossipItemFor(player, GOSSIP_ICON_VENDOR, label, GOSSIP_SENDER_MAIN, ActionRewardBase + index);
        ++index;
    }

    AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Goodbye.", GOSSIP_SENDER_MAIN, ActionClose);
    SendGossipMenuFor(player, GossipTextId, creature->GetGUID());
}

void RefreshRewardShop(Creature* creature, Player* player, char const* notice = nullptr)
{
    if (creature)
        ShowFallbackVendorMenu(creature, player);
    else
        SendRewardShopWindow(player, notice);
}

bool CanStoreRewardItem(Player* player, RewardShopEntry const& reward, ItemPosCountVec& dest)
{
    if (!reward.ItemEntry)
        return true;

    InventoryResult result = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, reward.ItemEntry, reward.Quantity);
    return result == EQUIP_ERR_OK && !dest.empty();
}

bool StoreRewardItem(Player* player, RewardShopEntry const& reward, ItemPosCountVec const& dest)
{
    if (!reward.ItemEntry)
        return true;

    if (Item* item = player->StoreNewItem(dest, reward.ItemEntry, true))
    {
        player->SendNewItem(item, reward.Quantity, true, false);
        return true;
    }
    return false;
}

void PurchaseReward(Creature* creature, Player* player, uint32 rewardId)
{
    uint32 const seasonId = GetActiveSeasonId();
    uint32 const accountId = player->GetSession()->GetAccountId();
    uint32 const characterGuid = player->GetGUID().GetCounter();
    std::vector<RewardShopEntry> rewards = LoadShopEntries(seasonId);
    auto rewardItr = std::find_if(rewards.begin(), rewards.end(), [rewardId](RewardShopEntry const& entry)
    {
        return entry.RewardId == rewardId;
    });

    if (rewardItr == rewards.end())
    {
        player->GetSession()->SendNotification("That reward is no longer available.");
        RefreshRewardShop(creature, player, "That reward is no longer available.");
        return;
    }

    RewardShopEntry const& reward = *rewardItr;
    std::string reason;
    if (!MeetsRewardRequirements(player, seasonId, reward, reason))
    {
        player->GetSession()->SendNotification("%s", reason.c_str());
        RefreshRewardShop(creature, player, reason.c_str());
        return;
    }

    int64 const balance = GetAccountCurrencyBalance(accountId, seasonId, reward.CurrencyKey);
    if (balance < int64(reward.CurrencyCost))
    {
        player->GetSession()->SendNotification("You need %lld more %s.", static_cast<long long>(int64(reward.CurrencyCost) - balance), reward.CurrencyKey.c_str());
        RefreshRewardShop(creature, player, "Not enough Cinder Sigils.");
        return;
    }

    ItemPosCountVec itemDest;
    if (!CanStoreRewardItem(player, reward, itemDest))
    {
        player->GetSession()->SendNotification("Make room in your bags before buying that reward.");
        RefreshRewardShop(creature, player, "Make room in your bags before buying that reward.");
        return;
    }

    std::string rewardKey = Escape(reward.RewardKey);
    std::string rewardType = Escape(reward.RewardType);
    std::string currencyKey = Escape(reward.CurrencyKey);
    std::string sourceKey = Escape("vendor:" + std::to_string(seasonId) + ":" + reward.RewardKey + ":" +
        std::to_string(characterGuid) + ":" + std::to_string(GameTime::GetGameTimeMS()));
    std::string purchaseReason = Escape("Purchased " + reward.Name);

    CharacterDatabaseTransaction purchaseTrans = CharacterDatabase.BeginTransaction();
    purchaseTrans->PAppend("SET @dl_vendor_can_debit := {}", reward.CurrencyCost ? 0 : 1);
    purchaseTrans->PAppend("SET @dl_vendor_balance_after := {}", balance);
    if (reward.CurrencyCost)
    {
        purchaseTrans->PAppend(
            "UPDATE dl_account_currency SET "
            "balance = IF(balance >= {} AND (@dl_vendor_can_debit := 1), (@dl_vendor_balance_after := balance - {}), balance), "
            "total_spent = IF(@dl_vendor_can_debit = 1, total_spent + {}, total_spent) "
            "WHERE account_id = {} AND season_id = {} AND currency_key = '{}'",
            reward.CurrencyCost, reward.CurrencyCost, reward.CurrencyCost, accountId, seasonId, currencyKey);
    }

    purchaseTrans->PAppend(
        "INSERT INTO dl_reward_claims "
        "(claim_guid, account_id, character_guid, season_id, reward_id, reward_key, reward_type, currency_key, currency_amount, currency_cost, "
        "source_run_id, source_type, source_key, status, failure_reason, claimed_at, delivered_at) "
        "VALUES (UUID(), {}, {}, {}, {}, '{}', '{}', '{}', 0, {}, NULL, 'vendor_purchase', '{}', "
        "IF(@dl_vendor_can_debit = 1, 'pending', 'failed'), IF(@dl_vendor_can_debit = 1, NULL, 'currency_debit_failed'), NOW(), NULL)",
        accountId, characterGuid, seasonId, reward.RewardId, rewardKey, rewardType, currencyKey, reward.CurrencyCost, sourceKey);

    if (reward.CurrencyCost)
    {
        purchaseTrans->PAppend(
            "INSERT INTO dl_account_currency_ledger "
            "(account_id, character_guid, season_id, currency_key, delta_amount, balance_after, source_type, source_id, reason) "
            "SELECT {}, {}, {}, '{}', -{}, @dl_vendor_balance_after, 'reward_claim', claim_id, '{}' "
            "FROM dl_reward_claims WHERE account_id = {} AND season_id = {} AND reward_key = '{}' AND source_key = '{}' AND @dl_vendor_can_debit = 1",
            accountId, characterGuid, seasonId, currencyKey, reward.CurrencyCost, purchaseReason,
            accountId, seasonId, rewardKey, sourceKey);
    }
    CharacterDatabase.DirectCommitTransaction(purchaseTrans);

    QueryResult claimResult = CharacterDatabase.PQuery(
        "SELECT claim_id, status FROM dl_reward_claims WHERE account_id = {} AND season_id = {} AND reward_key = '{}' AND source_key = '{}' LIMIT 1",
        accountId, seasonId, rewardKey, sourceKey);
    if (!claimResult)
    {
        player->GetSession()->SendNotification("That reward could not be claimed. Try again in a moment.");
        RefreshRewardShop(creature, player, "That reward could not be claimed. Try again in a moment.");
        return;
    }

    Field* claimFields = claimResult->Fetch();
    uint64 const claimId = claimFields[0].GetUInt64();
    std::string const claimStatus = claimFields[1].GetString();
    if (claimStatus != "pending")
    {
        player->GetSession()->SendNotification("That purchase could not be completed.");
        RefreshRewardShop(creature, player, "That purchase could not be completed.");
        return;
    }

    bool delivered = StoreRewardItem(player, reward, itemDest);
    char const* failureReason = "item_store_failed";
    CharacterDatabaseTransaction deliveryTrans = CharacterDatabase.BeginTransaction();
    deliveryTrans->PAppend(
        "INSERT INTO dl_reward_claim_items "
        "(claim_id, item_entry, quantity, delivery_method, delivered, delivered_at) "
        "VALUES ({}, {}, {}, '{}', {}, {}) "
        "ON DUPLICATE KEY UPDATE quantity = VALUES(quantity), delivery_method = VALUES(delivery_method), delivered = VALUES(delivered), delivered_at = VALUES(delivered_at)",
        claimId, reward.ItemEntry, reward.Quantity, delivered ? "bag" : "failed", delivered ? 1 : 0, delivered ? "NOW()" : "NULL");

    if (delivered && reward.RewardType == "title")
    {
        if (CharTitlesEntry const* title = sCharTitlesStore.LookupEntry(reward.TitleId))
        {
            player->SetTitle(title);
            player->SetUInt32Value(PLAYER_CHOSEN_TITLE, title->MaskID);
        }
        else
        {
            delivered = false;
            failureReason = "title_missing";
            deliveryTrans->PAppend(
                "UPDATE dl_reward_claims SET status = 'failed', failure_reason = 'title_missing' WHERE claim_id = {}",
                claimId);
        }
    }

    deliveryTrans->PAppend(
        "UPDATE dl_reward_claims SET status = '{}', delivered_at = {}, failure_reason = {} WHERE claim_id = {}",
        delivered ? "delivered" : "failed", delivered ? "NOW()" : "NULL", delivered ? "NULL" : ("'" + std::string(failureReason) + "'"), claimId);

    if (!delivered)
    {
        deliveryTrans->PAppend(
            "UPDATE dl_account_currency SET balance = balance + {}, total_spent = IF(total_spent >= {}, total_spent - {}, 0) "
            "WHERE account_id = {} AND season_id = {} AND currency_key = '{}'",
            reward.CurrencyCost, reward.CurrencyCost, reward.CurrencyCost, accountId, seasonId, currencyKey);
        deliveryTrans->PAppend(
            "INSERT INTO dl_account_currency_ledger "
            "(account_id, character_guid, season_id, currency_key, delta_amount, balance_after, source_type, source_id, reason) "
            "VALUES ({}, {}, {}, '{}', {}, {}, 'script', NULL, '{}')",
            accountId, characterGuid, seasonId, currencyKey, int64(reward.CurrencyCost), balance, Escape("Refunded failed purchase of " + reward.Name));
        CharacterDatabase.DirectCommitTransaction(deliveryTrans);
        player->GetSession()->SendNotification("The item could not be delivered, so the purchase was refunded.");
        RefreshRewardShop(creature, player, "The item could not be delivered, so the purchase was refunded.");
        return;
    }

    CharacterDatabase.DirectCommitTransaction(deliveryTrans);
    player->GetSession()->SendNotification("Purchased %s.", reward.Name.c_str());
    std::string notice = "Purchased " + reward.Name + ".";
    RefreshRewardShop(creature, player, notice.c_str());
}

}

void PurchaseCapstoneGearReward(Player* player, uint32 itemEntry);

class npc_cinder_sigil_vendor : public CreatureScript
{
public:
    npc_cinder_sigil_vendor() : CreatureScript("npc_cinder_sigil_vendor") { }

    struct npc_cinder_sigil_vendorAI : public ScriptedAI
    {
        npc_cinder_sigil_vendorAI(Creature* creature) : ScriptedAI(creature) { }

        bool OnGossipHello(Player* player) override
        {
            ShowVendorMenu(me, player);
            return true;
        }

        bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
        {
            uint32 const action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);
            if (action < ActionRewardBase)
            {
                CloseGossipMenuFor(player);
                return true;
            }

            std::vector<RewardShopEntry> rewards = LoadShopEntries(GetActiveSeasonId());
            uint32 const rewardIndex = action - ActionRewardBase;
            if (rewardIndex < rewards.size())
                PurchaseReward(me, player, rewards[rewardIndex].RewardId);
            else
                ShowFallbackVendorMenu(me, player);
            return true;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_cinder_sigil_vendorAI(creature);
    }
};

class npc_cinder_sigil_vendor_player : public PlayerScript
{
public:
    npc_cinder_sigil_vendor_player() : PlayerScript("npc_cinder_sigil_vendor_player") { }

    void OnChat(Player* player, uint32 type, uint32 lang, std::string& msg, Player* /*receiver*/) override
    {
        if (!player || type != CHAT_MSG_WHISPER || lang != LANG_ADDON)
            return;

        // Reward purchases are handled by gossip vendors; loose AddOns should not drive them.
        return;

        std::string const command = StripAddonPrefix(msg);
        if (command == "SHOP_REQ")
        {
            SendRewardShopWindow(player);
            return;
        }

        if (command.rfind("SHOP_BUY|", 0) != 0)
            return;

        std::string shopMode;
        std::string idText = command.substr(9);
        std::string::size_type const separator = idText.find('|');
        if (separator != std::string::npos)
        {
            shopMode = idText.substr(0, separator);
            idText = idText.substr(separator + 1);
        }

        uint32 rewardId = 0;
        try
        {
            rewardId = static_cast<uint32>(std::stoul(idText));
        }
        catch (...) { }

        if (!rewardId)
        {
            SendRewardShopWindow(player, "That reward is no longer available.");
            return;
        }

        if (shopMode == "capstone" || (shopMode.empty() && IsCapstoneGearItemEntry(rewardId)))
            PurchaseCapstoneGearReward(player, rewardId);
        else if (shopMode.empty() || shopMode == "broker")
            PurchaseReward(nullptr, player, rewardId);
        else
            SendRewardShopWindow(player, "That shop is no longer available.");
    }
};

void AddSC_npc_cinder_sigil_vendor()
{
    new npc_cinder_sigil_vendor();
    new npc_cinder_sigil_vendor_player();
}
