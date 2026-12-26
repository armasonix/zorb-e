#include "pch.h"
#include "HubTradersRoster.h"

namespace Zorb::Gameplay
{
    namespace
    {
        NpcIdentity MakeHubTrader(NpcId id, const char* name) noexcept
        {
            NpcIdentity trader{};
            trader.id = id;
            trader.domain = NpcDomain::Hub;
            trader.roleFlags = ToNpcRoleFlagsValue(NpcRoleFlags::Trader);
            trader.displayName = name ? name : "";
            return trader;
        }
    }

    std::vector<NpcIdentity> BuildHubTradersRoster()
    {
        std::vector<NpcIdentity> traders;
        traders.reserve(3);

        traders.push_back(MakeHubTrader(2001, "Mira"));
        traders.push_back(MakeHubTrader(2002, "Rook"));
        traders.push_back(MakeHubTrader(2003, "Vasil"));

        return traders;
    }
}