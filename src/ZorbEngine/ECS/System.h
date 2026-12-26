#pragma once
#include "Registry.h"
#include "core/Profiler.h"
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace Zorb::ECS
{
    class ISystem
    {
    public:
        virtual ~ISystem() = default;

        // system update.
        // deltaTime - timeframe in seconds.
        virtual void Update(Registry& registry, float deltaTime) = 0;
    };

    class SystemScheduler
    {
    public:
        SystemScheduler() = default;
        SystemScheduler(const SystemScheduler&) = delete;
        SystemScheduler& operator=(const SystemScheduler&) = delete;
        SystemScheduler(SystemScheduler&&) = default;
        SystemScheduler& operator=(SystemScheduler&&) = default;

        // preallocate space for systems to avoid reallocations on setup
        void ReserveSystems(std::size_t count)
        {
            m_systems.reserve(count);
        }

		// add system to end of the update list
        template <typename TSystem, typename... Args>
        TSystem& AddSystem(Args&&... args)
        {
            static_assert(std::is_base_of_v<ISystem, TSystem>,
                "TSystem must derive from Zorb::ECS::ISystem");

            auto system = std::make_unique<TSystem>(std::forward<Args>(args)...);
            TSystem* raw = system.get();
            m_systems.emplace_back(std::move(system));
            return *raw;
        }

		// call Update on all systems in order of addition.
        void UpdateAll(Registry& registry, float deltaTime)
        {
            if (m_systems.empty())
                return;

            Zorb::Core::ProfilerScope scope("ECS.SystemScheduler.UpdateAll");
            for (auto& sys : m_systems)
            {
                sys->Update(registry, deltaTime);
            }
        }

        /// number of systems
        [[nodiscard]] std::size_t GetSystemCount() const noexcept
        {
            return m_systems.size();
        }

    private:
        std::vector<std::unique_ptr<ISystem>> m_systems;
    };
}