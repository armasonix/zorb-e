#pragma once
#include <cstdint>

namespace Zorb::Gameplay
{
    enum class RenderLayer : std::uint8_t
    {
        Background = 0,
        LowObject = 1,
        Character = 2,
        TallObject = 3,
        Effect = 4,
        UiOverlay = 5
    };

    struct SpriteAppearance
    {
        float tintR = 1.0f;
        float tintG = 1.0f;
        float tintB = 1.0f;
        float tintA = 1.0f;
        RenderLayer layer = RenderLayer::Character;
        float sortFootY = 0.0f;
        float scale = 1.0f;
        std::uint32_t textureId = 0;
        bool visible = true;
        bool round = false;
    };

    inline SpriteAppearance MakeSpriteTint(float r, float g, float b, float a,
        RenderLayer layer,
        float footY) noexcept
    {
        SpriteAppearance ap{};
        ap.tintR = r;
        ap.tintG = g;
        ap.tintB = b;
        ap.tintA = a;
        ap.layer = layer;
        ap.sortFootY = footY;
        return ap;
    }
}