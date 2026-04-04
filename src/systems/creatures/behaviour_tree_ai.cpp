#include "behaviour_tree_ai.hpp"

#include "behaviour_tree_nodes.hpp"
#include "creature_constants.hpp"

// PASSIVE: flee when player is close, otherwise wander
// flee if player nearby
//      IsPlayerInRange(flee_radius)
//      FleeFromPlayer
// else WanderAround
std::unique_ptr<BehaviourTreeAI> make_passive_tree(float flee_radius) {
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
std::unique_ptr<BehaviourTreeAI> make_passive_2_tree(float flee_radius) {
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
std::unique_ptr<BehaviourTreeAI> make_neutral_tree(float /*detection_radius*/, float attack_radius) {
    auto root = std::make_unique<Selector>();

    // Branch 1: flee if low hp
    auto flee_seq = std::make_unique<Sequence>();
    flee_seq->children.push_back(std::make_unique<IsLowHealth>());
    flee_seq->children.push_back(std::make_unique<IsPlayerAlive>());
    flee_seq->children.push_back(std::make_unique<FleeFromPlayer>());
    root->children.push_back(std::move(flee_seq));

    // Branch 2: attack if already aggro and close enough
    auto attack_seq = std::make_unique<Sequence>();
    attack_seq->children.push_back(std::make_unique<IsAggro>());
    attack_seq->children.push_back(std::make_unique<IsPlayerInRange>(attack_radius));
    attack_seq->children.push_back(std::make_unique<AttackPlayer>());
    attack_seq->children.push_back(std::make_unique<SetAggro>(true));
    root->children.push_back(std::move(attack_seq));

    auto aggro_seq = std::make_unique<Sequence>();
    aggro_seq->children.push_back(std::make_unique<IsNotAggro>());
    aggro_seq->children.push_back(std::make_unique<IsPlayerAttacked>());
    aggro_seq->children.push_back(std::make_unique<IsPlayerAlive>());
    aggro_seq->children.push_back(std::make_unique<SetAggro>(true));
    root->children.push_back(std::move(aggro_seq));

    // stop aggro if player is not alive
    auto de_aggro_seq = std::make_unique<Sequence>();
    de_aggro_seq->children.push_back(std::make_unique<IsAggro>());
    de_aggro_seq->children.push_back(std::make_unique<IsPlayerDead>());
    de_aggro_seq->children.push_back(std::make_unique<SetAggro>(false));
    root->children.push_back(std::move(de_aggro_seq));

    // stop aggro if player is too far away for a long time
    auto aggro_decay_seq = std::make_unique<Sequence>();
    aggro_decay_seq->children.push_back(std::make_unique<IsAggro>());
    aggro_decay_seq->children.push_back(std::make_unique<IsPlayerOutOfRange>(GLOBAL_CHASE_RANGE));
    aggro_decay_seq->children.push_back(std::make_unique<DecayAggro>());
    aggro_decay_seq->children.push_back(std::make_unique<WanderAround>());  // Wander due to out of range
    root->children.push_back(std::move(aggro_decay_seq));

    // Branch 3: chase if aggro
    auto chase_seq = std::make_unique<Sequence>();
    chase_seq->children.push_back(std::make_unique<IsAggro>());
    chase_seq->children.push_back(std::make_unique<ChasePlayer>());
    chase_seq->children.push_back(std::make_unique<SetAggro>(true));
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
std::unique_ptr<BehaviourTreeAI> make_chase_attack_tree(float detection_radius, float attack_radius) {
    auto root = std::make_unique<Selector>();

    // Branch 1: flee if low hp
    auto flee_seq = std::make_unique<Sequence>();
    flee_seq->children.push_back(std::make_unique<IsLowHealth>());
    flee_seq->children.push_back(std::make_unique<IsPlayerAlive>());
    flee_seq->children.push_back(std::make_unique<FleeFromPlayer>());
    root->children.push_back(std::move(flee_seq));

    // Branch 2: attack if already aggro and close enough
    auto attack_seq = std::make_unique<Sequence>();
    attack_seq->children.push_back(std::make_unique<IsAggro>());
    attack_seq->children.push_back(std::make_unique<IsPlayerInRange>(attack_radius));
    attack_seq->children.push_back(std::make_unique<AttackPlayer>());
    attack_seq->children.push_back(std::make_unique<SetAggro>(true));
    root->children.push_back(std::move(attack_seq));

    auto aggro_seq = std::make_unique<Sequence>();
    aggro_seq->children.push_back(std::make_unique<IsNotAggro>());
    aggro_seq->children.push_back(std::make_unique<IsPlayerInRange>(detection_radius));
    aggro_seq->children.push_back(std::make_unique<SetAggro>(true));
    root->children.push_back(std::move(aggro_seq));

    // stop aggro if player is not alive
    auto de_aggro_seq = std::make_unique<Sequence>();
    de_aggro_seq->children.push_back(std::make_unique<IsAggro>());
    de_aggro_seq->children.push_back(std::make_unique<IsPlayerDead>());
    de_aggro_seq->children.push_back(std::make_unique<SetAggro>(false));
    root->children.push_back(std::move(de_aggro_seq));

    // stop aggro if player is too far away for a long time
    auto aggro_decay_seq = std::make_unique<Sequence>();
    aggro_decay_seq->children.push_back(std::make_unique<IsAggro>());
    aggro_decay_seq->children.push_back(std::make_unique<IsPlayerOutOfRange>(GLOBAL_CHASE_RANGE));
    aggro_decay_seq->children.push_back(std::make_unique<DecayAggro>());
    aggro_decay_seq->children.push_back(std::make_unique<WanderAround>());  // Wander due to out of range
    root->children.push_back(std::move(aggro_decay_seq));

    // Branch 3: chase if aggro
    auto chase_seq = std::make_unique<Sequence>();
    chase_seq->children.push_back(std::make_unique<IsAggro>());
    chase_seq->children.push_back(std::make_unique<ChasePlayer>());
    chase_seq->children.push_back(std::make_unique<SetAggro>(true));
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
std::unique_ptr<BehaviourTreeAI> make_mimic_tree(float /*trigger_radius*/, float attack_radius) {
    auto root = std::make_unique<Selector>();

    // Branch 2: once triggered, attack if close
    auto attack_seq = std::make_unique<Sequence>();
    attack_seq->children.push_back(std::make_unique<IsTriggered>());
    attack_seq->children.push_back(std::make_unique<IsPlayerInRange>(attack_radius));
    attack_seq->children.push_back(std::make_unique<FacePlayer>());
    attack_seq->children.push_back(std::make_unique<AttackPlayer>());
    root->children.push_back(std::move(attack_seq));

    // stop trigger if player die
    auto untrigger_seq = std::make_unique<Sequence>();
    untrigger_seq->children.push_back(std::make_unique<IsTriggered>());
    untrigger_seq->children.push_back(std::make_unique<IsPlayerDead>());
    untrigger_seq->children.push_back(std::make_unique<SetTriggered>(false));
    root->children.push_back(std::move(untrigger_seq));

    // stop triggered if player is too far away for a long time
    auto trigger_decay_seq = std::make_unique<Sequence>();
    trigger_decay_seq->children.push_back(std::make_unique<IsTriggered>());
    trigger_decay_seq->children.push_back(std::make_unique<IsPlayerOutOfRange>(GLOBAL_CHASE_RANGE));
    trigger_decay_seq->children.push_back(std::make_unique<DecayTrigger>());
    root->children.push_back(std::move(trigger_decay_seq));

    // Fallback: idle
    root->children.push_back(std::make_unique<StayIdle>());

    return std::make_unique<BehaviourTreeAI>(std::move(root));
}

// STAY STILL: creature does nothing and stands in place
std::unique_ptr<BehaviourTreeAI> make_stay_still_tree() {
    auto root = std::make_unique<Selector>();
    root->children.push_back(std::make_unique<StayIdle>());
    return std::make_unique<BehaviourTreeAI>(std::move(root));
}
