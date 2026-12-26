#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/PlayerAttackSystem.h"
#include "Gameplay/EnemyAttackSystem.h"
#include "Gameplay/DamageSystem.h"
#include "Gameplay/DeathSystem.h"
#include "Audio/AudioBackend.h"
#include "Input/Input.h"
#include "gtest/gtest.h"
#include <vector>

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::Audio;
using namespace Zorb::Input;

namespace
{
    struct PlayedSound
    {
        SoundId id;
        float   volume;
    };

    class FakeAudioBackend : public IAudioBackend
    {
    public:
        void PlaySound(SoundId id, float volume) override
        {
            sounds.push_back(PlayedSound{ id, volume });
        }

        void PlayMusic(SoundId /*id*/, float /*volume*/) override {}
        void StopAllSounds() override {}
        void SetMasterVolume(float /*volume*/) override {}

        std::vector<PlayedSound> sounds;
    };

    // simple SoundIDs for combat events
    constexpr SoundId kPlayerHitSound{ 1 };
    constexpr SoundId kEnemyHitSound{ 2 };
    constexpr SoundId kPlayerDeathSound{ 3 };
}

TEST(CombatAudioTests, PlayerAttackPlaysHitSound)
{
    Registry registry;

    // player
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<PlayerAim>(player, PlayerAim{ CardinalDirection::Right });
    registry.AddComponent<AttackCooldown>(player, AttackCooldown{});

    // enemy nearby
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 6.0f, 5.0f });
    registry.AddComponent<Health>(enemy, Health{ 10, 10 });
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    class FakeInput : public IInputSource
    {
    public:
        InputState state;
        InputState GetState() const override { return state; }
    } input;

    input.state.attackHeld = true;

    FakeAudioBackend audio;

    SystemScheduler scheduler;
    auto& attackSystem = scheduler.AddSystem<PlayerAttackSystem>(3, 1.1f);
    auto& damageSystem = scheduler.AddSystem<DamageSystem>();

    Zorb::World::TileMap map = Zorb::World::TileMap::CreateRoom(10, 10);
    attackSystem.SetTileMap(&map);
    attackSystem.SetInputSource(&input);
    attackSystem.SetAudioBackend(&audio, kPlayerHitSound);
    attackSystem.RegisterPlayer(player);
    attackSystem.RegisterTarget(enemy);
    damageSystem.RegisterEntity(enemy);

    scheduler.UpdateAll(registry, 0.016f);

    ASSERT_EQ(1u, audio.sounds.size());
    EXPECT_EQ(1u, audio.sounds.size());
}

TEST(CombatAudioTests, EnemyAttackPlaysHitSoundOnPlayer)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<Health>(player, Health{ 10, 10 });
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 6.0f, 5.0f });
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});

    FakeAudioBackend audio;

    SystemScheduler scheduler;
    auto& enemyAttack = scheduler.AddSystem<EnemyAttackSystem>(2, 1.1f);
    enemyAttack.SetAudioBackend(&audio, kEnemyHitSound);
    enemyAttack.RegisterPlayer(player);
    enemyAttack.RegisterEnemy(enemy);

    // without DamageSystem, only interested in the fact of sound generation
    scheduler.UpdateAll(registry, 0.016f);

    ASSERT_EQ(1u, audio.sounds.size());
    EXPECT_EQ(kEnemyHitSound, audio.sounds[0].id);
}

TEST(CombatAudioTests, PlayerDeathPlaysDeathSoundOnce)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    auto& health = registry.AddComponent<Health>(player, Health{ 5, 5 });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });

    FakeAudioBackend audio;

    SystemScheduler scheduler;
    auto& damageSystem = scheduler.AddSystem<DamageSystem>();
    auto& deathSystem = scheduler.AddSystem<DeathSystem>();
    deathSystem.SetAudioBackend(&audio, kPlayerDeathSound);
    damageSystem.RegisterEntity(player);
    deathSystem.RegisterEntity(player);

    // first tick: damage 5 -> death
    registry.AddComponent<Damage>(player, Damage{ 5 });
    scheduler.UpdateAll(registry, 0.016f);

    ASSERT_EQ(1u, audio.sounds.size());
    EXPECT_EQ(kPlayerDeathSound, audio.sounds[0].id);

    // second tick: already dead, there should be no new sound
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_EQ(1u, audio.sounds.size());
}