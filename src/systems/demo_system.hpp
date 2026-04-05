#pragma once

#include <array>

#include "core/ecs/components.hpp"
#include "core/ecs/entity.hpp"
#include "core/game.hpp"
#include "game_system.hpp"

/**
 * System responsible for generating various demos for milestones
 */
class DemoSystem final : public GameSystem<DemoSystem> {
    int key_listener_id = -1;
    int mouse_button_listener_id = -1;
    int scroll_listener_id = -1;
    int resize_listener_id = -1;
    int eat_listener_id = -1;

    // =========== Spawning ==========
    void spawn_ground_items();
    void spawn_resource_nodes();

    // =========== Tutorial =========
    std::vector<Entity> axe_attack_entities;
    std::array<TutorialGoalId, 6> key_goals = {TutorialGoalId::HOTBAR_1, TutorialGoalId::HOTBAR_2,
                                               TutorialGoalId::HOTBAR_3, TutorialGoalId::HOTBAR_4,
                                               TutorialGoalId::HOTBAR_5, TutorialGoalId::HOTBAR_6};

    void complete_goal(TutorialGoalId id, const std::vector<Keyframe>& frames);
    void try_spawn_axe_attack_hints();
    void clear_axe_attack_hints(bool with_tween);
    void enable_consumable_hint();
    void clear_consumable_hint();
    void update_hotbar_hints_position() const;
    void on_window_resize(int width, int height);

public:
    void initialize(int a_priority) override;
    ~DemoSystem() override;
    void on_key(int key, int, int action, int);
    void on_click(int button, int action, int);
    void on_scroll(double xoffset, double yoffset);
    void on_eat(const ItemType& item);
    void step(float dt) override;
    void setup_world_hint(TutorialGoalId id, vec2 pos);
    /**
     * @brief Create the tutorial
     */
    void step_tutorial();
    void tutorial();

    void spawn_resources();
    void spawn_world_objects();

    void reset() override;
    std::string get_system_name() override;
};
