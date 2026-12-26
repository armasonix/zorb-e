#pragma once
#include <string>

namespace Zorb::Render
{
    struct Color
    {
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;
        float a = 1.0f;

        bool operator==(const Color& other) const = default;

        static Color Black() { return Color{ 0.0f, 0.0f, 0.0f, 1.0f }; }
        static Color White() { return Color{ 1.0f, 1.0f, 1.0f, 1.0f }; }
        static Color Red() { return Color{ 1.0f, 0.0f, 0.0f, 1.0f }; }
        static Color Green() { return Color{ 0.0f, 1.0f, 0.0f, 1.0f }; }
        static Color Blue() { return Color{ 0.0f, 0.0f, 1.0f, 1.0f }; }
    };

    struct RectF
    {
        float x = 0.0f;
        float y = 0.0f;
        float width = 0.0f;
        float height = 0.0f;

        bool operator==(const RectF& other) const = default;
    };

    // abstract interface for 2D rendering backend
    class IRenderBackend
    {
    public:
        virtual ~IRenderBackend() = default;

        // start frame
        virtual void BeginFrame() = 0;

        // clean frame buffer with given color
        virtual void Clear(const Color& color) = 0;

        // draw filled rectangle
        virtual void DrawFilledRect(const RectF& rect, const Color& color) = 0;

        // end frame
        virtual void EndFrame() = 0;

        // draws a line of text in screen coords
        virtual void DrawText(const std::string& text,
            float x,
            float y,
            const Color& color) = 0;

        // textured sprite textureId 0 falls back to filled rect with tint
        virtual void DrawSprite(std::uint32_t textureId,
            const RectF& rect,
            const Color& tint)
        {
            (void)textureId;
            DrawFilledRect(rect, tint);
        }

        // filled ellipse inscribed in rect Default falls back to rectangle
        virtual void DrawFilledCircle(const RectF& rect, const Color& color)
        {
            DrawFilledRect(rect, color);
        }
    };
}