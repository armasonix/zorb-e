#pragma once
#include "gameplay/Components.h"

namespace Zorb::Gameplay
{
    // runtime bundle for the players RPG state
    // attributes progression owned perks
    struct RpgStateBundle
    {
        RpgAttributes attributes;
        RpgProgression progression;
        OwnedPerks ownedPerks;
    };
}