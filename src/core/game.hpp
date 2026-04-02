#pragma once

#include "core/ecs/entity.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"
#include "core/world_time.hpp"

enum class TutorialGoalId {
    MOVE_W,
    MOVE_A,
    MOVE_S,
    MOVE_D,
    SPRINT,
    OPEN_INVENTORY,
    OPEN_CRAFTING,
    OPEN_MAP,
    OPEN_NOTE,
    ATTACK,
    SCROLL_HOTBAR,
    HOTBAR_1,
    HOTBAR_2,
    HOTBAR_3,
    HOTBAR_4,
    HOTBAR_5,
    HOTBAR_6,
    RESTORE_STRENGTH,
    CONSUMABLE,
    COUNT
};

struct TutorialGoal {
    Entity hint_entity;
    bool completed = false;
    bool active = false;
};

class Game final : public Singleton<Game> {
    Logger logger;
    int key_listener_id = -1;

public:
    enum class State { START_SCREEN, PLAYING, PAUSED, CUTSCENE, DEAD, COUNT };

    explicit Game();

    State state = State::START_SCREEN;

    // Time state
    WorldTime world;
    float physical_time = 0.0f;
    float time_scale = 1.0f;

    // Tutorial state
    bool tutorial_complete = false;
    std::map<TutorialGoalId, TutorialGoal> tutorial_goals;
    bool axe_crafted = false;
    bool axe_chopped_log = false;
    bool axe_attack_hints_spawned = false;
    bool hotbar_scroll_hint_dismissed = false;
    bool consumed_item = false;

    bool save(const std::string& path);
    bool load(const std::string& path);

    void new_game();

    void on_key(const int key, int, const int action, int);
};
