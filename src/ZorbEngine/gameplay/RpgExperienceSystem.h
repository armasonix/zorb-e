#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include "core/RunMetadata.h"
#include <vector>

namespace Zorb::Gameplay
{
    // system that grants XP to the player when registered enemies die and performs level-up logic
    class RpgExperienceSystem : public Zorb::ECS::ISystem
    {
    public:
        RpgExperienceSystem() = default;

        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        void RegisterEnemy(Zorb::ECS::EntityId id) noexcept
        {
            m_enemies.push_back(EnemyEntry{ id, false });
        }

        void SetRunMetadata(Zorb::Core::RunMetadata* meta) noexcept
        {
            m_runMetadata = meta;
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        struct EnemyEntry
        {
            Zorb::ECS::EntityId id{};
            bool xpGranted = false;
        };

        Zorb::ECS::EntityId           m_player{};
        bool                          m_hasPlayer = false;
        Zorb::Core::RunMetadata* m_runMetadata = nullptr;
        std::vector<EnemyEntry>       m_enemies;

        static int ComputeBaseXpPerEnemy(const Zorb::Core::RunMetadata* meta) noexcept;
        static int ApplyIntellectMultiplier(int baseXp, const RpgAttributes& attrs) noexcept;
    };
}