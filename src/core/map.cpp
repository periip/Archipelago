#include "core/map.hpp"

#include "core/common.hpp"
#include "systems/render_system.hpp"

Map::Map() : map_image(texture_path("island.png"), true) {}

void Map::initialize() {
    logger = Logger("Map", LoggerCategory::Core);
    const auto& map_texture =
        RenderSystem::get_instance()->query_texture("island");
    raw_map_glid = map_texture.get_id();
    textured_map_glid =
        RenderSystem::get_instance()->pre_render_map(map_texture);

    // Use data directly for cache coherent
    auto data = map_image.get_raw_data();
    auto map_width = map_image.get_width();
    auto map_height = map_image.get_height();
    auto data_length = map_width * map_height * 4;
    for (int idx = 0; idx < data_length; idx += 4) {
        vec3 color(data[idx], data[idx + 1], data[idx + 2]);
        Tile tile = find_tile_by_color(color);
        tile_storage[(TileType)tile.type].push_back(
            ivec2((idx / 4) % map_width, (idx / 4) / map_width));
    }
    logger.info("Map initialized successfully");
}

bool Map::is_walkable(vec2 hitbox_size, vec2 position) {
    vec2 tl = position + vec2(-hitbox_size.x / 2.f, hitbox_size.y / 2.f);
    vec2 tr = position + vec2(hitbox_size.x / 2.f, hitbox_size.y / 2.f);
    vec2 bl = position + vec2(-hitbox_size.x / 2.f, -hitbox_size.y / 2.f);
    vec2 br = position + vec2(hitbox_size.x / 2.f, -hitbox_size.y / 2.f);
    return is_boundary(tl) && is_boundary(tr) && is_boundary(bl) &&
           is_boundary(br);
}

bool Map::is_boundary(vec2 position) {
    ivec2 tile_coords((int)glm::floor(position.x), (int)glm::floor(position.y));
    Tile tile = get_tile(tile_coords);
    return tile.is_walkable;
}

Tile Map::get_tile(ivec2 tile_coords) {
    Pixel pixel = map_image.get_pixel(tile_coords.x, tile_coords.y);
    return find_tile_by_color(vec3(pixel.r, pixel.g, pixel.b));
}

Tile Map::find_tile_by_color(vec3 color) {
    for (Tile tile : tile_list) {
        if (tile.color == color) {
            return tile;
        }
    }
    logger.error(format("Tile cannot be found (received color %s)",
                        to_string(color).c_str()));
    return tile_list[0];
}

std::vector<ivec2>& Map::get_all_tiles(TileType type) {
    if (tile_storage.count(type) == 0) {
        tile_storage[type] = std::vector<ivec2>();
    }
    return tile_storage[type];
}
