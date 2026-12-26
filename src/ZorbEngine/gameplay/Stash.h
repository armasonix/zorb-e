#pragma once
#include <vector>
#include "JigsawInventory.h"

namespace Zorb::Gameplay
{
    // meta-level persistent stash hub storage between raids
    struct StashState
    {
        JigsawGrid                      grid;
        std::vector<JigsawItemInstance> items;
    };

    // initialize stash with an empty grid and no items
    inline void InitializeStash(StashState& stash,
        int width,
        int height)
    {
        stash.grid = MakeJigsawGrid(width, height);
        stash.items.clear();
    }
}