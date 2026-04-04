#pragma once

#include <core/player.hpp>

#include "core/ecs/components.hpp"
#include "systems/creatures/behaviour_tree.hpp"
#include "systems/creatures/behaviour_tree_nodes.hpp"

// Status nodes
struct IsLowHealth : BTNode {
    float ratio;

    explicit IsLowHealth(float a_ratio = 0.1f);

    BTStatus tick(AIContext& ctx) override;
};

struct IsNotFullHealth : BTNode {
    BTStatus tick(AIContext& ctx) override;
};

struct IsPlayerInRange : BTNode {
    float radius;

    explicit IsPlayerInRange(float r);

    BTStatus tick(AIContext& ctx) override;
};

struct IsPlayerOutOfRange : BTNode {
    float radius;

    explicit IsPlayerOutOfRange(float r);

    BTStatus tick(AIContext& ctx) override;
};

struct IsPlayerAlive : BTNode {
    BTStatus tick(AIContext& /*ctx*/) override;
};

struct IsPlayerDead : BTNode {
    BTStatus tick(AIContext& /*ctx*/) override;
};

struct IsAggro : BTNode {
    BTStatus tick(AIContext& ctx) override;
};

struct IsNotAggro : BTNode {
    BTStatus tick(AIContext& ctx) override;
};

struct IsTriggered : BTNode {
    BTStatus tick(AIContext& ctx) override;
};

// Action nodes
struct SetAggro : BTNode {
    bool set_state;

    explicit SetAggro(bool state = true);

    BTStatus tick(AIContext& ctx) override;
};

struct SetTriggered : BTNode {
    bool set_state;

    explicit SetTriggered(bool state = true);

    BTStatus tick(AIContext& ctx) override;
};

struct FleeFromPlayer : BTNode {
    BTStatus tick(AIContext& ctx) override;
};

struct ChasePlayer : BTNode {
    BTStatus tick(AIContext& ctx) override;
};

struct AttackPlayer : BTNode {
    BTStatus tick(AIContext& ctx) override;
};

struct FacePlayer : BTNode {
    BTStatus tick(AIContext& ctx) override;
};

struct StayIdle : BTNode {
    BTStatus tick(AIContext& ctx) override;
};

struct WanderAround : BTNode {
    BTStatus tick(AIContext& ctx) override;
};

struct DecayAggro : BTNode {
    BTStatus tick(AIContext& ctx) override;
};

struct DecayTrigger : BTNode {
    BTStatus tick(AIContext& ctx) override;
};

struct IsPlayerAttacked : BTNode {
    BTStatus tick(AIContext& ctx) override;
};
