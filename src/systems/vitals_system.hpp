#pragma once

#include "systems/game_system.hpp"

class VitalsSystem : public GameSystem<VitalsSystem> {
    friend class Singleton<VitalsSystem>;

protected:
    VitalsSystem() = default;
    ~VitalsSystem() override = default;

public:
    void step(float elapsed_ms) override;

    std::string get_system_name() override {
        return "VitalsSystem";
    }
};
