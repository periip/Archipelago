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
    explicit BehaviourTreeAI(std::unique_ptr<BTNode> root) : root(std::move(root)) {}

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
static BTNode* add(Parent& parent, std::unique_ptr<BTNode> child) {
    parent.children.push_back(std::move(child));
    return parent.children.back().get();
}

// Trees
// PASSIVE: flee when player is close, otherwise wander
// flee if player nearby
//      IsPlayerInRange(flee_radius)
//      FleeFromPlayer
// else WanderAround
static std::unique_ptr<BehaviourTreeAI> make_passive_tree(float flee_radius) {
    // build the tree bottom-up for clarity, then move into a helper function if we need to create multiple trees with
    // the same structure
    auto root = std::make_unique<Selector>();
    auto flee_seq = std::make_unique<Sequence>();
    flee_seq->children.push_back(std::make_unique<IsPlayerInRange>(flee_radius));
    flee_seq->children.push_back(std::make_unique<FleeFromPlayer>());
    root->children.push_back(std::move(flee_seq));
    root->children.push_back(std::make_unique<WanderAround>());
    return std::make_unique<BehaviourTreeAI>(std::move(root));
}

// PASSIVE-2: flee when hp is being reduced, otherwise wander
// flee if player nearby
//      IsPlayerInRange(flee_radius)
//      IsLowHealth
//      FleeFromPlayer
// else WanderAround
static std::unique_ptr<BehaviourTreeAI> make_passive_2_tree(float flee_radius) {
    // build the tree bottom-up for clarity, then move into a helper function if we need to create multiple trees with
    // the same structure
    auto root = std::make_unique<Selector>();
    auto flee_seq = std::make_unique<Sequence>();
    flee_seq->children.push_back(std::make_unique<IsPlayerInRange>(flee_radius));
    flee_seq->children.push_back(std::make_unique<IsNotFullHealth>());
    flee_seq->children.push_back(std::make_unique<FleeFromPlayer>());
    root->children.push_back(std::move(flee_seq));
    root->children.push_back(std::make_unique<WanderAround>());
    return std::make_unique<BehaviourTreeAI>(std::move(root));
}

// NEUTRAL: flee at low hp, attack when close, chase when spotted, wander otherwise
//
//
// flee if low hp
//      IsLowHealth
//      FleeFromPlayer
// Othewise if aggro and player in attack range, attack
//    IsAggro (if currenly aggro, stay aggro and attack if close)
//    IsPlayerInRange(attack_radius)
//    AttackPlayer
// Become aggro only when not in full hp
//    IsNotFullHealth
//    SetAggro
//    chasePlayer
// WanderAround if nothing else
static std::unique_ptr<BehaviourTreeAI> make_neutral_tree(float attack_radius) {
    auto root = std::make_unique<Selector>();

    // Branch 1: flee if low hp
    auto flee_seq = std::make_unique<Sequence>();
    flee_seq->children.push_back(std::make_unique<IsLowHealth>());
    flee_seq->children.push_back(std::make_unique<FleeFromPlayer>());
    root->children.push_back(std::move(flee_seq));

    // Branch 2: attack if already aggro and close enough
    auto attack_seq = std::make_unique<Sequence>();
    attack_seq->children.push_back(std::make_unique<IsAggro>());
    attack_seq->children.push_back(std::make_unique<IsPlayerInRange>(attack_radius));
    attack_seq->children.push_back(std::make_unique<AttackPlayer>());
    root->children.push_back(std::move(attack_seq));

    // Branch 3: become aggro and chase if player in detection range
    auto chase_seq = std::make_unique<Sequence>();
    chase_seq->children.push_back(std::make_unique<IsNotFullHealth>());
    chase_seq->children.push_back(std::make_unique<SetAggro>());
    chase_seq->children.push_back(std::make_unique<ChasePlayer>());
    root->children.push_back(std::move(chase_seq));

    // Nothin else to do: wander
    root->children.push_back(std::make_unique<WanderAround>());

    return std::make_unique<BehaviourTreeAI>(std::move(root));
}

// HOSTILE: flee at low hp, attack when close, chase when spotted, wander otherwise
//
//
// flee if low hp
//      IsLowHealth
//      FleeFromPlayer
// Othewise if aggro and player in attack range, attack
//    IsAggro (if currenly aggro, stay aggro and attack if close)
//    IsPlayerInRange(attack_radius)
//    AttackPlayer
// Become aggro and chase if player detected
//    IsPlayerInRange(detection_radius)
//    SetAggro
//    chasePlayer
// WanderAround if nothing else
static std::unique_ptr<BehaviourTreeAI> make_chase_attack_tree(float detection_radius, float attack_radius) {
    auto root = std::make_unique<Selector>();

    // Branch 1: flee if low hp
    auto flee_seq = std::make_unique<Sequence>();
    flee_seq->children.push_back(std::make_unique<IsLowHealth>());
    flee_seq->children.push_back(std::make_unique<FleeFromPlayer>());
    root->children.push_back(std::move(flee_seq));

    // Branch 2: attack if already aggro and close enough
    auto attack_seq = std::make_unique<Sequence>();
    attack_seq->children.push_back(std::make_unique<IsAggro>());
    attack_seq->children.push_back(std::make_unique<IsPlayerInRange>(attack_radius));
    attack_seq->children.push_back(std::make_unique<AttackPlayer>());
    root->children.push_back(std::move(attack_seq));

    // Branch 3: become aggro and chase if player in detection range
    auto chase_seq = std::make_unique<Sequence>();
    chase_seq->children.push_back(std::make_unique<IsPlayerInRange>(detection_radius));
    chase_seq->children.push_back(std::make_unique<SetAggro>());
    chase_seq->children.push_back(std::make_unique<ChasePlayer>());
    root->children.push_back(std::move(chase_seq));

    // Nothin else to do: wander
    root->children.push_back(std::make_unique<WanderAround>());

    return std::make_unique<BehaviourTreeAI>(std::move(root));
}

// MIMIC  dormant until triggered, then attack if in range, idle otherwise
//
// When not yet triggered: become triggered if player close
//          Inverter(IsTriggered)
//          IsPlayerInRange(trigger_radius)
//          SetTriggered
// When triggered: attack if in range
//          IsTriggered
//          IsPlayerInRange(attack_radius)
//          AttackPlayer
// otherwise, StayIdle
static std::unique_ptr<BehaviourTreeAI> make_mimic_tree(float trigger_radius, float attack_radius) {
    auto root = std::make_unique<Selector>();

    // Branch 1: watch for player until triggered
    auto watch_seq = std::make_unique<Sequence>();
    watch_seq->children.push_back(std::make_unique<Inverter>(std::make_unique<IsTriggered>()));
    watch_seq->children.push_back(std::make_unique<IsPlayerInRange>(trigger_radius));
    watch_seq->children.push_back(std::make_unique<SetTriggered>());
    root->children.push_back(std::move(watch_seq));

    // Branch 2: once triggered, attack if close
    auto attack_seq = std::make_unique<Sequence>();
    attack_seq->children.push_back(std::make_unique<IsTriggered>());
    attack_seq->children.push_back(std::make_unique<IsPlayerInRange>(attack_radius));
    attack_seq->children.push_back(std::make_unique<AttackPlayer>());
    root->children.push_back(std::move(attack_seq));

    // Fallback: idle
    root->children.push_back(std::make_unique<StayIdle>());

    return std::make_unique<BehaviourTreeAI>(std::move(root));
}
