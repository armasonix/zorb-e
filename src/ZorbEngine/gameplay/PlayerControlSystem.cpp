#include "pch.h"
#include "PlayerControlSystem.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;
    using Zorb::Input::InputState;
    using Zorb::Input::IInputSource;

    namespace
    {
        static bool TryDeriveAimDirFromMovement(const InputState& state, CardinalDirection& outDir) noexcept
        {
            // deterministic priority Up, Down, Left, Right
            if (state.moveUp) { outDir = CardinalDirection::Up; return true; }
            if (state.moveDown) { outDir = CardinalDirection::Down; return true; }
            if (state.moveLeft) { outDir = CardinalDirection::Left; return true; }
            if (state.moveRight) { outDir = CardinalDirection::Right; return true; }
            return false;
        }
    }

    PlayerControlSystem::PlayerControlSystem(float moveSpeed)
        : m_moveSpeed(moveSpeed)
    {
    }

    void PlayerControlSystem::SetInputSource(IInputSource* source) noexcept
    {
        m_inputSource = source;
    }

    void PlayerControlSystem::RegisterPlayer(EntityId id)
    {
        m_players.push_back(id);
    }

    void PlayerControlSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        if (!m_inputSource)
            return;

        InputState state = m_inputSource->GetState();

        // locomotion mode walk / sprint / sneak 
        // Ctrl acts as a toggle for sneak Shift is a hold-to-sprint modifier
        {
            const bool toggleNow = state.toggleSneak;

            // prefer pressed if input source
            const bool edgeFromPressed = state.toggleSneakPressed;
            const bool edgeFromHeld = toggleNow && !m_prevToggleSneak;
            const bool edge = edgeFromPressed || edgeFromHeld;

            m_prevToggleSneak = toggleNow;

            if (edge)
            {
                m_sneakEnabled = !m_sneakEnabled;
            }
        }

        // sprinting is disabled while sneaking
        const bool sprinting = state.sprint && !m_sneakEnabled;
        const bool sneaking = m_sneakEnabled;

        // speed factors relative to base move speed
        constexpr float kSprintSpeedFactor = 1.6f;
        constexpr float kSneakSpeedFactor = 0.5f;

        float currentSpeed = m_moveSpeed;
        if (sprinting)
            currentSpeed = m_moveSpeed * kSprintSpeedFactor;
        else if (sneaking)
            currentSpeed = m_moveSpeed * kSneakSpeedFactor;

        for (EntityId id : m_players)
        {
            auto* pos = registry.GetComponent<Position>(id);
            auto* vel = registry.GetComponent<Velocity>(id);
            auto* tag = registry.GetComponent<PlayerTag>(id);

            if (!pos || !vel || !tag)
                continue;

            // update aim direction
            // if ALT is held NOT change aim dir based on movement
            // if ALT is not held aim dir follows last movement direction this frame
            if (!state.aimHeld)
            {
                if (auto* aim = registry.GetComponent<PlayerAim>(id))
                {
                    CardinalDirection newDir{};
                    if (TryDeriveAimDirFromMovement(state, newDir))
                    {
                        aim->dir = newDir;
                    }
                }
            }

            vel->vx = 0.0f;
            vel->vy = 0.0f;

            if (state.moveUp)
            {
                vel->vy = -currentSpeed;
            }
            if (state.moveDown)
            {
                vel->vy = currentSpeed;
            }
            if (state.moveLeft)
            {
                vel->vx = -currentSpeed;
            }
            if (state.moveRight)
            {
                vel->vx = currentSpeed;
            }

            // publish footstep noise when player is moving
            if (m_noise)
            {
                const bool moving = (vel->vx != 0.0f || vel->vy != 0.0f);

                if (moving)
                {
                    NoiseEvent evt = MakeFootstepNoise(pos->x, pos->y, sprinting);

                    // if sneaking further dampen radius/strength
                    if (sneaking)
                    {
                        evt.radius *= 0.5f;
                        evt.strength *= 0.5f;
                    }

                    m_noise->Add(evt);
                }
            }
        }
    }
}