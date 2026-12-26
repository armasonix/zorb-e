#include "pch.h"
#include "SpriteAppearanceSetup.h"

namespace Zorb::Gameplay
{
    SpriteAppearance AppearanceForPlayer(float footY) noexcept
    {
        return MakeSpriteTint(0.0f, 0.0f, 1.0f, 1.0f, RenderLayer::Character, footY);
    }

    SpriteAppearance AppearanceForEnemy(float footY) noexcept
    {
        return MakeSpriteTint(1.0f, 0.0f, 0.0f, 1.0f, RenderLayer::Character, footY);
    }

    SpriteAppearance AppearanceForDead(float footY) noexcept
    {
        return MakeSpriteTint(0.4f, 0.4f, 0.4f, 1.0f, RenderLayer::LowObject, footY);
    }

    SpriteAppearance AppearanceForGroundItem(ItemKind kind, float footY) noexcept
    {
        switch (kind)
        {
        case ItemKind::HealthPotion:
            return MakeSpriteTint(0.0f, 1.0f, 1.0f, 1.0f, RenderLayer::LowObject, footY);
        case ItemKind::Sword:
            return MakeSpriteTint(1.0f, 1.0f, 0.0f, 1.0f, RenderLayer::LowObject, footY);
        case ItemKind::FoodRation:
            return MakeSpriteTint(1.0f, 0.6f, 0.2f, 1.0f, RenderLayer::LowObject, footY);
        case ItemKind::WaterBottle:
            return MakeSpriteTint(0.2f, 0.6f, 1.0f, 1.0f, RenderLayer::LowObject, footY);
        case ItemKind::DoorKey:
        {
            SpriteAppearance key = MakeSpriteTint(0.95f, 0.78f, 0.15f, 1.0f, RenderLayer::LowObject, footY);
            key.round = true;
            return key;
        }
        case ItemKind::ExitKey:
        {
            SpriteAppearance key = MakeSpriteTint(0.95f, 0.2f, 0.2f, 1.0f, RenderLayer::LowObject, footY);
            key.round = true;
            return key;
        }
        case ItemKind::Artifact:
        {
            SpriteAppearance artifact = MakeSpriteTint(0.75f, 0.2f, 0.95f, 1.0f, RenderLayer::LowObject, footY);
            artifact.round = true;
            artifact.scale = 0.7f;
            return artifact;
        }
        case ItemKind::ArmorHelmet:
        case ItemKind::ArmorVest:
        case ItemKind::ArmorGloves:
        case ItemKind::ArmorPants:
        case ItemKind::ArmorBoots:
            return MakeSpriteTint(0.45f, 0.55f, 0.7f, 1.0f, RenderLayer::LowObject, footY);
        case ItemKind::Ammo_9mm:
            return MakeSpriteTint(0.75f, 0.75f, 0.8f, 1.0f, RenderLayer::LowObject, footY);
        case ItemKind::Backpack_3x3:
        case ItemKind::Backpack_5x5:
        case ItemKind::Backpack_7x7:
        {
            SpriteAppearance pack = MakeSpriteTint(0.62f, 0.2f, 0.95f, 1.0f, RenderLayer::LowObject, footY);
            pack.round = true;
            return pack;
        }
        default:
            return MakeSpriteTint(1.0f, 1.0f, 1.0f, 1.0f, RenderLayer::LowObject, footY);
        }
    }
}