#pragma once

#include <optional>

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

    void draw_repair_window(Entity entity, Repairable& rep);
    vec2 world_to_screen(const vec2& world_pos);

    std::optional<Entity> current_target;
    int key_listener_id = -1;
};
