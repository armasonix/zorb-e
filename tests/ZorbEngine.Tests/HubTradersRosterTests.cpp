#include "pch.h"
#include "Gameplay/Components.h"
#include "Gameplay/HubTradersRoster.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(HubTradersRosterTests, BuildHubTradersRoster_ReturnsStableIdsAndTraderRole)
{
    const std::vector<NpcIdentity> traders = BuildHubTradersRoster();

    ASSERT_EQ(3u, traders.size());

    const NpcId expectedIds[] = { 2001, 2002, 2003 };

    for (std::size_t i = 0; i < traders.size(); ++i)
    {
        const NpcIdentity& trader = traders[i];
        EXPECT_EQ(expectedIds[i], trader.id);
        EXPECT_EQ(NpcDomain::Hub, trader.domain);
        EXPECT_TRUE(HasNpcRole(trader.roleFlags, NpcRoleFlags::Trader));
    }
}