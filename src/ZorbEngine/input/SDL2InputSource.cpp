#include "pch.h"
#include "SDL2InputSource.h"
#include <SDL.h>

namespace Zorb::Input
{
    namespace
    {
        inline bool IsKeyDown(const Uint8* keyboardState, SDL_Scancode scancode)
        {
            return keyboardState[scancode] != 0;
        }
    }

    InputState SDL2InputSource::GetState() const
    {
        int numKeys = 0;
        const Uint8* keyboard = SDL_GetKeyboardState(&numKeys);
        (void)numKeys; // not used atm

        InputState state{};

        // locomotion
        state.moveUp =
            IsKeyDown(keyboard, SDL_SCANCODE_W) ||
            IsKeyDown(keyboard, SDL_SCANCODE_UP);

        state.moveDown =
            IsKeyDown(keyboard, SDL_SCANCODE_S) ||
            IsKeyDown(keyboard, SDL_SCANCODE_DOWN);

        state.moveLeft =
            IsKeyDown(keyboard, SDL_SCANCODE_A) ||
            IsKeyDown(keyboard, SDL_SCANCODE_LEFT);

        state.moveRight =
            IsKeyDown(keyboard, SDL_SCANCODE_D) ||
            IsKeyDown(keyboard, SDL_SCANCODE_RIGHT);

        // confirmation/action
        state.confirm =
            IsKeyDown(keyboard, SDL_SCANCODE_RETURN) ||
            IsKeyDown(keyboard, SDL_SCANCODE_KP_ENTER);

        // cancel
        state.cancel =
            IsKeyDown(keyboard, SDL_SCANCODE_ESCAPE);

        state.attackHeld =
            IsKeyDown(keyboard, SDL_SCANCODE_SPACE);

        // use consumables / interact F
        state.useConsumable =
            IsKeyDown(keyboard, SDL_SCANCODE_F);

        // toggle debug overlay F3
        state.toggleDebugOverlay =
            IsKeyDown(keyboard, SDL_SCANCODE_F3);

        state.openInventory = IsKeyDown(keyboard, SDL_SCANCODE_I);
        state.openQuestJournal = IsKeyDown(keyboard, SDL_SCANCODE_J);
        state.reload = IsKeyDown(keyboard, SDL_SCANCODE_R);

        // weapon slot select 1/2/3
        state.selectPrimaryWeapon =
            IsKeyDown(keyboard, SDL_SCANCODE_1);

        state.selectSecondaryWeapon =
            IsKeyDown(keyboard, SDL_SCANCODE_2);

        state.selectMeleeWeapon =
            IsKeyDown(keyboard, SDL_SCANCODE_3);

        // locomotion modifiers sprint = hold Shift toggleSneak press Ctrl to toggle sneak mode in game
        state.sprint =
            IsKeyDown(keyboard, SDL_SCANCODE_LSHIFT) ||
            IsKeyDown(keyboard, SDL_SCANCODE_RSHIFT);

        state.toggleSneak =
            IsKeyDown(keyboard, SDL_SCANCODE_LCTRL) ||
            IsKeyDown(keyboard, SDL_SCANCODE_RCTRL);

        // aim modifier hold ALT
        state.aimHeld =
            IsKeyDown(keyboard, SDL_SCANCODE_LALT) ||
            IsKeyDown(keyboard, SDL_SCANCODE_RALT);

        return state;
    }
}