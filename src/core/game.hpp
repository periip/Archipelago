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

enum class IslandType { STARTER = 0, DESERT = STARTER + 1, COUNT = DESERT + 1 };

struct TutorialGoal {
    Entity hint_entity;
    bool completed = false;
    bool active = false;
};

std::unordered_map<IslandType, std::string> static island_name = {{IslandType::STARTER, "starter"},
                                                                  {IslandType::DESERT, "desert"}};

class Game final : public Singleton<Game> {
    Logger logger;
    int key_listener_id = -1;

public:
    enum class State { PLAYING, PAUSED, COUNT };

    explicit Game();

    State state = State::PAUSED;

    // Time state
    WorldTime world;
    float physical_time = 0.0f;
    float time_scale = 1.0f;
    IslandType current_island;

    // Tutorial state
    bool tutorial_complete = false;
    std::map<TutorialGoalId, TutorialGoal> tutorial_goals;
    bool axe_crafted = false;
    bool axe_attack_hints_spawned = false;
    bool hotbar_scroll_hint_dismissed = false;

    bool save(const std::string& path);
    bool load(const std::string& path);
    std::string find_island_path(const std::string& path);
    bool save_island(const std::string& path);
    std::unordered_map<unsigned int, Entity> load_island(const std::string& path, bool skip_player = false);
    void switch_islands(const IslandType& switch_to, const std::string& path);

    void on_key(const int key, int, const int action, int);
};
