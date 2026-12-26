#include "pch.h"
#include "JigsawInventory.h"

namespace Zorb::Gameplay
{
    // shapes

    JigsawItemShape MakeRectShape(int width, int height)
    {
        JigsawItemShape shape;
        if (width <= 0 || height <= 0)
            return shape;

        shape.width = width;
        shape.height = height;
        shape.cells.assign(static_cast<std::size_t>(width * height), true);
        return shape;
    }

    JigsawItemShape RotateClockwise(const JigsawItemShape& shape)
    {
        if (!shape.IsValid())
        {
            return JigsawItemShape{};
        }

        const int oldW = shape.width;
        const int oldH = shape.height;

        JigsawItemShape rotated;
        rotated.width = oldH; // swapped
        rotated.height = oldW;
        rotated.cells.assign(
            static_cast<std::size_t>(rotated.width * rotated.height), false);

        // x,y -> x2,y2 90 clockwise
        // row, col -> row = col, col = H-1-row
        // => x,y -> x2 = H - 1 - y, y2 = x
        for (int y = 0; y < oldH; ++y)
        {
            for (int x = 0; x < oldW; ++x)
            {
                if (!shape.HasCell(x, y))
                    continue;

                const int x2 = oldH - 1 - y;
                const int y2 = x;

                const std::size_t idx =
                    static_cast<std::size_t>(y2 * rotated.width + x2);

                rotated.cells[idx] = true;
            }
        }

        return rotated;
    }

    JigsawItemShape GetShapeForItemKind(ItemKind kind)
    {
        switch (kind)
        {
        case ItemKind::FoodRation:
        case ItemKind::HealthPotion:
            // 1x1 items
            return MakeRectShape(1, 1);

        case ItemKind::WaterBottle:
            // bottle 1x2
            return MakeRectShape(1, 2);

        case ItemKind::Sword:
            // long weapon 1x3
            return MakeRectShape(1, 3);

        case ItemKind::Colt1911:
            return MakeRectShape(1, 2);

        case ItemKind::AK47:
            return MakeRectShape(2, 5);

        case ItemKind::DoorKey:
        case ItemKind::ExitKey:
        case ItemKind::Artifact:
        case ItemKind::Ammo_9mm:
        case ItemKind::Bandage:
        case ItemKind::Antidote:
            return MakeRectShape(1, 1);

        case ItemKind::ArmorHelmet:
        case ItemKind::ArmorBoots:
            return MakeRectShape(2, 2);
        case ItemKind::ArmorVest:
        case ItemKind::ArmorPants:
            return MakeRectShape(2, 3);
        case ItemKind::ArmorGloves:
            return MakeRectShape(1, 2);

        default:
            return MakeRectShape(1, 1);
        }
    }

    bool IsBackpackItem(ItemKind kind)
    {
        switch (kind)
        {
        case ItemKind::Backpack_3x3:
        case ItemKind::Backpack_5x5:
        case ItemKind::Backpack_7x7:
            return true;
        default:
            return false;
        }
    }

    bool IsChestRigItem(ItemKind kind)
    {
        switch (kind)
        {
        case ItemKind::ChestRig_Small:
        case ItemKind::ChestRig_Medium:
        case ItemKind::ChestRig_Large:
            return true;
        default:
            return false;
        }
    }

    // grid and placement

    namespace
    {
        inline bool InBounds(const JigsawGrid& grid, int x, int y) noexcept
        {
            return x >= 0 && y >= 0 &&
                x < grid.width && y < grid.height;
        }

        inline std::size_t SlotIndex(const JigsawGrid& grid, int x, int y) noexcept
        {
            return static_cast<std::size_t>(y * grid.width + x);
        }
    }

    JigsawGrid MakeJigsawGrid(int width, int height)
    {
        JigsawGrid grid;
        if (width <= 0 || height <= 0)
            return grid;

        grid.width = width;
        grid.height = height;

        grid.slots.assign(
            static_cast<std::size_t>(width * height),
            JigsawGridSlot{ false, -1 });

        return grid;
    }

    bool CanPlace(const JigsawGrid& grid,
        const JigsawItemInstance& item,
        int x, int y)
    {
        if (!grid.IsValid())
            return false;

        if (!item.shape.IsValid() || item.shape.IsEmpty())
            return false;

        for (int dy = 0; dy < item.shape.height; ++dy)
        {
            for (int dx = 0; dx < item.shape.width; ++dx)
            {
                if (!item.shape.HasCell(dx, dy))
                    continue;

                const int gx = x + dx;
                const int gy = y + dy;

                if (!InBounds(grid, gx, gy))
                    return false;

                const auto& slot =
                    grid.slots[SlotIndex(grid, gx, gy)];

                if (slot.occupied)
                    return false;
            }
        }

        return true;
    }

    bool Place(JigsawGrid& grid,
        const std::vector<JigsawItemInstance>& items,
        int itemIndex,
        int x, int y)
    {
        if (!grid.IsValid())
            return false;

        if (itemIndex < 0 ||
            itemIndex >= static_cast<int>(items.size()))
        {
            return false;
        }

        const JigsawItemInstance& item =
            items[static_cast<std::size_t>(itemIndex)];

        if (!CanPlace(grid, item, x, y))
            return false;

        for (int dy = 0; dy < item.shape.height; ++dy)
        {
            for (int dx = 0; dx < item.shape.width; ++dx)
            {
                if (!item.shape.HasCell(dx, dy))
                    continue;

                const int gx = x + dx;
                const int gy = y + dy;

                auto& slot = grid.slots[SlotIndex(grid, gx, gy)];
                slot.occupied = true;
                slot.itemIndex = itemIndex;
            }
        }

        return true;
    }

    void Remove(JigsawGrid& grid,
        const std::vector<JigsawItemInstance>& /*items*/,
        int itemIndex)
    {
        if (!grid.IsValid())
            return;

        if (itemIndex < 0)
            return;

        for (auto& slot : grid.slots)
        {
            if (slot.occupied && slot.itemIndex == itemIndex)
            {
                slot.occupied = false;
                slot.itemIndex = -1;
            }
        }
    }

    bool FindFreeSpot(const JigsawGrid& grid,
        const JigsawItemInstance& item,
        int& outX, int& outY)
    {
        outX = -1;
        outY = -1;

        if (!grid.IsValid())
            return false;

        if (!item.shape.IsValid() || item.shape.IsEmpty())
            return false;

        for (int y = 0; y < grid.height; ++y)
        {
            for (int x = 0; x < grid.width; ++x)
            {
                if (CanPlace(grid, item, x, y))
                {
                    outX = x;
                    outY = y;
                    return true;
                }
            }
        }

        return false;
    }
}