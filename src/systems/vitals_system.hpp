#pragma once

#include "../core/ecs/components.hpp"
#include "systems/game_system.hpp"

class VitalsSystem : public GameSystem<VitalsSystem> {
    friend class Singleton<VitalsSystem>;

protected:
    VitalsSystem() = default;
    ~VitalsSystem() override = default;

public:
    void decay(const float elapsed_ms, const Entity& entity, Vitals& vitals, const float decay_rate = 1.f);
    void try_regen(const float elapsed_ms, const Entity& entity, Vitals& vitals, const float vitals_percentage);
    void step(float elapsed_ms) override;

    std::string get_system_name() override {
        return "VitalsSystem";
    }
};
