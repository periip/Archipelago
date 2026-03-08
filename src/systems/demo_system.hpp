#pragma once

#include <map>

#include "core/ecs/components.hpp"
#include "core/ecs/entity.hpp"
#include "game_system.hpp"
#include "render/anchors.hpp"

enum class TutorialGoalId {
    MOVE_W,
    MOVE_A,
    MOVE_S,
    MOVE_D,
    OPEN_INVENTORY,
    OPEN_CRAFTING,
    OPEN_MAP,
    ATTACK,
    SCROLL_HOTBAR,
    HOTBAR_1,
    HOTBAR_2,
    HOTBAR_3,
    COUNT
};

struct TutorialGoal {
    Entity hint_entity;
    bool completed = false;
    bool active = false;
};

/**
 * System responsible for generating various demos for milestones
 */
class DemoSystem final : public GameSystem<DemoSystem> {
    bool tutorial_complete = false;
    int key_listener_id = -1;
    int mouse_button_listener_id = -1;
    int scroll_listener_id = -1;
    int resize_listener_id = -1;

    std::map<TutorialGoalId, TutorialGoal> goals;

    bool axe_crafted = false;
    bool axe_attack_hints_spawned = false;
    std::vector<Entity> axe_attack_entities;
    bool hotbar_scroll_hint_dismissed = false;
    vec2 map_position;

    /**
     * @brief Spawns any entities used in this demo.
     */
    void spawn();

    /**
     * @brief Create the tutorial
     */
    void tutorial();

    void complete_goal(TutorialGoalId id, const std::vector<Keyframe>& frames);
    std::vector<Entity> find_nearest_trees(size_t max_trees) const;
    void try_spawn_axe_attack_hints();
    void clear_axe_attack_hints(bool with_tween);
    void update_hotbar_hints_position() const;
    void on_window_resize(int width, int height);

public:
    void initialize(int a_priority) override;
    ~DemoSystem() override;
    void on_key(int key, int, int action, int);
    void on_click(int button, int action, int);
    void on_scroll(double xoffset, double yoffset);
    void step(float dt) override;
    std::string get_system_name() override;
    void set_map_position(float x, float y);
};
