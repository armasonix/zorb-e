#pragma once
#include "Input.h"

namespace Zorb::Input
{
    // wraps input source and sets Pressed flags from held edges
    class EdgeInputSource final : public IInputSource
    {
    public:
        explicit EdgeInputSource(const IInputSource* inner = nullptr) noexcept
            : m_inner(inner)
        {}

        void SetInner(const IInputSource* inner) noexcept
        {
            m_inner = inner;
            m_prevHeld.Reset();
        }

        [[nodiscard]] InputState GetState() const override
        {
            InputState cur{};
            if (!m_inner)
                return cur;

            cur = m_inner->GetState();

            // pressed = rising edge on held
            cur.confirmPressed = cur.confirm && !m_prevHeld.confirm;
            cur.cancelPressed = cur.cancel && !m_prevHeld.cancel;
            cur.attackPressed = cur.attackHeld && !m_prevHeld.attackHeld;

            cur.useConsumablePressed = cur.useConsumable && !m_prevHeld.useConsumable;
            cur.toggleDebugOverlayPressed = cur.toggleDebugOverlay && !m_prevHeld.toggleDebugOverlay;
            cur.toggleSneakPressed = cur.toggleSneak && !m_prevHeld.toggleSneak;

            m_prevHeld = cur;
            return cur;
        }

    private:
        const IInputSource* m_inner = nullptr;

        // must be mutable because GetState() is const
        mutable InputState m_prevHeld{};
    };
}