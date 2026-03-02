#include "core/map.hpp"

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "systems/render_system.hpp"

Map::Map() : map_image(texture_path("island.png"), true) {}

void Map::initialize() {
    logger = Logger("Map", LoggerCategory::Core);
    const auto& map_texture = RenderSystem::get_instance()->query_texture("island");
    raw_map_glid = map_texture.get_id();
    textured_map_glid = RenderSystem::get_instance()->pre_render_map(map_texture);

    // Use data directly for cache coherent
    auto data = map_image.get_raw_data();
    auto map_width = map_image.get_width();
    auto map_height = map_image.get_height();
    auto data_length = map_width * map_height * 4;
    for (int idx = 0; idx < data_length; idx += 4) {
        const vec3 color(data[idx], data[idx + 1], data[idx + 2]);
        Tile tile = find_tile_by_color(color);
        tile_storage[static_cast<TileType>(tile.type)].emplace_back((idx / 4) % map_width, (idx / 4) / map_width);
    }
    logger.info("Map initialized successfully");
}

bool Map::is_walkable(vec2 hitbox_size, vec2 position) {
    const vec2 tl = position + vec2(-hitbox_size.x / 2.f, hitbox_size.y / 2.f);
    const vec2 tr = position + vec2(hitbox_size.x / 2.f, hitbox_size.y / 2.f);
    const vec2 bl = position + vec2(-hitbox_size.x / 2.f, -hitbox_size.y / 2.f);
    const vec2 br = position + vec2(hitbox_size.x / 2.f, -hitbox_size.y / 2.f);

    if (!in_bounds(tl) || !in_bounds(tr) || !in_bounds(bl) || !in_bounds(br)) {
        return false;
    }

    return is_boundary(tl) && is_boundary(tr) && is_boundary(bl) && is_boundary(br);
}

bool Map::is_boundary(vec2 position) {
    const ivec2 tile_coords(static_cast<int>(glm::floor(position.x)), static_cast<int>(glm::floor(position.y)));
    const Tile tile = get_tile(tile_coords);
    return tile.is_walkable;
}

Tile Map::get_tile(ivec2 tile_coords) {
    const vec4 pixel = map_image.get_pixel(tile_coords.x, tile_coords.y);
    return find_tile_by_color(vec3(pixel.r, pixel.g, pixel.b));
}

bool Map::in_bounds(const vec2& vector) {
    return vector.x >= 0 && vector.x < static_cast<float>(map_image.get_width()) && vector.y >= 0 &&
           vector.y < static_cast<float>(map_image.get_height());
}

Tile Map::find_tile_by_color(vec3 color) {
    for (Tile tile : tile_list) {
        if (tile.color == color) {
            return tile;
        }
    }
    logger.error("Tile cannot be found (received color %s)", to_string(color));
    return tile_list[0];
}

std::vector<ivec2>& Map::get_all_tiles(TileType type) {
    if (tile_storage.count(type) == 0) {
        tile_storage[type] = std::vector<ivec2>();
    }
    return tile_storage[type];
}

vec2 Map::get_random_valid_position() {
    // try 25 times to find a place to walk to avoid posibilty of trying to look
    // forever

    const auto width = static_cast<float>(map_image.get_width());
    const auto height = static_cast<float>(map_image.get_height());
    for (int i = 0; i < 25; i++) {
        const float x = Randomizer::get_random_float(0, width - 1);
        const float y = Randomizer::get_random_float(0, height - 1);

        vec2 player_pos = g_player.transform().position;
        vec2 pos = vec2(x, y);
        const float distance_to_player = 2.5f;
        if (glm::distance2(pos, player_pos) < distance_to_player) {
            continue;
        }

        bool checkAgain = false;
        registry.transforms.for_each([&](const Entity& e, const Transform& transform) {
            if (e == g_player.entity()) {
                return;
            }

            float distSq = glm::distance2(transform.position, player_pos);
            if (distSq < (distance_to_player)) {
                checkAgain = true;
                return;
            }
        });
        if (checkAgain) {
            continue;
        }

        const ivec2 tile_coords(static_cast<int>(glm::floor(x)), static_cast<int>(glm::floor(y)));
        const Tile t = get_tile(tile_coords);

        if (t.is_walkable) {
            return {x + 0.5f, y + 0.5f};
        }
    }
    return {width * 0.5f, height * 0.5f};
}

vec2 Map::get_closest_valid_position(vec2 position) {
    if (is_walkable(vec2(1.f, 1.f), position)) {
        return position;
    }
    constexpr int MAX_RADIUS = 5;
    for (int radius = 1; radius <= MAX_RADIUS; radius++) {
        for (int dx = -radius; dx <= radius; dx++) {
            for (int dy = -radius; dy <= radius; dy++) {
                const vec2 candidate_position = position + vec2(dx, dy);
                if (is_walkable(vec2(1.f, 1.f), candidate_position)) {
                    return candidate_position;
                }
            }
        }
    }
    return position;
}
