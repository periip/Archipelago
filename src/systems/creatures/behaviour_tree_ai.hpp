#pragma once

#include <memory>

#include "behaviour_tree_nodes.hpp"
#include "systems/creatures/behaviour_tree_nodes.hpp"
#include "systems/creatures/creature_ai.hpp"

// Wrapper around a behaviour tree root node. The actual tree is built in the constructor, and update just ticks the
// root.
class BehaviourTreeAI final : public CreatureAI {
    std::unique_ptr<BTNode> root;

public:
    explicit BehaviourTreeAI(std::unique_ptr<BTNode> a_root) : root(std::move(a_root)) {}

    void update(AIContext& ctx) override {
        root->tick(ctx);
        // Check if the creature is stuck after applying the behaviour tree logic, and if so, reset its target position
        // to
        check_stuckness(ctx);
        if (ctx.creature.state == CreatureState::ATTACKING) {
            ctx.creature.ani_state = AnimationState::ATTACK;
        }
    }
};

// Helper function to add a child node to a parent and return a raw pointer to the child (for chaining)
template <typename Parent>
BTNode* add(Parent& parent, std::unique_ptr<BTNode> child) {
    parent.children.push_back(std::move(child));
    return parent.children.back().get();
}

// Trees
// PASSIVE: flee when player is close, otherwise wander
std::unique_ptr<BehaviourTreeAI> make_passive_tree(float flee_radius);

// PASSIVE-2: flee when hp is being reduced, otherwise wander
std::unique_ptr<BehaviourTreeAI> make_passive_2_tree(float flee_radius);

// NEUTRAL: flee at low hp, attack when close, chase when spotted, wander otherwise
std::unique_ptr<BehaviourTreeAI> make_neutral_tree(float attack_radius);

// HOSTILE: flee at low hp, attack when close, chase when spotted, wander otherwise
std::unique_ptr<BehaviourTreeAI> make_chase_attack_tree(float detection_radius, float attack_radius);

// MIMIC  dormant until triggered, then attack if in range, idle otherwise
std::unique_ptr<BehaviourTreeAI> make_mimic_tree(float trigger_radius, float attack_radius);
