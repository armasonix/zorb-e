#pragma once

namespace Zorb::Gameplay
{
    /// progression state for dungeon levels
    struct LevelProgressionState
    {
        int  currentDepth = 1;       // current dungeon depth / floor 1-based
        bool advanceRequested = false; // set to true if player reaches exit

        bool operator==(const LevelProgressionState& other) const = default;
    };
}