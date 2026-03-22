#pragma once
#include <utility>

#include "core/common.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/entity.hpp"
#include "render/common.hpp"
#include "systems/game_system.hpp"

/**
 * @brief Notification system that renders item pickups
 */
class NotificationSystem : public GameSystem<NotificationSystem> {
    friend class Singleton<NotificationSystem>;
    const int MAX_ACTIVE_NOTIFICATIONS = 5;

    /**
     * @brief compares entities to sort from low to high
     *
     * @param a first entity to compare
     * @param b second entity to compare
     */
    static bool compare_notifications(Entity a, Entity b);

    // TODO(Leave): Perry - refactor methods to a imgui helper in a different PR
    /**
     * @brief Resets cursor position back to top of content area
     */
    void reset_cursor_y();

    /**
     * @brief Centers content_height relatively within space_height
     *
     * @param space_height Height of the container
     * @param content_height Height of the content
     */
    void center_relative_vertical(float space_height, float content_height);

    /**
     * @brief Centers content within remaining space
     */
    void center_remaining_horizontal(float width);

public:
    using GameSystem<NotificationSystem>::initialize;

    /**
     * @brief Initialize the Render System with a config (default loads
     * configs/tween.json).
     */
    void initialize(int a_priority) override;
    void step(float dt) override;

    /**
     * @brief used by user_interface to render any notifications
     */
    void draw_notifications();

    std::string get_system_name() override;

    /**
     * @brief Creates notification with text
     */
    static void create_notification(const std::string& text);
    static void create_notification(const std::string& text, const std::string& texture_name);
};
