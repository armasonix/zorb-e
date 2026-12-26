#include "pch.h"
#include "RaidDiceModifiers.h"
#include "Components.h"
#include "PerkTree.h"

namespace Zorb::Gameplay
{
    RaidDiceModifierBreakdown ComputeRaidDiceModifierBreakdown(
        const OwnedPerks* characterPerks,
        const OwnedPerks* itemPerks,
        const PerkDatabase& perkDb)
    {
        auto accumulate = [&perkDb](const OwnedPerks* perks) -> int
            {
                if (!perks)
                    return 0;

                int sum = 0;
                for (PerkId id : perks->unlocked)
                {
                    const PerkDefinition* def = perkDb.Find(id);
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
}