#include "pch.h"
#include "SDL2RenderBackend.h"
#include "core/Logger.h"
#include <SDL.h>
#include <SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>

namespace Zorb::Render
{
    namespace
    {
        Uint8 ToByte(float v)
        {
            int iv = static_cast<int>(v * 255.0f + 0.5f);
            if (iv < 0)   iv = 0;
            if (iv > 255) iv = 255;
            return static_cast<Uint8>(iv);
        }

        void SetRenderColor(SDL_Renderer* renderer, const Color& color)
        {
            SDL_SetRenderDrawColor(
                renderer,
                ToByte(color.r),
                ToByte(color.g),
                ToByte(color.b),
                ToByte(color.a)
            );
        }

        // path to debug font for overlay
        constexpr const char* kDebugFontPath = "../../resources/assets/fonts/DebugMono.ttf";
        constexpr int         kDebugFontSize = 14;
    }

    SDL2RenderBackend::SDL2RenderBackend(SDL_Window* window)
    {
        if (!window)
        {
            throw std::invalid_argument("SDL2RenderBackend requires non-null SDL_Window*");
        }

        m_renderer = SDL_CreateRenderer(
            window,
            -1,
            SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
        );

        if (!m_renderer)
        {
            throw std::runtime_error(std::string("SDL_CreateRenderer failed: ") + SDL_GetError());
        }

        SDL_SetRenderDrawBlendMode(m_renderer, SDL_BLENDMODE_BLEND);

        // debug text rendering for overlay
        InitializeTextRendering();
    }

    SDL2RenderBackend::~SDL2RenderBackend()
    {
        ShutdownTextRendering();

        if (m_renderer)
        {
            SDL_DestroyRenderer(m_renderer);
            m_renderer = nullptr;
        }
    }

    void SDL2RenderBackend::BeginFrame()
    {
        // BeginFrame exists for API symmetry
    }

    void SDL2RenderBackend::Clear(const Color& color)
    {
        if (!m_renderer)
            return;

        SetRenderColor(m_renderer, color);
        SDL_RenderClear(m_renderer);
    }

    void SDL2RenderBackend::DrawFilledRect(const RectF& rect, const Color& color)
    {
        if (!m_renderer)
            return;

        SetRenderColor(m_renderer, color);

        SDL_Rect r;
        r.x = static_cast<int>(rect.x + 0.5f);
        r.y = static_cast<int>(rect.y + 0.5f);
        r.w = static_cast<int>(rect.width + 0.5f);
        r.h = static_cast<int>(rect.height + 0.5f);

        SDL_RenderFillRect(m_renderer, &r);
    }

    void SDL2RenderBackend::DrawFilledCircle(const RectF& rect, const Color& color)
    {
        if (!m_renderer || rect.width <= 0.0f || rect.height <= 0.0f)
            return;

        SetRenderColor(m_renderer, color);
        const float cx = rect.x + rect.width * 0.5f;
        const float cy = rect.y + rect.height * 0.5f;
        const float rx = rect.width * 0.5f;
        const float ry = rect.height * 0.5f;
        const int steps = 18;
        for (int y = -steps; y <= steps; ++y)
        {
            const float ny = static_cast<float>(y) / static_cast<float>(steps);
            const float span = std::sqrt(std::max(0.0f, 1.0f - ny * ny));
            SDL_Rect line;
            line.x = static_cast<int>(cx - rx * span + 0.5f);
            line.y = static_cast<int>(cy + ry * ny + 0.5f);
            line.w = std::max(1, static_cast<int>(rx * span * 2.0f + 0.5f));
            line.h = std::max(1, static_cast<int>(ry / static_cast<float>(steps) + 0.5f));
            SDL_RenderFillRect(m_renderer, &line);
        }
    }

    void SDL2RenderBackend::EndFrame()
    {
        if (!m_renderer)
            return;

        SDL_RenderPresent(m_renderer);
    }

    void SDL2RenderBackend::InitializeTextRendering()
    {
        // try to initialize SDL_ttf if it not initialized yet
        if (TTF_WasInit() == 0)
        {
            if (TTF_Init() != 0)
            {
                Zorb::Core::ReportCritical(
                    std::string("TTF_Init failed: ") + TTF_GetError()
                    + "; continuing without text");
                m_ttfInitialized = false;
                m_textRenderingAvailable = false;
                return;
            }
            m_ttfInitialized = true;
        }
        else
        {
            m_ttfInitialized = false;
        }

        // open debug font
        m_debugFont = TTF_OpenFont(kDebugFontPath, kDebugFontSize);
        if (!m_debugFont)
        {
            Zorb::Core::ReportCritical(
                std::string("TTF_OpenFont('") + kDebugFontPath + "', "
                + std::to_string(kDebugFontSize) + ") failed: " + TTF_GetError()
                + "; continuing without text");
            m_textRenderingAvailable = false;
            return;
        }

        Zorb::Core::LogInfo(
            std::string("TTF_OpenFont('") + kDebugFontPath + "', "
            + std::to_string(kDebugFontSize) + ") OK");
        m_textRenderingAvailable = true;
    }

    std::string SDL2RenderBackend::MakeTextCacheKey(
        const std::string& text,
        const Color& color)
    {
        char prefix[16];
        std::snprintf(prefix, sizeof(prefix), "%02x%02x%02x%02x:",
            ToByte(color.r),
            ToByte(color.g),
            ToByte(color.b),
            ToByte(color.a));
        return std::string(prefix) + text;
    }

    void SDL2RenderBackend::ClearTextCache()
    {
        for (auto& entry : m_textCache)
        {
            if (entry.second.texture)
            {
                SDL_DestroyTexture(entry.second.texture);
            }
        }
        m_textCache.clear();
    }

    void SDL2RenderBackend::ShutdownTextRendering()
    {
        ClearTextCache();

        if (m_debugFont)
        {
            TTF_CloseFont(m_debugFont);
            m_debugFont = nullptr;
        }

        // only call TTF_Quit if were ones who called TTF_Init
        if (m_ttfInitialized)
        {
            TTF_Quit();
            m_ttfInitialized = false;
        }

        m_textRenderingAvailable = false;
    }

    void SDL2RenderBackend::DrawText(const std::string& text,
        float x,
        float y,
        const Color& color)
    {
        if (!m_renderer)
            return;

        if (!m_textRenderingAvailable || !m_debugFont)
            return;

        if (text.empty())
            return;

        const std::string cacheKey = MakeTextCacheKey(text, color);
        CachedText* cached = nullptr;
        auto found = m_textCache.find(cacheKey);
        if (found != m_textCache.end())
        {
            cached = &found->second;
        }
        else
        {
            SDL_Color fg;
            fg.r = ToByte(color.r);
            fg.g = ToByte(color.g);
            fg.b = ToByte(color.b);
            fg.a = ToByte(color.a);

            SDL_Surface* surface = TTF_RenderUTF8_Blended(m_debugFont, text.c_str(), fg);
            if (!surface)
                return;

            SDL_Texture* texture = SDL_CreateTextureFromSurface(m_renderer, surface);
            const int tw = surface->w;
            const int th = surface->h;
            SDL_FreeSurface(surface);

            if (!texture)
                return;

            CachedText entry;
            entry.texture = texture;
            entry.w = tw;
            entry.h = th;
            auto inserted = m_textCache.emplace(cacheKey, entry);
            cached = &inserted.first->second;
        }

        if (!cached || !cached->texture)
            return;

        SDL_Rect dst;
        dst.x = static_cast<int>(x + 0.5f);
        dst.y = static_cast<int>(y + 0.5f);
        dst.w = cached->w;
        dst.h = cached->h;

        SDL_RenderCopy(m_renderer, cached->texture, nullptr, &dst);
    }
}