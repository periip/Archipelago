#pragma once

#include <optional>

#include "../render/ui/repair_window.hpp"
#include "core/ecs/registry.hpp"
#include "systems/game_system.hpp"

class RepairSystem : public GameSystem<RepairSystem> {
    friend class Singleton<RepairSystem>;

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    void draw();
    std::string get_system_name() override;

    ~RepairSystem();

private:
    RepairSystem() = default;

    void on_key(const int key, int, const int action, int);
    void try_repair();

    RepairWindow repair_window;
    std::optional<Entity> current_target;
    int key_listener_id = -1;
};
