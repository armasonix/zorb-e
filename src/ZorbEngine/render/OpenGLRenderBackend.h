#pragma once
#include "RenderBackend.h"
#include <string>
#include <unordered_map>

struct SDL_Window;

namespace Zorb::Render
{
    class OpenGLRenderBackend : public IRenderBackend
    {
    public:
        explicit OpenGLRenderBackend(SDL_Window* window);
        ~OpenGLRenderBackend() override;

        void BeginFrame() override;
        void Clear(const Color& color) override;
        void DrawFilledRect(const RectF& rect, const Color& color) override;
        void DrawSprite(std::uint32_t textureId,
            const RectF& rect,
            const Color& tint) override;
        void EndFrame() override;
        void DrawText(const std::string& text,
            float x,
            float y,
            const Color& color) override;

    private:
        SDL_Window* m_window = nullptr;

        void InitGlObjects();
        void ShutdownGlObjects();
        void DrawColorRect(const RectF& rect, const Color& color);
    };
}