#pragma once

#include "../core/base_system.hpp"
#include "core/ecs/entity.hpp"
#include "../core/ecs/components.hpp"

enum class ThirstSourceType { WELL, WATER_BOX };

class ThirstSourceSystem : public BaseSystem {
public:
    ThirstSourceSystem();
    void initialize(int a_priority);
    void step(float elapsed_ms);

    Entity create(ThirstSourceType type, const vec2& position);

    std::string get_system_name() override;

    static ThirstSourceSystem* get_instance() {
        static ThirstSourceSystem instance;
        return &instance;
    }

private:
    Logger logger;

    void handle_interaction(const Entity& entity, ThirstSource& source);
    void tick_cooldown(float elapsed_ms, ThirstSource& source);
};