#include "GameObjectAI.h"
#include "GameObject.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "WorldSession.h"

namespace
{
struct PortalDestination
{
    uint32 Entry;
    char const* Name;
    uint32 Map;
    float X;
    float Y;
    float Z;
    float O;
};

constexpr uint32 GoPortalStartingZone = 244609;
constexpr uint32 GoPortalTrainingHall = 244610;
constexpr uint32 GoPortalRagefireChasm = 244611;
constexpr uint32 RagefireChasmMap = 389;
constexpr float RagefireChasmX = 2.144678f;
constexpr float RagefireChasmY = -16.337450f;
constexpr float RagefireChasmZ = -18.181616f;
constexpr float RagefireChasmO = 4.728135f;

PortalDestination const PortalDestinations[] =
{
    { GoPortalStartingZone, "Starting Zone", 0, -8225.103516f, -138.197281f, 235.701996f, 2.035296f },
    { GoPortalTrainingHall, "Training Hall", 1, 2179.575200f, -5238.505400f, 251.285490f, 2.397760f },
    { GoPortalRagefireChasm, "Ragefire Chasm", RagefireChasmMap, RagefireChasmX, RagefireChasmY, RagefireChasmZ, RagefireChasmO }
};

PortalDestination const* GetDestination(uint32 entry)
{
    for (PortalDestination const& destination : PortalDestinations)
        if (destination.Entry == entry)
            return &destination;

    return nullptr;
}
}

class go_private_server_x_travel_portal : public GameObjectScript
{
public:
    go_private_server_x_travel_portal() : GameObjectScript("go_private_server_x_travel_portal") { }

    struct go_private_server_x_travel_portalAI : public GameObjectAI
    {
        go_private_server_x_travel_portalAI(GameObject* go) : GameObjectAI(go) { }

        bool OnGossipHello(Player* player) override
        {
            if (!player)
                return true;

            PortalDestination const* destination = GetDestination(me->GetEntry());
            if (!destination)
            {
                player->GetSession()->SendNotification("This portal has no destination configured.");
                return true;
            }

            if (me->GetEntry() == GoPortalRagefireChasm)
                player->GetSession()->SendNotification("Entering Ragefire Chasm. New players should save a role at the Queue Steward first.");

            if (!player->TeleportTo(destination->Map, destination->X, destination->Y, destination->Z, destination->O, TELE_REVIVE_AT_TELEPORT))
                player->GetSession()->SendNotification("The portal to %s failed. Please report this portal.", destination->Name);

            return true;
        }
    };

    GameObjectAI* GetAI(GameObject* go) const override
    {
        return new go_private_server_x_travel_portalAI(go);
    }
};

void AddSC_custom_travel_portals()
{
    new go_private_server_x_travel_portal();
}
