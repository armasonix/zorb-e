#pragma once

namespace Zorb::Gameplay
{
    // forward declarations for real engine types
    struct OwnedPerks;
    struct PerkDatabase;

    /// analysis of modifiers for raid dice rolls 2d20
    /// keeps contribution from character perks and from item perks
    struct RaidDiceModifierBreakdown
    {
        int fromCharacterPerks = 0; // total modifier from character perks
        int fromItemPerks = 0; // total modifier from item perks

        int Total() const noexcept
        {
            return fromCharacterPerks + fromItemPerks;
        }
    };

    // requirements
    //  TOwnedPerks has: std::vector<IdType> owned
    //  TPerkDb has const Def* Find(id) with int raidDiceDelta
    template <typename TOwnedPerks, typename TPerkDb>
    RaidDiceModifierBreakdown ComputeRaidDiceModifierBreakdown(
        const TOwnedPerks* characterPerks,
        const TOwnedPerks* itemPerks,
        const TPerkDb& perkDb)
    {
        auto accumulate = [&perkDb](const TOwnedPerks* perks) -> int
            {
                if (!perks)
                    return 0;

                int sum = 0;
                for (auto id : perks->owned)
                {
                    const auto* def = perkDb.Find(id);
                    if (!def)
                        continue;

                    sum += def->raidDiceDelta;
                }
                return sum;
            };

        RaidDiceModifierBreakdown result{};
        result.fromCharacterPerks = accumulate(characterPerks);
        result.fromItemPerks = accumulate(itemPerks);
        return result;
    }

    // engine overload for Gameplay::OwnedPerks + PerkDatabase
    // impementation in RaidDiceModifiers.cpp
    RaidDiceModifierBreakdown ComputeRaidDiceModifierBreakdown(
        const OwnedPerks* characterPerks,
        const OwnedPerks* itemPerks,
        const PerkDatabase& perkDb);
} // namespace Zorb::Gameplay