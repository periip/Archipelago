#include "spawn_point_generator.hpp"

#include <cmath>

#include "common.hpp"
#include "map.hpp"
#include "randomizer.hpp"

void SpawnPointGenerator::initialize() {
    logger = Logger("SpawnPointGenerator", LoggerCategory::Core);
}

void SpawnPointGenerator::insert_aabb_to_spatial_hash(const vec2& position, const AABB& aabb, float scale,
                                                      float grid_spacing, SpatialHash& hash) {
    const vec2 top_left = position + aabb.top_left * scale;
    const vec2 bottom_right = position + aabb.bottom_right * scale;
    const float min_x = std::min(top_left.x, bottom_right.x);
    const float max_x = std::max(top_left.x, bottom_right.x);
    const float min_y = std::min(top_left.y, bottom_right.y);
    const float max_y = std::max(top_left.y, bottom_right.y);

    const int steps_x = static_cast<int>((max_x - min_x) / grid_spacing) + 1;
    const int steps_y = static_cast<int>((max_y - min_y) / grid_spacing) + 1;

    for (int i = 0; i < steps_x; i++) {
        for (int j = 0; j < steps_y; j++) {
            const float x = min_x + static_cast<float>(i) * grid_spacing;
            const float y = min_y + static_cast<float>(j) * grid_spacing;
            hash.insert({x, y});
        }
    }
}

bool SpawnPointGenerator::check_aabb_collision(const vec2& position, const AABB& aabb, float scale, float spacing,
                                               const SpatialHash& hash) {
    const vec2 top_left = position + aabb.top_left * scale;
    const vec2 bottom_right = position + aabb.bottom_right * scale;
    const float min_x = std::min(top_left.x, bottom_right.x);
    const float max_x = std::max(top_left.x, bottom_right.x);
    const float min_y = std::min(top_left.y, bottom_right.y);
    const float max_y = std::max(top_left.y, bottom_right.y);
    const int steps_x = static_cast<int>((max_x - min_x) / spacing) + 1;
    const int steps_y = static_cast<int>((max_y - min_y) / spacing) + 1;

    for (int i = 0; i < steps_x; i++) {
        for (int j = 0; j < steps_y; j++) {
            if (hash.has_neighbour({min_x + static_cast<float>(i) * spacing, min_y + static_cast<float>(j) * spacing},
                                   spacing)) {
                return true;
            }
        }
    }
    return false;
}

// TODO(Perry): creatures for now, resources later
// only spawn a creature nearby?
// how would I update the zone?
// maybe turn vector into map?????????????
vec2 SpawnPointGenerator::get_random_valid_position(const std::string& type, const AABB& /*aabb */, float /*scale*/) {
    std::vector<std::reference_wrapper<CreatureZone>> matching_zones;
    for (CreatureZone& zone : creature_zones) {
        if (zone.type == type) {
            matching_zones.push_back(std::ref(zone));
        }
    }

    if (matching_zones.empty()) {
        logger.error("No creature zones found for type: %s", type.c_str());
        return {-1.f, -1.f};
    }

    CreatureZone& selected_zone =
        matching_zones[Randomizer::get_random_int(0, static_cast<int>(matching_zones.size()) - 1)].get();
    if (selected_zone.cached_points.empty()) {
        logger.error("No cached points for type: %s", type.c_str());
        return {-1.f, -1.f};
    }

    return selected_zone
        .cached_points[Randomizer::get_random_int(0, static_cast<int>(selected_zone.cached_points.size()) - 1)];
}

std::vector<vec2> SpawnPointGenerator::generate_creature_points(const std::string& type, const AABB& aabb,
                                                                float scale) {
    std::vector<vec2> selected_cells;
    bool found_any = false;

    // Build all candidate cells
    for (CreatureZone& zone : creature_zones) {
        if (zone.type != type) {
            continue;
        }
        found_any = true;
        if (!zone.is_tiles_cached) {
            zone.cached_tiles = get_valid_tiles(zone, aabb, scale);
            zone.is_tiles_cached = true;
        }
        if (!zone.is_points_cached) {
            const float density = 0.5f;
            const std::vector<vec2> candidate_cells = generate_poisson_disk(zone, aabb, scale, density, zone.max_count);
            std::vector<vec2> valid_points;
            // Factors in AABB checks for persistent spatial hash (compared to existing entities)
            for (const auto& candidate : candidate_cells) {
                if (!check_aabb_collision(candidate, aabb, scale, MIN_SPACING, spatial_hash)) {
                    insert_aabb_to_spatial_hash(candidate, aabb, scale, MIN_SPACING, spatial_hash);
                    valid_points.push_back(candidate);
                }
            }

            zone.cached_points = valid_points;
            zone.is_points_cached = true;
        }
        selected_cells.insert(selected_cells.end(), zone.cached_points.begin(), zone.cached_points.end());
    }

    if (!found_any) {
        logger.warn("No creature zones found for type: %s", type.c_str());
        return {};
    }
    if (selected_cells.empty()) {
        logger.warn("No candidate spawn points found for creature type: %s", type.c_str());
        return {};
    }

    logger.info("Generated %d spawn points for creature type: %s", static_cast<int>(selected_cells.size()),
                type.c_str());
    return selected_cells;
}

std::vector<vec2> SpawnPointGenerator::generate_resource_points(const std::string& type, const AABB& aabb,
                                                                float scale) {
    std::vector<vec2> candidate_cells;
    bool found_any = false;

    // Build all candidate cells
    for (ResourceZone& zone : resource_zones) {
        if (zone.type != type) {
            continue;
        }
        found_any = true;
        if (!zone.is_tiles_cached) {
            zone.cached_tiles = get_valid_tiles(zone, aabb, scale);
            zone.is_tiles_cached = true;
        }
        if (!zone.is_points_cached) {
            zone.cached_points = generate_poisson_disk(zone, aabb, scale, zone.density);
            zone.is_points_cached = true;
        }
        candidate_cells.insert(candidate_cells.end(), zone.cached_points.begin(), zone.cached_points.end());
    }

    if (!found_any) {
        logger.warn("No resource zones found for type: %s", type.c_str());
        return {};
    }
    if (candidate_cells.empty()) {
        logger.warn("No candidate spawn points found for resource type: %s", type.c_str());
        return {};
    }

    std::vector<vec2> selected_cells;
    // Factors in AABB checks for persistent spatial hash (compared to existing entities)
    for (const auto& candidate : candidate_cells) {
        if (!check_aabb_collision(candidate, aabb, scale, MIN_SPACING, spatial_hash)) {
            insert_aabb_to_spatial_hash(candidate, aabb, scale, MIN_SPACING, spatial_hash);
            selected_cells.push_back(candidate);
        }
    }

    logger.info("Generated %d spawn points for resource type: %s", static_cast<int>(selected_cells.size()),
                type.c_str());
    return selected_cells;
}

// Factors in AABB checks for local spatial hash (compared to same type entities)
// std::vector<vec2> SpawnPointGenerator::generate_random(const SpawnZone& zone, const AABB& aabb, float scale) {
//     // Factor in density (lower density = larger spacing needed)
//     std::vector<vec2> accepted;
//     SpatialHash local_hash(TILE_SIZE);

//     const std::vector<ivec2>& valid_tiles = zone.cached_tiles;

//     const int max_entities = static_cast<int>(static_cast<float>(valid_tiles.size()) * zone.density);
//     const int MAX_ATTEMPTS = max_entities * 10;

//     for (int k = 0; k < MAX_ATTEMPTS && static_cast<int>(accepted.size()) < max_entities; k++) {
//         // Find random valid point
//         const ivec2 random_tile_coord =
//             valid_tiles[Randomizer::get_random_int(0, static_cast<int>(valid_tiles.size()) - 1)];
//         const int random_offset_x = Randomizer::get_random_int(0, TILE_SIZE - 1);
//         const int random_offset_y = Randomizer::get_random_int(0, TILE_SIZE - 1);
//         const vec2 candidate =
//             vec2(random_tile_coord) * static_cast<float>(TILE_SIZE) + vec2(random_offset_x, random_offset_y);

//         auto spacing = static_cast<float>(zone.min_spacing);
//         if (check_aabb_collision(candidate, aabb, scale, spacing, local_hash)) {
//             continue;
//         }

//         insert_aabb_to_spatial_hash(candidate, aabb, scale, spacing, local_hash);
//         accepted.push_back(candidate);
//     }

//     return accepted;
// }

// Based off https://www.cs.ubc.ca/~rbridson/docs/bridson-siggraph07-poissondisk.pdf
// Will likely fail if there's too many invalid tiles
// TODO(Leave)(Perry): should factor in AABB checks for spatial hash, should be fine if there's enough spacing
std::vector<vec2> SpawnPointGenerator::generate_poisson_disk(const SpawnZone& zone, const AABB& aabb, float scale,
                                                             float density, int max_count) {
    // Density inversely proportional to spacing
    const float spacing = static_cast<float>(zone.min_spacing) / density;
    std::vector<vec2> accepted;
    std::vector<vec2> active;
    SpatialHash local_hash(TILE_SIZE);

    const std::vector<ivec2>& valid_tiles = zone.cached_tiles;

    // Find random valid first point
    const ivec2 random_tile_coord =
        valid_tiles[Randomizer::get_random_int(0, static_cast<int>(valid_tiles.size()) - 1)];
    const int random_offset_x = Randomizer::get_random_int(0, TILE_SIZE - 1);
    const int random_offset_y = Randomizer::get_random_int(0, TILE_SIZE - 1);
    const vec2 first = vec2(random_tile_coord) * static_cast<float>(TILE_SIZE) + vec2(random_offset_x, random_offset_y);

    accepted.push_back(first);
    active.push_back(first);
    local_hash.insert(first);

    while (!active.empty()) {
        if (max_count > 0 && static_cast<int>(accepted.size()) >= max_count) {
            logger.info("Reached max count of %d for zone type: %s", max_count, zone.type.c_str());
            break;
        }

        const int idx = Randomizer::get_random_int(0, static_cast<int>(active.size()) - 1);
        const vec2 origin = active[idx];

        bool found = false;

        // Try ATTEMPTS times to find valid point in radius r and 2r around origin
        const int ATTEMPTS = 30;
        for (int k = 0; k < ATTEMPTS; k++) {
            const vec2 candidate = random_annulus_point(origin, spacing);

            if (!in_zone(candidate, zone)) {
                continue;
            }

            if (!is_valid_spawn(candidate, zone, aabb, scale)) {
                continue;
            }

            // TODO(Leave)(Perry): this only checks current position - should fix to use AABB later too, but redundant
            // since checked by is_valid_spawn
            if (local_hash.has_neighbour(candidate, spacing)) {
                continue;
            }

            local_hash.insert(candidate);
            accepted.push_back(candidate);
            active.push_back(candidate);
            found = true;
            break;
        }

        // If point too far or not valid, remove from active list
        if (!found) {
            active.erase(active.begin() + idx);
        }
    }

    return accepted;
}

bool SpawnPointGenerator::in_zone(const vec2& p, const SpawnZone& zone) const {
    return p.x >= zone.x && p.x <= zone.x + zone.width && p.y >= zone.y && p.y <= zone.y + zone.height;
}

vec2 SpawnPointGenerator::random_annulus_point(const vec2& origin, float radius) const {
    // Generate random point in ring between radius and 2*radius
    const float angle = Randomizer::get_random_float(0.f, 2.f * pi<float>());
    const float dist = Randomizer::get_random_float(radius, 2.f * radius);

    return {origin.x + dist * std::cos(angle), origin.y + dist * std::sin(angle)};
}

bool SpawnPointGenerator::is_valid_layer(vec2 pos, const std::vector<std::string>& layers) {
    bool is_valid = false;

    // TODO(Urgent)(Perry): I think this is wrong, have to test later. Doesn't seem to be making problems rn
    for (const std::string& layer : layers) {
        is_valid |= Map::get_instance()->get_tile_layer(Map::get_instance()->get_tile_coords(pos)) == layer;
    }

    return is_valid;
}

std::vector<ivec2> SpawnPointGenerator::get_valid_tiles(const SpawnZone& zone, const AABB& aabb, float scale) {
    std::vector<ivec2> valid_tiles;
    const int cols = static_cast<int>(zone.width / TILE_SIZE) + 1;
    const int rows = static_cast<int>(zone.height / TILE_SIZE) + 1;

    for (int i = 0; i < cols; i++) {
        for (int j = 0; j < rows; j++) {
            const float x = zone.x + static_cast<float>(i) * TILE_SIZE;
            const float y = zone.y + static_cast<float>(j) * TILE_SIZE;
            if (is_valid_spawn({x, y}, zone, aabb, scale)) {
                valid_tiles.push_back(Map::get_instance()->get_tile_coords(
                    {x, static_cast<float>(Map::get_instance()->get_map_height()) - y}));
            }
        }
    }
    return valid_tiles;
}

bool SpawnPointGenerator::is_valid_spawn(vec2 pos, const SpawnZone& zone, const AABB& aabb, float scale) {
    const vec2 top_left = aabb.top_left * scale;
    const vec2 top_right = aabb.top_right * scale;
    const vec2 bottom_left = aabb.bottom_left * scale;
    const vec2 bottom_right = aabb.bottom_right * scale;

    // const AABB scaled_aabb = {aabb.top_left * scale, aabb.top_right * scale, aabb.bottom_left * scale,
    //                         aabb.bottom_right * scale};

    const std::vector<vec2> check_points = {pos, pos + top_left, pos + top_right, pos + bottom_left,
                                            pos + bottom_right};

    for (const vec2& check_pos : check_points) {
        if (!is_valid_layer(check_pos, zone.layers)) {
            return false;
        }

        if (Map::get_instance()->check_partial(Map::get_instance()->get_tile_coords(check_pos))) {
            return false;
        }

        // TODO(Leave) Would prevent creatures spawning in stuff but this is super expensive function and REDUCES fps,
        // need more effiecent caching if (Map::get_instance()->is_collidable(scaled_aabb, pos)) {
        //     return false;
        // }
    }

    return true;
}

void SpawnPointGenerator::add_creature_zone(const CreatureZone& creature_zone) {
    creature_zones.push_back(creature_zone);
}

void SpawnPointGenerator::add_resource_zone(const ResourceZone& resource_zone) {
    resource_zones.push_back(resource_zone);
}

// Getter functions removed - use direct iteration in generate_*_points() instead
// to ensure cache modifications persist to the original zones

SpatialHash& SpawnPointGenerator::get_spatial_hash() {
    return spatial_hash;
}

const SpatialHash& SpawnPointGenerator::get_spatial_hash() const {
    return spatial_hash;
}

// void SpawnPointGenerator::build_valid_tiles_cache(const std::string& type, const AABB& aabb, float scale) {
//     for (const SpawnZone& zone : get_creature_zones_by_type(type)) {
//         const std::string cache_key = zone.type + zone.category;
//         if (valid_tiles_cache.count(cache_key) == 0) {
//             valid_tiles_cache[cache_key] = get_valid_tiles(zone, aabb, scale);
//         }
//     }
// }
