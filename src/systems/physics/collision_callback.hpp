#pragma once

#include <array>
#include <functional>

#include "../../core/common.hpp"
#include "../../core/ecs/entity.hpp"

struct CollisionCallback {
    enum class Category { WORLD, PLAYER, ENEMY, COUNT };
    using CallbackPointer = std::function<void(Entity, Entity)>;
    static constexpr size_t SIZE = static_cast<size_t>(Category::COUNT);

private:
    std::array<std::array<CallbackPointer, SIZE>, SIZE> callback_matrix;
    void insert_bi(Category e1, Category e2, const CallbackPointer& fun);
    void insert_uni(Category e1, Category e2, const CallbackPointer& fun);
    const CallbackPointer& get(Category e1, Category e2) const;

public:
    static Logger logger;
    CollisionCallback();
    void invoke(const Entity& e1, const Entity& e2);

    // ================ Callback Definitions ================ //
private:
    static void PlayerEnemy(const Entity& e1, Entity e2);
    static void EnemyEnemy(const Entity& e1, const Entity& e2);
};
