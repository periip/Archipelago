// NOLINT(clang-analyzer-optin.portability.UnixAPI)
#define CUTE_TILED_IMPLEMENTATION
#include "tiled_map.hpp"

#include <algorithm>
#include <unordered_map>

#include "core/randomizer.hpp"
#include "player.hpp"
#include "systems/render_system.hpp"

void TiledMap::initialize() {
    logger = Logger("TiledMap", LoggerCategory::Core);
    init_map();
    init_tile_instances();
    init_collidable_set();
    init_tile_storage();
    init_layer_data();
    load_object_layers();
    RenderSystem::get_instance()->pre_render_map(map->width * map->tilewidth, map->height * map->tileheight);
}

void TiledMap::init_tile_instances() {
    const cute_tiled_layer_t* layer = map->layers;

    while (layer) {
        if (!layer->data) {
            layer = layer->next;
            continue;
        }

        for (int i = 0; i < map->height; i++) {
            for (int j = 0; j < map->width; j++) {
                const int raw_id = layer->data[i * map->width + j];
                const int tile_id = raw_id & 0x1FFFFFFF;  // strip tile orientation flags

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

                tile_instances.push_back(TileInstance{tex_to_use->texture.get_id(), src,
                                                      ivec2(map->tilewidth, map->tileheight),
                                                      ivec2(j * map->tilewidth, i * map->tileheight)});
            }
        }

        layer = layer->next;
    }
}

void TiledMap::init_tile_storage() {
    const cute_tiled_layer_t* layer = map->layers;
    while (layer) {
        if (!layer->data) {
            layer = layer->next;
            continue;
        }

        const std::string layer_name(layer->name.ptr);
        tile_storage[layer_name] = std::vector<vec2>();
        for (int y = 0; y < map->height; y++) {
            for (int x = 0; x < map->width; x++) {
                const int tile_id = layer->data[y * map->width + x] & 0x1FFFFFFF;  // strip tile orientation flags
                if (tile_id != 0 && !is_tile_collidable_at(ivec2(x, y))) {
                    const int world_x = x * map->tilewidth + map->tilewidth / 2;
                    const int world_y = (map_height - y - 1) * map->tileheight + map->tileheight / 2;
                    tile_storage[layer_name].emplace_back(vec2(world_x, world_y));
                }
            }
        }

        layer = layer->next;
    }
}

void TiledMap::init_layer_data() {
    const cute_tiled_layer_t* layer = map->layers;
    while (layer) {
        if (!layer->data) {
            layer = layer->next;
            continue;
        }

        layer_data.emplace_back(layer->data, layer->data + static_cast<ptrdiff_t>(map->width * map->height));
        layer = layer->next;
    }
}

void TiledMap::init_collidable_set() {
    for (const cute_tiled_tileset_t* ts = map->tilesets; ts; ts = ts->next) {
        const cute_tiled_tile_descriptor_t* tile = ts->tiles;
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

    const cute_tiled_tileset_t* ts = map->tilesets;
    while (ts) {
        const std::string image_path(ts->image.ptr);
        Image image(assets_path() + image_path, false);
        const Texture tex(image, vec2(map->tilewidth, map->tileheight), GL_NEAREST, GL_NEAREST, GL_CLAMP_TO_EDGE,
                          GL_CLAMP_TO_EDGE, ivec2(0, 0));
        tilesets.push_back(Tileset{tex, ts->firstgid, ts->tilecount, ts->imagewidth, ts->imageheight});
        ts = ts->next;
    }

    map_width = map->width;
    map_height = map->height;
}

const std::vector<TileInstance>& TiledMap::get_tile_instances() {
    return tile_instances;
}

bool TiledMap::is_tile_collidable_at(ivec2 tile_coords) const {
    if (tile_coords.x < 0 || tile_coords.x >= map_width || tile_coords.y < 0 || tile_coords.y >= map_height) {
        return true;
    }

    const int idx = tile_coords.y * map_width + tile_coords.x;
    for (int i = static_cast<int>(layer_data.size()) - 1; i >= 0; i--) {
        const int gid = layer_data[i][idx] & 0x1FFFFFFF;  // strip tile orientation flags
        if (gid != 0) {
            return collidable_gids.count(gid) > 0;
        }
    }

    return false;
}

bool TiledMap::in_bounds(const vec2& position) {
    return position.x >= 0.f && position.x < static_cast<float>(map_width * map->tilewidth) && position.y >= 0.f &&
           position.y < static_cast<float>(map_height * map->tileheight);
}

bool TiledMap::is_collidable_at(vec2 position) {
    // Flip Y: world has (0,0) at bottom-left, Tiled has (0,0) at top-left
    const auto map_height_pixels = static_cast<float>(map_height * map->tileheight);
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

    return is_collidable_at(tl) || is_collidable_at(tr) || is_collidable_at(bl) || is_collidable_at(br);
}

vec2 TiledMap::get_random_valid_position() {
    const float world_w = static_cast<float>(map_width * map->tilewidth);
    const float world_h = static_cast<float>(map_height * map->tileheight);

    for (int i = 0; i < 25; i++) {
        const float x = Randomizer::get_random_float(0.f, world_w - 1.f);
        const float y = Randomizer::get_random_float(0.f, world_h - 1.f);

        // Convert world pos to Tiled tile coords (flip Y)
        const ivec2 tile_coords(static_cast<int>(glm::floor(x / static_cast<float>(map->tilewidth))),
                                static_cast<int>(glm::floor((world_h - y) / static_cast<float>(map->tileheight))));

        if (!is_tile_collidable_at(tile_coords)) {
            // Convert tile coords back
            return {static_cast<float>(tile_coords.x * map->tilewidth) + static_cast<float>(map->tilewidth * 0.5f),
                    world_h - (static_cast<float>(tile_coords.y * map->tileheight) +
                               static_cast<float>(map->tileheight * 0.5f))};
        }
    }

    return {world_w * 0.5f, world_h * 0.5f};
}

std::vector<ivec2> TiledMap::get_collidable_tile_coords() const {
    std::vector<ivec2> result;
    for (int y = 0; y < map_height; y++) {
        for (int x = 0; x < map_width; x++) {
            if (is_tile_collidable_at({x, y})) {
                result.push_back(ivec2(x, y));
            }
        }
    }
    return result;
}

void TiledMap::load_object_layers() {
    const cute_tiled_layer_t* layer = map->layers;
    while (layer) {
        // Object layers have the object field
        if (!layer->objects) {
            layer = layer->next;
            continue;
        }
        const cute_tiled_object_t* obj = layer->objects;
        while (obj) {
            const std::string name(obj->name.ptr);
            if (name == "StartingPoint") {
                // Tiled Y is flipped compared to world space
                const auto map_height_pixels = static_cast<float>(map->height * map->tileheight);
                const auto x = static_cast<float>(obj->x);
                const float y = map_height_pixels - static_cast<float>(obj->y);
                g_player.set_world_spawn(x, y);
                logger.info("StartingPoint found at (%f, %f)", x, y);
            }
            obj = obj->next;
        }
        layer = layer->next;
    }
}

std::vector<vec2>& TiledMap::get_all_tiles(const std::string& name) {
    if (tile_storage.count(name) == 0) {
        logger.warn("Layer '%s' not found in tile storage", name.c_str());
        static std::vector<vec2> empty;
        return empty;
    }
    return tile_storage[name];
}

std::vector<vec2> TiledMap::get_valid_tiles(const std::string& name) {
    std::vector<vec2> structure_tiles = get_all_tiles("Structures");
    std::vector<vec2> house_tiles = get_all_tiles("House Ground");
    std::vector<vec2> valid_tiles = get_all_tiles(name);

    auto cmp = [](const vec2& a, const vec2& b) {  // vec2 needs comparator
        return a.x < b.x || (a.x == b.x && a.y < b.y);
    };

    std::sort(valid_tiles.begin(), valid_tiles.end(), cmp);
    std::sort(structure_tiles.begin(), structure_tiles.end(), cmp);
    std::sort(house_tiles.begin(), house_tiles.end(), cmp);

    valid_tiles = [&]() {
        std::vector<vec2> diff;
        std::set_difference(valid_tiles.begin(), valid_tiles.end(), structure_tiles.begin(), structure_tiles.end(),
                            std::back_inserter(diff), cmp);
        return diff;
    }();

    valid_tiles = [&]() {
        std::vector<vec2> diff;
        std::set_difference(valid_tiles.begin(), valid_tiles.end(), house_tiles.begin(), house_tiles.end(),
                            std::back_inserter(diff), cmp);
        return diff;
    }();

    return valid_tiles;
}

int TiledMap::get_tile_width() const {
    return map ? map->tilewidth : 0;
}

int TiledMap::get_tile_height() const {
    return map ? map->tileheight : 0;
}

int TiledMap::get_map_height_px() const {
    return map ? map_height * map->tileheight : 0;
}
