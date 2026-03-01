#pragma once

#include <memory>

#include "systems/creatures/creature_ai.hpp"

class FleeDecorator : public CreatureAI {
    std::unique_ptr<CreatureAI> inner_ai;
    float flee_distance;
    float flee_radius;

public:
    FleeDecorator(std::unique_ptr<CreatureAI> _inner_ai, float _flee_distance, float _flee_radius);
    void update(AIContext& ctx) override;
    vec2 safe_normalize(vec2 v);
};
