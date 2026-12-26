#pragma once

namespace Zorb::Gameplay
{
    struct Health;
    struct StatusEffects;

    // applies hub rest to player health and status effects restHours number of in-game hours 
    // of rest in the hub health moves towards max but not go over it
    // status effects have a timer and can expire if restHours <= 0 the state does not change
    void ApplyHubRest(Health& health,
        StatusEffects& status,
        float restHours);
}