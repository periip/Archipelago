#pragma once
#include <utility>

#include "core/common.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/entity.hpp"
#include "render/common.hpp"
#include "systems/game_system.hpp"

/**
 * @brief Tween system which animates basic changes of attributes.
 * Note: any tweening is just an animation. There is no physical change to the
 * world.
 */
class NotificationSystem : public GameSystem<NotificationSystem> {
    friend class Singleton<NotificationSystem>;
    const int MAX_ACTIVE_NOTIFICATIONS = 5;

    static bool compare_notifications(Entity a, Entity b);
    void reset_cursor_y();
    void center_vertical(float space_height, float content_height);
    void center_horizontal(float width);

public:
    using GameSystem<NotificationSystem>::initialize;

    /**
     * @brief Initialize the Render System with a config (default loads
     * configs/tween.json).
     */
    void initialize(int a_priority);
    void step(float dt) override;
    void draw_notifications();

    std::string get_system_name() override;
};
