#pragma once

extern const float WANDER_COOLDOWN;
extern const float SPAWN_COOLDOWN;
extern const float DEAGGRO_COOLDOWN;
extern const float GLOBAL_CHASE_RANGE;

extern float SAFE_SCREEN_WIDTH;
extern float SAFE_SCREEN_HEIGHT;

extern const float CREATURE_SPAWN_MARGIN;  // Minimum distance from the edge of the map to spawn creatures

// Distance threshold to consider that a creature has arrived at its target position
extern const float CLOSENESS_THRESHOLD;

// Distance threshold to consider that a creature has arrived at its target position
extern const float MIN_DIR_LEN_SQ;

// Minimum distance squared for fleeing creatures to consider fleeing
extern const float MIN_FLEE_DR_SQ;

extern const float HEALTHBAR_SCALE;
extern const float HEALTHBAR_OFFSET_Y;

// Minimum distance to consider that a creature is stuck
extern const float STUCK_THRESHOLD;
// Time limit in milliseconds to consider a creature stuck
extern const float STUCK_TIME_LIMIT;
extern const float STUCK_SEARCH_RADIUS;

extern const float ATTACK_COOLDOWN;  // Time in milliseconds between attacks

extern const float HEALTH_TO_FLEE_THRESHOLD;
extern const float FLEE_DISTANCE;

extern const float REPOPULATE_INTERVAL;
