#pragma once
#include <vector>
#include <string>
#include "Components.h"

namespace Zorb::Gameplay
{
    // static definition of perk in perk tree
    struct PerkDefinition
    {
        PerkId                   id;
        const char* name = nullptr;
        const char* description = nullptr;
        int                      requiredLevel = 1;
        int                      perkPointCost = 1;
        std::vector<PerkId>      prerequisites;

        int                      raidDiceDelta = 0;
    };

    inline const std::vector<PerkDefinition>& GetAllPerkDefinitions() noexcept
    {
        static const std::vector<PerkDefinition> kPerks = {
            // Strong Back carry capacity boost no raid dice effect
            PerkDefinition
            {
                PerkId::StrongBack,
                "Strong Back",
                "Increases carry capacity.",
                1,       // requiredLevel
                1,       // perkPointCost
                {},      // prerequisites
                0        // raidDiceDelta
            },

            // Brutal Strikes damage boost neutral for dice
            PerkDefinition
            {
                PerkId::BrutalStrikes,
                "Brutal Strikes",
                "Increases melee damage.",
                2,       // requiredLevel
                1,       // perkPointCost
                {},      // prerequisites
                0        // raidDiceDelta
            },

            // Quick Reflexes slightly improve scenario +1 to total 2d20
            PerkDefinition
            {
                PerkId::QuickReflexes,
                "Quick Reflexes",
                "Improves evasion against attacks.",
                2,       // requiredLevel
                1,       // perkPointCost
                {},      // prerequisites
                +1       // raidDiceDelta
            },

            // Deadly Precision improve scenario +2 to the 2d20 total
            PerkDefinition
            {
                PerkId::DeadlyPrecision,
                "Deadly Precision",
                "Increases critical chance and critical damage.",
                3,                       // requiredLevel
                1,                       // perkPointCost
                { PerkId::QuickReflexes }, // prerequisites
                +2                      // raidDiceDelta
            }
        };

        return kPerks;
    }

    // find perk definition by id. Returns nullptr if not found
    inline const PerkDefinition* FindPerkDefinition(PerkId id) noexcept
    {
        const auto& defs = GetAllPerkDefinitions();
        for (const auto& def : defs)
        {
            if (def.id == id)
                return &def;
        }
        return nullptr;
    }

    struct PerkDatabase
    {
        const PerkDefinition* Find(PerkId id) const noexcept
        {
            return FindPerkDefinition(id);
        }
    };

    // checks player meets level and prerequisite-perk requirements
    // to unlock a given perk definition
    inline bool ArePrerequisitesMet(const OwnedPerks& owned,
        const PerkDefinition& def,
        const RpgProgression& prog) noexcept
    {
        if (prog.level < def.requiredLevel)
            return false;

        for (PerkId prereq : def.prerequisites)
        {
            if (!owned.HasPerk(prereq))
                return false;
        }

        return true;
    }
}