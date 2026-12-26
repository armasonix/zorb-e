#pragma once
#include "Components.h"
#include "SpriteAppearance.h"

namespace Zorb::Gameplay
{
    SpriteAppearance AppearanceForPlayer(float footY) noexcept;
    SpriteAppearance AppearanceForEnemy(float footY) noexcept;
    SpriteAppearance AppearanceForDead(float footY) noexcept;
    SpriteAppearance AppearanceForGroundItem(ItemKind kind, float footY) noexcept;
}