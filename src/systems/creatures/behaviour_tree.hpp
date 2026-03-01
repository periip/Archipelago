#include "core/ecs/components.hpp"
#include "systems/creatures/creature_ai.hpp"

enum class BTStatus {
    SUCCESS,
    FAILURE,
    RUNNING,
};

// base node
struct BTNode {
    virtual ~BTNode() = default;
    virtual BTStatus tick(AIContext& ctx) = 0;
};

// nodes that control flow of the tree (composite nodes and decorators)
// Runs children in order until one fails. If all succeed, returns success
struct Selector : BTNode {
    std::vector<std::unique_ptr<BTNode>> children;

    BTStatus tick(AIContext& ctx) override {
        for (auto& child : children) {
            if (child->tick(ctx) == BTStatus::SUCCESS) {
                return BTStatus::SUCCESS;
            }
        }
        return BTStatus::FAILURE;
    }
};

// Tries children left-to-right, returns FAILURE on the first child that fails.
struct Sequence : BTNode {
    std::vector<std::unique_ptr<BTNode>> children;

    BTStatus tick(AIContext& ctx) override {
        for (auto& child : children) {
            if (child->tick(ctx) != BTStatus::SUCCESS) {
                return BTStatus::FAILURE;
            }
        }
        return BTStatus::SUCCESS;
    }
};

// Decorator node that inverts the result of its child
struct Inverter : BTNode {
    std::unique_ptr<BTNode> child;

    explicit Inverter(std::unique_ptr<BTNode> c) : child(std::move(c)) {}

    BTStatus tick(AIContext& ctx) override {
        if (child->tick(ctx) == BTStatus::SUCCESS) {
            return BTStatus::FAILURE;
        }

        return BTStatus::SUCCESS;
    }
};
