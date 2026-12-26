#pragma once
#include "RenderBackend.h"
#include <string>
#include <unordered_map>

// fwd dec to avoid pulling SDL.h
struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;

// fwd dec for SDL_ttf font type
struct TTF_Font;

namespace Zorb::Render
{
    // implement IRenderBackend on SDL2
    class SDL2RenderBackend : public IRenderBackend
    {
    public:
        // creates SDL_Renderer for the specified window
        // window must be valid SDL_Window*
        explicit SDL2RenderBackend(SDL_Window* window);
        ~SDL2RenderBackend() override;

        void BeginFrame() override;
        void Clear(const Color& color) override;
        void DrawFilledRect(const RectF& rect, const Color& color) override;
        void DrawFilledCircle(const RectF& rect, const Color& color) override;
        void EndFrame() override;

        void DrawText(const std::string& text,
            float x,
            float y,
            const Color& color) override;

        // access to native renderer for integration/testing
        SDL_Renderer* GetNativeRenderer() const noexcept { return m_renderer; }

    private:
        SDL_Renderer* m_renderer = nullptr;

        // text rendering bits SDL_ttf, Debug Overlay
        TTF_Font* m_debugFont = nullptr;
        bool      m_ttfInitialized = false;
        bool      m_textRenderingAvailable = false;

        struct CachedText
        {
            SDL_Texture* texture = nullptr;
            int w = 0;
            int h = 0;
        };

        std::unordered_map<std::string, CachedText> m_textCache;

        void InitializeTextRendering();
        void ShutdownTextRendering();
        void ClearTextCache();

        [[nodiscard]] static std::string MakeTextCacheKey(
            const std::string& text,
            const Color& color);
    };
}