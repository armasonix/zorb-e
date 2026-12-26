#pragma once
#include <cstdint>

namespace Zorb::Input
{
    // game actions that can be mapped to keys/controllers
    enum class GameAction
    {
        MoveUp,
        MoveDown,
        MoveLeft,
        MoveRight,
        Confirm,
        Cancel,
        Attack
    };

    // snapshot of input state on the current frame
    struct InputState
    {
        bool moveUp = false;
        bool moveDown = false;
        bool moveLeft = false;
        bool moveRight = false;
        bool confirm = false;
        bool cancel = false;
        bool attackHeld = false; // held state for attack action

        // use consumables / interact F potion/food/water
        bool useConsumable = false;

        // toggle debug overlay F3
        bool toggleDebugOverlay = false;
        bool openInventory = false;
        bool openQuestJournal = false;
        bool reload = false;

        // hold to sprint Shift, toggle to sneak Ctrl
        bool sprint = false;
        bool toggleSneak = false;

        // hold-to-aim modifier ALT
        bool aimHeld = false;

        bool selectPrimaryWeapon = false;   // key 1
        bool selectSecondaryWeapon = false; // key 2
        bool selectMeleeWeapon = false;     // key 3

        // pressed
        bool confirmPressed = false;
        bool cancelPressed = false;
        bool attackPressed = false;
        bool useConsumablePressed = false;
        bool toggleDebugOverlayPressed = false;
        bool toggleSneakPressed = false;

        void Reset() noexcept
        {
            moveUp = false;
            moveDown = false;
            moveLeft = false;
            moveRight = false;
            confirm = false;
            cancel = false;
            attackHeld = false;
            useConsumable = false;
            toggleDebugOverlay = false;
            openInventory = false;
            openQuestJournal = false;
            reload = false;
            sprint = false;
            toggleSneak = false;
            aimHeld = false;

            selectPrimaryWeapon = false;
            selectSecondaryWeapon = false;
            selectMeleeWeapon = false;

            confirmPressed = false;
            cancelPressed = false;
            attackPressed = false;
            useConsumablePressed = false;
            toggleDebugOverlayPressed = false;
            toggleSneakPressed = false;
        }

        bool operator==(const InputState& other) const = default;
    };

    // input source keyboard, gamepad
    class IInputSource
    {
    public:
        virtual ~IInputSource() = default;

        // returns current input state
        [[nodiscard]] virtual InputState GetState() const = 0;
    };
}