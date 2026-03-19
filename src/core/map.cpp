#define CUTE_TILED_IMPLEMENTATION
#include "map.hpp"

#include <sstream>

#include "core/ecs/registry.hpp"
#include "core/randomizer.hpp"
#include "player.hpp"
#include "render/anchors.hpp"
#include "render/sprite_handler.hpp"
#include "render/utilities.hpp"
#include "spawn_point_generator.hpp"
#include "systems/demo_system.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/puzzle/music_memory_puzzle_system.hpp"
#include "systems/render_system.hpp"

void Map::initialize() {
    logger = Logger("Map", LoggerCategory::Core);
    init_map();
    init_tile_instances();
    init_collidable_set();
    init_layer_data();
    init_tile_storage();
    init_tile_hitboxes();
    load_tile_debug_meshes();
    load_object_locations();
    load_spawn_zones();

    // TODO(Perry): implement tile y-sorting and precise collisions for certain layers and/or tiles
    RenderSystem::get_instance()->pre_render_map(get_map_width(), get_map_height(), tile_instances);
}

void Map::init_tile_instances() {
    const cute_tiled_layer_t* layer = map->layers;

    while (layer) {
        if (!layer->data) {
            layer = layer->next;
            continue;
        }

        for (int y = 0; y < map->height; y++) {
            for (int x = 0; x < map->width; x++) {
                const int raw_id = layer->data[y * map->width + x];
                const int tile_id = strip_flip_flags(raw_id);

                if (tile_id == 0) {
                    continue;
                }

                // Extract flip flags from highest 3 bits
                const bool h_flip = (raw_id & 0x80000000) != 0;
                const bool v_flip = (raw_id & 0x40000000) != 0;
                const bool diag_flip = (raw_id & 0x20000000) != 0;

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

                tile_instances.push_back(
                    TileInstance{tex_to_use->texture.get_id(), src, ivec2(map->tilewidth, map->tileheight),
                                 ivec2(x * map->tilewidth, y * map->tileheight), h_flip, v_flip, diag_flip});
            }
        }

        layer = layer->next;
    }
}

void Map::init_tile_storage() {
    for (int i = 0; i < static_cast<int>(layer_data.size()); i++) {
        for (int y = 0; y < map->height; y++) {
            for (int x = 0; x < map->width; x++) {
                const int idx = static_cast<int>(y) * map_columns + static_cast<int>(x);

                // checks from top to bottom whether the tile in layer i is visible
                // if true, add tile position to tile_storage, otherwise skip
                bool visible = true;
                for (int j = static_cast<int>(layer_data.size()) - 1; j > i; j--) {
                    const int gid = strip_flip_flags(layer_data[j].second[idx]);
                    visible &= gid == 0;
                }

                const int curr_layer_gid = strip_flip_flags(layer_data[i].second[idx]);
                if (curr_layer_gid != 0 && visible) {
                    const int world_x = x * map->tilewidth + map->tilewidth / 2;
                    const int world_y = (invert_rows(y) - 1) * map->tileheight + map->tileheight / 2;
                    tile_storage[layer_data[i].first].emplace_back(world_x, world_y);
                }
            }
        }
    }
}

// Might be better to just strip the flip flags in the layer data...
void Map::init_layer_data() {
    const cute_tiled_layer_t* layer = map->layers;
    while (layer) {
        if (!layer->data) {
            layer = layer->next;
            continue;
        }

        layer_data.emplace_back(
            layer->name.ptr,
            std::vector<int>(layer->data, layer->data + static_cast<ptrdiff_t>(map->width * map->height)));
        layer = layer->next;
    }
}

void Map::init_collidable_set() {
    for (const cute_tiled_tileset_t* ts = map->tilesets; ts; ts = ts->next) {
        const cute_tiled_tile_descriptor_t* tile = ts->tiles;
        while (tile) {
            for (int p = 0; p < tile->property_count; p++) {
                const cute_tiled_property_t& prop = tile->properties[p];
                if (strcmp(prop.name.ptr, "collidable") == 0 && prop.data.boolean) {
                    // tile->tile_index is the OFFSET from firstgid, which represents GID of first tile in tileset
                    // ts->firstgid + tile->tile_index is the tile GID

                    collidable_gids.insert(ts->firstgid + tile->tile_index);
                    break;
                }
            }
            tile = tile->next;
        }
    }
}

void Map::init_tile_hitboxes() {
    for (const cute_tiled_tileset_t* ts = map->tilesets; ts; ts = ts->next) {
        const cute_tiled_tile_descriptor_t* tile = ts->tiles;
        while (tile) {
            int gid = ts->firstgid + tile->tile_index;
            bool is_collidable = false;
            for (int p = 0; p < tile->property_count; p++) {
                const cute_tiled_property_t& prop = tile->properties[p];
                if (strcmp(prop.name.ptr, "collidable") == 0 && prop.data.boolean) {
                    // tile->tile_index is the OFFSET from firstgid, which represents GID of first tile in  tileset
                    is_collidable = true;
                    break;
                }
            }

            if (is_collidable) {
                // Parse through collision objects
                const cute_tiled_layer_t* layer = tile->objectgroup;
                while (layer) {
                    const cute_tiled_object_t* obj = layer->objects;
                    while (obj) {
                        // Note: Tiled's y-axis is inverted, (x, y) is top-left of object
                        const float x = obj->x;
                        const float y = invert_tile_y(obj->y);

                        const float center_x = x + obj->width / 2.f;
                        const float center_y = y - obj->height / 2.f;

                        const float offset_x = center_x - get_tile_width() / 2.f;
                        const float offset_y = center_y - get_tile_height() / 2.f;
                        tile_hitboxes[gid].emplace_back(vec2(obj->width, obj->height), true, vec2(offset_x, offset_y));
                        ;

                        obj = obj->next;
                    }
                    layer = layer->next;
                }
            }
            tile = tile->next;
        }
    }
}

void Map::init_map() {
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

    map_columns = map->width;
    map_rows = map->height;
}

const std::vector<TileInstance>& Map::get_tile_instances() {
    return tile_instances;
}

// bool Map::is_tile_collidable_at(vec2 pos, ivec2 tile_coords) const {
//     // Offsets by y map_columns rows and x columns, getting tile within layer_data
//     const int idx = tile_coords.y * map_columns + tile_coords.x;
//     for (int i = static_cast<int>(layer_data.size()) - 1; i >= 0; i--) {
//         const int gid = strip_flip_flags(layer_data[i].second[idx]);
//         if (gid != 0) {
//             // return collidable_gids.count(gid) > 0;  // checks if gid is collidable
//             bool is_colliding = false;
//             for (const auto& hitbox : tile_hitboxes.at(gid)) {
//                 Transform transform(pos);
//                 const mat3& model_matrix = to_optimized_model_matrix(transform);
//                 AABB box = PhysicsSystem::get_world_aabb(tile_hitbox, model_matrix);

//                 vec2 other_pos = get_world_coords(tile_coords);
//                 Transform other_transform(other_pos);
//                 const mat3& other_model_matrix = to_optimized_model_matrix(other_transform);
//                 AABB tile_box = PhysicsSystem::get_world_aabb(tile_hitbox, model_matrix);

//                 is_colliding |= PhysicsSystem::collides(tile_hitbox, world_aabb);
//             }
//             return is_colliding;
//         }
//     }

//     return false;
// }

bool Map::in_bounds(const vec2& position) {
    return position.x >= 0.f && position.x < static_cast<float>(get_map_width()) && position.y >= 0.f &&
           position.y < static_cast<float>(get_map_height());
}

// bool Map::is_collidable_at(vec2 position) {
//     return is_tile_collidable_at(get_tile_coords(position));
// }

// might want to pass in transform later
bool Map::is_collidable(AABB hitbox, vec2 position) {
    // const vec2 tl = position + vec2(-hitbox_size.x / 2.f, hitbox_size.y / 2.f);
    // const vec2 tr = position + vec2(hitbox_size.x / 2.f, hitbox_size.y / 2.f);
    // const vec2 bl = position + vec2(-hitbox_size.x / 2.f, -hitbox_size.y / 2.f);
    // const vec2 br = position + vec2(hitbox_size.x / 2.f, -hitbox_size.y / 2.f);

    // if (!in_bounds(tl) || !in_bounds(tr) || !in_bounds(bl) || !in_bounds(br)) {
    //     return true;
    // }

    // return is_collidable_at(tl) || is_collidable_at(tr) || is_collidable_at(bl) || is_collidable_at(br);

    // return is_tile_collidable_at()

    Transform transform(position);
    const mat3& model_matrix = to_optimized_model_matrix(transform);
    AABB box = PhysicsSystem::get_world_aabb(hitbox, model_matrix);

    // Get the query AABB extents to determine which tiles to check.
    const float min_x = std::min({box.top_left.x, box.top_right.x, box.bottom_left.x, box.bottom_right.x});
    const float max_x = std::max({box.top_left.x, box.top_right.x, box.bottom_left.x, box.bottom_right.x});
    const float min_y = std::min({box.top_left.y, box.top_right.y, box.bottom_left.y, box.bottom_right.y});
    const float max_y = std::max({box.top_left.y, box.top_right.y, box.bottom_left.y, box.bottom_right.y});

    // Check all tiles that this query AABB might overlap
    ivec2 tile_min = get_tile_coords(vec2(min_x, max_y));  // max y in tile_min bc of inverted tile_coords
    ivec2 tile_max = get_tile_coords(vec2(max_x, min_y));

    for (int tx = tile_min.x; tx <= tile_max.x; tx++) {
        for (int ty = tile_min.y; ty <= tile_max.y; ty++) {
            if (tx < 0 || tx >= map_columns || ty < 0 || ty >= map_rows) {
                continue;
            }

            const int idx = ty * map_columns + tx;
            for (int i = static_cast<int>(layer_data.size()) - 1; i >= 0; i--) {
                const int gid = strip_flip_flags(layer_data[i].second[idx]);
                if (gid != 0) {
                    auto it = tile_hitboxes.find(gid);
                    if (it == tile_hitboxes.end()) {
                        continue;
                    }

                    vec2 other_pos = get_world_coords(ivec2(tx, ty));
                    Transform other_transform(other_pos);
                    const mat3& other_model_matrix = to_optimized_model_matrix(other_transform);

                    for (const auto& tile_hitbox : it->second) {
                        AABB tile_box = PhysicsSystem::get_world_aabb(tile_hitbox, other_model_matrix);
                        if (PhysicsSystem::collides(box, tile_box)) {
                            return true;
                        }
                    }
                }
            }
        }
    }

    return false;
}

// vec2 Map::get_random_valid_position(vec2 hitbox_size) {
//     std::unordered_set<vec2, Vec2Hash> valid_set;

//     // Valid tiles are only grass ground and dirt ground, subject to change
//     std::vector<vec2> valid_grass = get_valid_tiles("Grass");
//     std::vector<vec2> valid_dirt = get_valid_tiles("Beach");

//     // Insert into set to remove duplicates
//     valid_set.insert(valid_grass.begin(), valid_grass.end());
//     valid_set.insert(valid_dirt.begin(), valid_dirt.end());

//     // Turn back into vector to access by index
//     std::vector<vec2> valid_pos(valid_set.begin(), valid_set.end());
//     for (int i = 0; i < 25; i++) {
//         auto test = valid_pos[Randomizer::get_random_int(0, static_cast<int>(valid_pos.size()) - 1)];
//         if (is_collidable(hitbox_size, test)) {
//             continue;
//         }
//         bool may_collide = false;
//         registry.colliders.for_each([&](const auto& entity, const auto&) {
//             if (registry.transforms.has(entity)) {
//                 const auto& transform = registry.transforms.get(entity);
//                 if (glm::length2(transform.position - test) < 128.f * 128.f) {
//                     may_collide = true;
//                     return;
//                 }
//             }
//         });
//         if (!may_collide) {
//             return test;
//         }
//     }

//     return {-1, -1};
// }

// std::vector<ivec2> Map::get_collidable_tile_coords() const {
//     std::vector<ivec2> result;
//     for (int y = 0; y < map_rows; y++) {
//         for (int x = 0; x < map_columns; x++) {
//             if (is_tile_collidable_at({x, y})) {
//                 result.emplace_back(x, y);
//             }
//         }
//     }
//     return result;
// }

void Map::load_object_locations() {
    const cute_tiled_layer_t* layer = map->layers;
    while (layer) {
        if (!layer->objects || strcmp(layer->name.ptr, "ObjectLocations") != 0) {
            layer = layer->next;
            continue;
        }
        const cute_tiled_object_t* obj = layer->objects;
        while (obj) {
            const std::string name(obj->name.ptr);
            const auto x = obj->x;
            const float y = static_cast<float>(get_map_height()) - obj->y;

            if (name == "starting_point") {
                g_player.set_world_spawn(x, y);
                logger.info("Starting point found at (%f, %f)", x, y);
            } else if (name == "music_puzzle") {
                MusicMemoryPuzzleSystem::get_instance()->set_position(x, y);
            } else if (name == "map") {
                DemoSystem::get_instance()->set_map_position(x, y);
            }
            obj = obj->next;
        }
        layer = layer->next;
    }
}

void Map::load_spawn_zones() {
    const cute_tiled_layer_t* layer = map->layers;
    while (layer) {
        if (!layer->objects || strcmp(layer->name.ptr, "SpawnZones") != 0) {
            layer = layer->next;
            continue;
        }
        const cute_tiled_object_t* obj = layer->objects;
        while (obj) {
            SpawnZone spawn_zone;

            // Set position and size from the Tiled object
            spawn_zone.x = obj->x;
            spawn_zone.y = invert_world_y(obj->y) - obj->height;  // makes object origin bottom left
            spawn_zone.width = obj->width;
            spawn_zone.height = obj->height;

            for (int p = 0; p < obj->property_count; p++) {
                const cute_tiled_property_t& prop = obj->properties[p];
                if (strcmp(prop.name.ptr, "category") == 0) {
                    spawn_zone.category = prop.data.string.ptr;
                } else if (strcmp(prop.name.ptr, "density") == 0) {
                    spawn_zone.density = prop.data.floating;
                } else if (strcmp(prop.name.ptr, "layers") == 0) {
                    spawn_zone.layers = parse_layers_from_string(prop.data.string.ptr);
                } else if (strcmp(prop.name.ptr, "min_spacing") == 0) {
                    spawn_zone.min_spacing = prop.data.integer;
                } else if (strcmp(prop.name.ptr, "type") == 0) {
                    spawn_zone.type = prop.data.string.ptr;
                }
            }

            SpawnPointGenerator::get_instance()->add_spawn_zone(spawn_zone);
            obj = obj->next;
        }
        layer = layer->next;
    }
}

void Map::load_tile_debug_meshes() {
    for (int tile_x = 0; tile_x < map_columns; tile_x++) {
        for (int tile_y = 0; tile_y < map_rows; tile_y++) {
            const ivec2 tile_coords = {tile_x, tile_y};
            const int idx = static_cast<int>(tile_coords.y) * map_columns + static_cast<int>(tile_coords.x);

            for (int i = static_cast<int>(layer_data.size()) - 1; i >= 0; i--) {
                const int gid = strip_flip_flags(layer_data[i].second[idx]);
                if (gid != 0) {
                    auto it = tile_hitboxes.find(gid);
                    if (it == tile_hitboxes.end()) {
                        continue;
                    }

                    for (const auto& tile_hitbox : it->second) {
                        auto entity = Entity();
                        registry.transforms.emplace(entity, get_world_coords(tile_coords), 0.f, vec2(1.f));
                        registry.debug_meshes.emplace(entity);
                        const Collider col = {tile_hitbox};
                        registry.colliders.insert(entity, col);
                    }
                }
            }
        }
    }
}

std::vector<std::string> Map::parse_layers_from_string(const std::string& layers_string) {
    std::vector<std::string> layers;
    std::stringstream ss(layers_string);
    std::string token;

    while (std::getline(ss, token, ',')) {
        layers.push_back(token);
    }

    return layers;
}

std::string Map::get_tile_layer(vec2 tile_coords) {
    const int idx = static_cast<int>(tile_coords.y) * map_columns + static_cast<int>(tile_coords.x);
    for (int i = static_cast<int>(layer_data.size()) - 1; i >= 0; i--) {
        const int gid = strip_flip_flags(layer_data[i].second[idx]);
        if (gid != 0) {
            return layer_data[i].first;
        }
    }
    return layer_data[0].first;
}

std::vector<vec2>& Map::get_all_tiles(const std::string& name) {
    if (tile_storage.count(name) == 0) {
        logger.warn("Layer '%s' not found in tile storage", name.c_str());
        static std::vector<vec2> empty;
        return empty;
    }
    return tile_storage[name];
}

std::vector<vec2> Map::get_valid_tiles(const std::string& name) {
    auto cmp = [](const vec2& a, const vec2& b) { return a.x < b.x || (a.x == b.x && a.y < b.y); };

    auto get_sorted = [&](const std::string& layer) {
        auto tiles = get_all_tiles(layer);
        std::sort(tiles.begin(), tiles.end(), cmp);
        return tiles;
    };

    auto subtract = [&](std::vector<vec2>& from, const std::vector<vec2>& exclude) {
        std::vector<vec2> diff;
        std::set_difference(from.begin(), from.end(), exclude.begin(), exclude.end(), std::back_inserter(diff), cmp);
        from = std::move(diff);
    };

    // want the difference between valid_tiles and all other tiles below
    auto valid_tiles = get_sorted(name);
    subtract(valid_tiles, get_sorted("Structures"));
    subtract(valid_tiles, get_sorted("Plants"));
    subtract(valid_tiles, get_sorted("Hills"));

    return valid_tiles;
}

int Map::get_tile_width() const {
    return map ? map->tilewidth : 0;
}

int Map::get_tile_height() const {
    return map ? map->tileheight : 0;
}

int Map::get_map_width() const {
    return map ? map_columns * map->tilewidth : 0;
}

int Map::get_map_height() const {
    return map ? map_rows * map->tileheight : 0;
}

float Map::invert_world_y(float y) const {
    return static_cast<float>(get_map_height()) - y;
}

int Map::invert_rows(int y) const {
    return map_rows - y;
}

int Map::invert_tile_y(int y) const {
    return get_tile_height() - y;
}

ivec2 Map::get_tile_coords(vec2 pos) {
    return {static_cast<int>(pos.x / static_cast<float>(map->tilewidth)),
            static_cast<int>(static_cast<float>(invert_world_y(pos.y)) / static_cast<float>(map->tileheight))};
}

vec2 Map::get_world_coords(ivec2 tile_coords) {
    // Tile coordinates are indexed from the map's top-left, while world space uses bottom-left origin.
    const float world_x = (static_cast<float>(tile_coords.x) + 0.5f) * static_cast<float>(map->tilewidth);
    const float world_y = (static_cast<float>(invert_rows(tile_coords.y)) - 0.5f) * static_cast<float>(map->tileheight);
    return vec2(world_x, world_y);
}

int Map::strip_flip_flags(int gid) const {
    return gid & 0x1FFFFFFF;
}

vec2 Map::get_closest_valid_position(vec2 position) {
    const float half_size = 0.1f / 2;
    if (!is_collidable(AABB(half_size, half_size, half_size, half_size), position)) {
        return position;
    }
    constexpr int MAX_RADIUS = 5;
    for (int radius = 1; radius <= MAX_RADIUS; radius++) {
        for (int dx = -radius; dx <= radius; dx++) {
            for (int dy = -radius; dy <= radius; dy++) {
                const vec2 candidate_position = position + vec2(dx, dy);
                if (!is_collidable(AABB(half_size, half_size, half_size, half_size), candidate_position)) {
                    return candidate_position;
                }
            }
        }
    }
    return position;
}
