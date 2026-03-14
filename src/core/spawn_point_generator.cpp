#include "spawn_point_generator.hpp"

#include "map.hpp"
#include "randomizer.hpp"

void SpawnPointGenerator::initialize() {
    logger = Logger("SpawnPointGenerator", LoggerCategory::Core);
}

// things to think about as I fall asleep
// think I need a way to cap or limit amount of spawns

// also lowkey the opengl window background green???
std::vector<vec2> SpawnPointGenerator::generate_grid(const std::string& type) {
    std::vector<SpawnZone> spawn_zones = get_spawn_zones_by_type(type);

    // lowkey I'm lazy and gotta test for now so only fetching first zone
    const SpawnZone& zone = spawn_zones[0];

    const int cols = static_cast<int>(zone.width / static_cast<float>(zone.min_spacing));
    const int rows = static_cast<int>(zone.height / static_cast<float>(zone.min_spacing));
    const int max_entities = cols * rows;

    // Build all candidate cells
    std::vector<vec2> cells;
    for (int j = 0; j < rows; j++) {
        for (int i = 0; i < cols; i++) {
            const vec2 pos = {zone.x + static_cast<float>(i * zone.min_spacing),
                              zone.y + static_cast<float>(j * zone.min_spacing)};
            if (!is_valid_layer(pos, zone.layers)) {
                continue;
            }
            cells.push_back(pos);
        }
    }

    // Shuffle and pick based on density
    std::shuffle(cells.begin(), cells.end(), Randomizer::get_internal_rng());
    const int count =
        std::min(static_cast<int>(static_cast<float>(max_entities) * zone.density), static_cast<int>(cells.size()));

    return {cells.begin(), cells.begin() + count};
}

bool SpawnPointGenerator::is_valid_layer(vec2 pos, const std::vector<std::string>& layers) {
    bool is_valid = false;
    const ivec2 tile_coords = Map::get_instance()->get_tile_coords(pos);
    for (const std::string& layer : layers) {
        is_valid |= Map::get_instance()->get_tile_layer(tile_coords) == layer;
    }

    return is_valid;
}

void SpawnPointGenerator::add_spawn_zone(const SpawnZone& spawn_zone) {
    spawn_zones.push_back(spawn_zone);
}

std::vector<SpawnZone> SpawnPointGenerator::get_spawn_zones_by_type(const std::string& type) {
    std::vector<SpawnZone> result;
    for (const SpawnZone& zone : spawn_zones) {
        if (zone.type == type) {
            result.push_back(zone);
        }
    }

    return result;
}
