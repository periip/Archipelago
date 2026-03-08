#pragma once

#include "core/ecs/components.hpp"
#include "core/ecs/entity.hpp"
#include "game_system.hpp"
#include "render/anchors.hpp"

/**
 * System responsible for generating various demos for milestones
 */
class DemoSystem final : public GameSystem<DemoSystem> {
    bool tutorial_complete = false;
    int key_listener_id = -1;
    int mouse_button_listener_id = -1;
    int scroll_listener_id = -1;
    const Entity w_entity;
    bool w_pressed = false;
    const Entity a_entity;
    bool a_pressed = false;
    const Entity s_entity;
    bool s_pressed = false;
    const Entity d_entity;
    bool d_pressed = false;
    bool inventory_opened = false;
    const Entity inventory_entity;
    bool crafting_opened = false;
    const Entity crafting_entity;
    bool map_opened = false;
    const Entity map_entity;
    bool axe_crafted = false;
    bool axe_attacked = false;
    bool axe_attack_hints_spawned = false;
    std::vector<Entity> axe_attack_entities;
    const Entity hotbar_scroll_hint_entity;
    bool hotbar_scroll_hint_visible = false;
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

    void add_player_key_hint(const Entity& entity, vec2 pos, int channel, int frame);
    std::vector<Entity> find_nearest_trees(size_t max_trees) const;
    void try_spawn_axe_attack_hints();
    void clear_axe_attack_hints(bool with_tween);
    void show_hotbar_scroll_hint();
    void dismiss_hotbar_scroll_hint(bool with_tween);
    void update_hotbar_scroll_hint_position() const;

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
