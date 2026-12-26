#pragma once
#include "Input.h"

// fwd dec to avoid pulling SDL.h
struct SDL_Window;
struct SDL_Renderer;

namespace Zorb::Input
{
    // implementation of IInputSource with SDL2 keyboard
    // default mapping
    // MoveUp = W, arrow up MoveDown S, arrow down MoveLeft  A, arrow left
    // MoveRight = D, arrow right Confirm = Enter Cancel = Escape
    // Attack = Space UseConsumable = F ToggleDebugOverlay = F3
    class SDL2InputSource : public IInputSource
    {
    public:
        SDL2InputSource() = default;

        [[nodiscard]] InputState GetState() const override;
    };
}