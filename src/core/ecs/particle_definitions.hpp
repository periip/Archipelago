#pragma once

#include <array>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "components.hpp"

// Fields inspired by https://www.youtube.com/watch?v=ktahmsYDdQY&t=3s
struct ParticleDefinition {
    std::string type;  // reundant field?

    // burst - bunch of particles at once, stream - continuous stream of particles, field - equally distributed
    // particles across entire screen
    // If we could switch to enum, that would be great
    std::string generator_type;
    float generator_lifetime;  // 0 = infinite
    float lifetime;            // particle lifetime
    int particles_per_second;
    float start_time;

    float speed;
    float speed_range;
    float direction_range;  // +/- variation in direction from the initial direction (in degrees)
    vec2 direction;

    // Base spawn offset from emitter position and random per-axis jitter (+/- range)
    vec2 spawn_offset;
    vec2 spawn_offset_range;

    float angular_speed;
    float angular_speed_range;
    float angular_start_range;  // +/- variation in start angle (in degrees)

    float scaling_speed;
    float scaling_speed_range;
    float scaling_start_range;  // +/- variation in start scale

    float wobble_width;
    float wobble_speed;

    float flicker_on_time;
    float flicker_off_time;

    float opacity;

    EndTween end_tween;

    ParticleDefinition() = default;
    ParticleDefinition(const ParticleDefinition& other);
    ParticleDefinition& operator=(const ParticleDefinition& other);
};

extern std::unordered_map<std::string, ParticleDefinition> particle_definitions;

void load_particle_definitions(const std::string& path);
