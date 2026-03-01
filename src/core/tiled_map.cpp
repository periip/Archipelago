// NOLINT(clang-analyzer-optin.portability.UnixAPI)
#include <filesystem>

#include "core/utilities.hpp"

#define CUTE_TILED_IMPLEMENTATION
#include "core/randomizer.hpp"
#include "systems/render_system.hpp"
#include "tiled_map.hpp"

void TiledMap::initialize() {
    logger = Logger("TiledMap", LoggerCategory::Core);
    init_map();
    RenderSystem::get_instance()->pre_render_map(map->width * map->tilewidth, map->height * map->tileheight);
}

void TiledMap::prepare_tile_instances() {
    const cute_tiled_layer_t* temp_layer = layer;

    while (temp_layer) {
        if (!temp_layer->data) {
            temp_layer = temp_layer->next;
            continue;
        }

        for (int i = 0; i < map->width; i++) {
            for (int j = 0; j < map->height; j++) {
                const int raw_id = temp_layer->data[i * map->width + j];
                const int tile_id = raw_id & 0x1FFFFFFF;  // strip flip flags

                if (tile_id == 0) {
                    continue;
                }

                const Tileset* tex_to_use = nullptr;
                for (auto& tex : tilesets) {
                    if (tile_id >= tex.firstgid && tile_id < tex.firstgid + tex.tilecount) {
                        tex_to_use = &tex;
                        break;
                    }
                }
                if (!tex_to_use) {
                    continue;
                }

                const int tileset_columns = tex_to_use->tileset_width / map->tilewidth;
                const ivec2 src = {(tile_id - tex_to_use->firstgid) % tileset_columns * map->tilewidth,
                                   (tile_id - tex_to_use->firstgid) / tileset_columns * map->tileheight};

                const auto& tile_instance =
                    TileInstance{tex_to_use->texture.get_id(), src, ivec2(map->tilewidth, map->tileheight),
                                 ivec2(j * map->tilewidth, i * map->tileheight)};
                tile_instances.push_back(tile_instance);
                tile_2d_map[i][j] = tile_instance;
            }
        }

        temp_layer = temp_layer->next;
    }
}

void TiledMap::build_collidable_set() {
    for (cute_tiled_tileset_t* ts = map->tilesets; ts; ts = ts->next) {
        cute_tiled_tile_descriptor_t* tile = ts->tiles;
        while (tile) {
            for (int p = 0; p < tile->property_count; p++) {
                const cute_tiled_property_t& prop = tile->properties[p];
                if (strcmp(prop.name.ptr, "collidable") == 0 && prop.data.boolean) {
                    collidable_gids.insert(ts->firstgid + tile->tile_index);
                    break;
                }
            }
            tile = tile->next;
        }
    }
}

void TiledMap::init_map() {
    const std::string path = assets_path() + "map.json";
    map = cute_tiled_load_map_from_file(path.c_str(), nullptr);

    if (!map) {
        logger.error("Error loading the map");
        return;
    }

    tile_2d_map.resize(map->width, std::vector<TileInstance>(map->height));

    layer = map->layers;

    cute_tiled_tileset_t* ts = map->tilesets;
    while (ts) {
        const auto image_path = std::filesystem::path(assets_path() + std::string(ts->image.ptr));
        auto extension_length = image_path.extension().string().size();
        std::string query_key = trim_path_prefix(image_path, std::filesystem::path(texture_path("")));
        query_key.erase(query_key.end() - static_cast<int64>(extension_length), query_key.end());

        const auto& tex = RenderSystem::get_instance()->query_texture(query_key);
        tilesets.push_back(Tileset{tex, ts->firstgid, ts->tilecount, ts->imagewidth, ts->imageheight});
        ts = ts->next;
    }

    // Build collidable GID lookup from tile custom properties
    build_collidable_set();

    // Cache all tile layers for collision queries
    collision_layer_width = map->width;
    collision_layer_height = map->height;
    const cute_tiled_layer_t* l = map->layers;
    while (l) {
        if (l->data) {
            all_layer_data.emplace_back(l->data, l->data + map->width * map->height);
        }
        l = l->next;
    }

    prepare_tile_instances();
}

const std::vector<TileInstance>& TiledMap::get_tile_instances() {
    return tile_instances;
}

bool TiledMap::is_tile_collidable_at(ivec2 tile_coords) const {
    if (tile_coords.x < 0 || tile_coords.x >= collision_layer_width || tile_coords.y < 0 ||
        tile_coords.y >= collision_layer_height) {
        return true;
    }

    const int idx = tile_coords.y * collision_layer_width + tile_coords.x;
    for (int i = (int)all_layer_data.size() - 1; i >= 0; i--) {
        const int gid = all_layer_data[i][idx] & 0x1FFFFFFF;
        if (gid != 0) {
            tile_coords.x, tile_coords.y, gid, i, (int)(collidable_gids.count(gid) > 0);
            return collidable_gids.count(gid) > 0;
        }
    }

    return false;
}

bool TiledMap::in_bounds(const vec2& vector) {
    return vector.x >= 0.f && vector.x < static_cast<float>(collision_layer_width * map->tilewidth) &&
           vector.y >= 0.f && vector.y < static_cast<float>(collision_layer_height * map->tileheight);
}

bool TiledMap::is_boundary(vec2 position) {
    // Flip Y: world has (0,0) at bottom-left, Tiled has (0,0) at top-left
    const float map_height_pixels = static_cast<float>(collision_layer_height * map->tileheight);
    const ivec2 tile_coords(
        static_cast<int>(glm::floor(position.x / static_cast<float>(map->tilewidth))),
        static_cast<int>(glm::floor((map_height_pixels - position.y) / static_cast<float>(map->tileheight))));
    return is_tile_collidable_at(tile_coords);
}

bool TiledMap::is_collidable(vec2 hitbox_size, vec2 position) {
    const vec2 tl = position + vec2(-hitbox_size.x / 2.f, hitbox_size.y / 2.f);
    const vec2 tr = position + vec2(hitbox_size.x / 2.f, hitbox_size.y / 2.f);
    const vec2 bl = position + vec2(-hitbox_size.x / 2.f, -hitbox_size.y / 2.f);
    const vec2 br = position + vec2(hitbox_size.x / 2.f, -hitbox_size.y / 2.f);

    if (!in_bounds(tl) || !in_bounds(tr) || !in_bounds(bl) || !in_bounds(br)) {
        return true;
    }

    return is_boundary(tl) || is_boundary(tr) || is_boundary(bl) || is_boundary(br);
}

vec2 TiledMap::get_random_valid_position() {
    const float world_w = static_cast<float>(collision_layer_width * map->tilewidth);
    const float world_h = static_cast<float>(collision_layer_height * map->tileheight);

    for (int i = 0; i < 25; i++) {
        const float x = Randomizer::get_random_float(0.f, world_w - 1.f);
        const float y = Randomizer::get_random_float(0.f, world_h - 1.f);

        // Convert world pos to Tiled tile coords (flip Y)
        const ivec2 tile_coords(static_cast<int>(glm::floor(x / static_cast<float>(map->tilewidth))),
                                static_cast<int>(glm::floor((world_h - y) / static_cast<float>(map->tileheight))));

        if (!is_tile_collidable_at(tile_coords)) {
            // Convert tile coords back to world pos (flip Y back)
            return {static_cast<float>(tile_coords.x * map->tilewidth) + map->tilewidth * 0.5f,
                    world_h - (static_cast<float>(tile_coords.y * map->tileheight) + map->tileheight * 0.5f)};
        }
    }

    return {world_w * 0.5f, world_h * 0.5f};
}
