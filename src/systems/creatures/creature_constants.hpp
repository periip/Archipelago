#pragma once

constexpr float WANDER_COOLDOWN = 100.f;
constexpr float SPAWN_COOLDOWN = 5000.f;

inline float SAFE_SCREEN_WIDTH = 900.f;
inline float SAFE_SCREEN_HEIGHT = 600.f;

constexpr float CREATURE_SPAWN_MARGIN = 50.f;  // Minimum distance from the edge of the map to spawn creatures

// Distance threshold to consider that a creature has arrived at its target position
constexpr float CLOSENESS_THRESHOLD = 0.25f;

// Distance threshold to consider that a creature has arrived at its target position
constexpr float MIN_DIR_LEN_SQ = 0.01f;

// Minimum distance squared for fleeing creatures to consider fleeing
constexpr float MIN_FLEE_DR_SQ = 0.01f;

constexpr float HEALTHBAR_SCALE = 0.25f * 0.25f;
constexpr float HEALTHBAR_OFFSET_Y = 0.5f;

// Minimum distance to consider that a creature is stuck
constexpr float STUCK_THRESHOLD = 0.01f;
// Time limit in milliseconds to consider a creature stuck
constexpr float STUCK_TIME_LIMIT = 2000.f;
constexpr float STUCK_SEARCH_RADIUS = 50.f;

constexpr float ATTACK_COOLDOWN = 1000.f;  // Time in milliseconds between attacks

constexpr float HEALTH_TO_FLEE_THRESHOLD = 1.0f;
constexpr float FLEE_DISTANCE = 50.f;

constexpr float REPOPULATE_INTERVAL = 10000.0f;

const uint16_t PATHFIND_STEP_SIZE = 8;
const uint16_t PATHFIND_DEPTH = 256;
