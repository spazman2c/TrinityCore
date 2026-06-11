#include "Bag.h"
#include "CellImpl.h"
#include "Creature.h"
#include "CreatureData.h"
#include "EventProcessor.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "World.h"
#include "WorldSession.h"
#include <array>
#include <list>
#include <set>

void PSXWarmClientQueries(Player* player);

namespace
{
void AddItemEntry(std::set<uint32>& entries, Item const* item)
{
    if (item)
        entries.insert(item->GetEntry());
}

void CollectVisibleItemEntries(Player const* player, std::set<uint32>& entries)
{
    if (!player)
        return;

    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
        AddItemEntry(entries, player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot));

    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        AddItemEntry(entries, player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot));

    for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
    {
        Item const* bagItem = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        AddItemEntry(entries, bagItem);

        if (Bag const* bag = bagItem ? bagItem->ToBag() : nullptr)
            for (uint8 bagSlot = 0; bagSlot < bag->GetBagSize(); ++bagSlot)
                AddItemEntry(entries, bag->GetItemByPos(bagSlot));
    }
}

void AddCreatureEntry(std::set<uint32>& entries, uint32 entry)
{
    if (entry)
        entries.insert(entry);
}

void CollectVisibleCreatureEntries(Player const* player, std::set<uint32>& entries)
{
    if (!player)
        return;

    std::list<Creature*> creatures;
    Trinity::AnyUnitInObjectRangeCheck check(player, 160.0f);
    Trinity::CreatureListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(player, creatures, check);
    Cell::VisitGridObjects(player, searcher, 160.0f);
    for (Creature const* creature : creatures)
        AddCreatureEntry(entries, creature ? creature->GetEntry() : 0);

    // RFC uses a custom level-60 roster; push these templates proactively so
    // nameplates do not remain "Unknown" while the client waits on queries.
    if (player->GetMapId() == 389)
    {
        static constexpr std::array<uint32, 15> RfcEntries =
        {
            11318, 11319, 11320, 11321, 11322, 11323,
            11324, 11517, 11518, 11519, 11520, 43310,
            43311, 43312, 43313
        };

        for (uint32 entry : RfcEntries)
            AddCreatureEntry(entries, entry);
    }
}

void SendItemQueryResponse(Player* player, uint32 itemEntry)
{
    if (!player || !itemEntry)
        return;

    WorldSession* session = player->GetSession();
    if (!session)
        return;

    ItemTemplate const* itemTemplate = sObjectMgr->GetItemTemplate(itemEntry);
    if (!itemTemplate)
        return;

    LocaleConstant const locale = session->GetSessionDbLocaleIndex();
    if (sWorld->getBoolConfig(CONFIG_CACHE_DATA_QUERIES))
        session->SendPacket(&itemTemplate->QueryData[static_cast<uint32>(locale)]);
    else
    {
        WorldPacket response = itemTemplate->BuildQueryData(locale);
        session->SendPacket(&response);
    }
}

void SendCreatureQueryResponse(Player* player, uint32 creatureEntry)
{
    if (!player || !creatureEntry)
        return;

    WorldSession* session = player->GetSession();
    if (!session)
        return;

    CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(creatureEntry);
    if (!creatureTemplate)
        return;

    LocaleConstant const locale = session->GetSessionDbLocaleIndex();
    if (sWorld->getBoolConfig(CONFIG_CACHE_DATA_QUERIES))
        session->SendPacket(&creatureTemplate->QueryData[static_cast<uint32>(locale)]);
    else
    {
        WorldPacket response = creatureTemplate->BuildQueryData(locale);
        session->SendPacket(&response);
    }
}

void WarmClientQueries(Player* player)
{
    if (!player || !player->GetSession())
        return;

    player->GetSession()->SendNameQueryOpcode(player->GetGUID());

    std::set<uint32> itemEntries;
    CollectVisibleItemEntries(player, itemEntries);
    for (uint32 itemEntry : itemEntries)
        SendItemQueryResponse(player, itemEntry);

    std::set<uint32> creatureEntries;
    CollectVisibleCreatureEntries(player, creatureEntries);
    for (uint32 creatureEntry : creatureEntries)
        SendCreatureQueryResponse(player, creatureEntry);
}

class ClientQueryWarmupEvent : public BasicEvent
{
public:
    explicit ClientQueryWarmupEvent(ObjectGuid playerGuid) : _playerGuid(playerGuid) { }

    bool Execute(uint64 /*e_time*/, uint32 /*p_time*/) override
    {
        if (Player* player = ObjectAccessor::FindConnectedPlayer(_playerGuid))
            WarmClientQueries(player);

        return true;
    }

private:
    ObjectGuid _playerGuid;
};

class custom_client_query_warmup_player : public PlayerScript
{
public:
    custom_client_query_warmup_player() : PlayerScript("custom_client_query_warmup_player") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        ::PSXWarmClientQueries(player);
    }

    void OnMapChanged(Player* player) override
    {
        ::PSXWarmClientQueries(player);
    }
};
}

void PSXWarmClientQueries(Player* player)
{
    WarmClientQueries(player);

    if (player)
    {
        player->m_Events.AddEvent(new ClientQueryWarmupEvent(player->GetGUID()), player->m_Events.CalculateTime(Milliseconds(1500)));
        player->m_Events.AddEvent(new ClientQueryWarmupEvent(player->GetGUID()), player->m_Events.CalculateTime(Milliseconds(4000)));
    }
}

void AddSC_custom_client_query_warmup()
{
    new custom_client_query_warmup_player();
}
