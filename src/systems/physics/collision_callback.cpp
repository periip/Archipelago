#include "collision_callback.hpp"

#include "../../core/ecs/registry.hpp"

Logger CollisionCallback::logger = Logger("CollisionSystem", LoggerCategory::System);

namespace {
const auto& logger = CollisionCallback::logger;
}  // namespace

CollisionCallback::CollisionCallback() {
    // PLAYER -> ENEMY: player is first argument
    insert_uni(Category::PLAYER, Category::ENEMY, &CollisionCallback::PlayerEnemy);
    // ENEMY <-> ENEMY: same behavior regardless of ordering
    insert_bi(Category::ENEMY, Category::ENEMY, &CollisionCallback::EnemyEnemy);
}

const CollisionCallback::CallbackPointer& CollisionCallback::get(Category c1, Category c2) const {
    return callback_matrix[static_cast<size_t>(c1)][static_cast<size_t>(c2)];
}

void CollisionCallback::insert_bi(Category c1, Category c2, const CallbackPointer& fun) {
    callback_matrix[static_cast<size_t>(c1)][static_cast<size_t>(c2)] = fun;
    callback_matrix[static_cast<size_t>(c2)][static_cast<size_t>(c1)] = fun;
}

void CollisionCallback::insert_uni(Category c1, Category c2, const CallbackPointer& fun) {
    callback_matrix[static_cast<size_t>(c1)][static_cast<size_t>(c2)] = fun;
    callback_matrix[static_cast<size_t>(c2)][static_cast<size_t>(c1)] = [fun](const Entity& e1, const Entity& e2) {
        fun(e2, e1);
    };
}

void CollisionCallback::invoke(const Entity& e1, const Entity& e2) {
    assert(registry.aabbs.has(e1));
    assert(registry.aabbs.has(e2));

    const Category c1 = registry.aabbs.get(e1).category;
    const Category c2 = registry.aabbs.get(e2).category;

    assert(c1 != Category::COUNT);
    assert(c2 != Category::COUNT);

    const auto& callback = get(c1, c2);
    if (callback) {
        callback(e1, e2);
    }
}

// ================ Callback Definitions ================ //
void CollisionCallback::PlayerEnemy(const Entity& player, Entity enemy) {
    if (registry.deadlys.has(enemy)) {
        const int damage = registry.deadlys.get(player).damage;
        int& hp = registry.healths.get(player).hp;
        logger.info(format("Entity %d has inflicted %d damage on the Player who now has hp %d", enemy.id(), damage,
                           hp - damage));
        hp -= damage;
    }
}

// Does nothing for now, just for demo of insert_bi
void CollisionCallback::EnemyEnemy([[maybe_unused]] const Entity& e1, [[maybe_unused]] const Entity& e2) {}
