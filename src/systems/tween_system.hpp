#pragma once
#include <utility>

#include "core/config.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/entity.hpp"
#include "core/utilities.hpp"
#include "systems/game_system.hpp"

/**
 * @brief Tween system which animates basic changes of attributes.
 * Note: any tweening is just an animation. There is no physical change to the
 * world.
 */
class TweenSystem : public GameSystem<TweenSystem> {
    friend class Singleton<TweenSystem>;
    std::vector<std::pair<Entity, bool>> clear_list;
    void update_state(Tween& tween);

public:
    /**
     * @brief Initialize the Render System with a config (default loads
     * configs/tween.json).
     */
    void initialize(int a_priority) override;
    void step(float dt) override;
    std::string get_system_name() override;
    void reset() override;
};
