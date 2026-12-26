#pragma once
#include <vector>
#include <cstddef>
#include "Components.h"

namespace Zorb::Gameplay
{
    // Item footprint shape

    // rectangular bitmask for item footprint in jigsaw grid
    // coordinates are 0-based x in 0-width, y in 0..height
    struct JigsawItemShape
    {
        int width = 0;
        int height = 0;
        std::vector<bool> cells; // size = width * height, row-major

        bool IsValid() const noexcept
        {
            return width > 0 && height > 0 &&
                static_cast<int>(cells.size()) == width * height;
        }

        bool IsEmpty() const noexcept
        {
            if (!IsValid())
                return true;

            for (bool c : cells)
            {
                if (c)
                    return false;
            }
            return true;
        }

        bool HasCell(int x, int y) const noexcept
        {
            if (!IsValid())
                return false;

            if (x < 0 || y < 0 || x >= width || y >= height)
                return false;

            std::size_t idx = static_cast<std::size_t>(y * width + x);
            return cells[idx];
        }
    };

    // helper to build a solid rectangle of occupied cells
    JigsawItemShape MakeRectShape(int width, int height);

    // 90 clockwise rotation returns empty orinvalid shape if the input shape is invalid
    JigsawItemShape RotateClockwise(const JigsawItemShape& shape);

    // map game item kinds to jigsaw footprint
    // FoodRation / HealthPotion = 1x1
    // WaterBottle = 1x2
    // Sword = 1x3
    // other kinds fallback = 1x1
    JigsawItemShape GetShapeForItemKind(ItemKind kind);

    // helpers for container item kinds:
    // IsBackpackItem: true for backpack item kinds and IsChestRigItem: true for chest-rig item kinds
    bool IsBackpackItem(ItemKind kind);
    bool IsChestRigItem(ItemKind kind);

    // grid and item instances

    struct JigsawGridSlot
    {
        bool occupied = false;
        int  itemIndex = -1; // index into owning containers items vector
    };

    struct JigsawGrid
    {
        int width = 0;
        int height = 0;
        std::vector<JigsawGridSlot> slots;

        bool IsValid() const noexcept
        {
            return width > 0 && height > 0 &&
                static_cast<int>(slots.size()) == width * height;
        }
    };

    struct JigsawItemInstance
    {
        ItemKind        kind{};
        JigsawItemShape shape{};  // footprint in cells
    };

    // create empty grid with all slots free
    JigsawGrid MakeJigsawGrid(int width, int height);

    // check item can be placed in grid at x,y with no overlap or out-of-bounds
    bool CanPlace(const JigsawGrid& grid,
        const JigsawItemInstance& item,
        int x, int y);

    // place itemIndex referring into items into the grid at x,y
    // returns false if placement is invalid or out of range
    bool Place(JigsawGrid& grid,
        const std::vector<JigsawItemInstance>& items,
        int itemIndex,
        int x, int y);

    // remove all cells belonging to itemIndex from the grid
    // safe to call even if itemIndex is out of range
    void Remove(JigsawGrid& grid,
        const std::vector<JigsawItemInstance>& items,
        int itemIndex);

    // scan grid row-major and find the first position item can be placed
    // returns true on success and fills outX/outY
    bool FindFreeSpot(const JigsawGrid& grid,
        const JigsawItemInstance& item,
        int& outX, int& outY);
}