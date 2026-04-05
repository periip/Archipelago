#pragma once

#include "core/singleton.hpp"
#include "game_system.hpp"

class NPCSystem final : public GameSystem<NPCSystem> {
    friend class Singleton<NPCSystem>;

    bool waiting_for_final_cutscene = false;

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
};
