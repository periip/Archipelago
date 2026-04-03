#include "render/animation_state_handler.hpp"
#define CUTE_TILED_IMPLEMENTATION
#include <queue>
#include <sstream>

#include "core/ecs/item_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/randomizer.hpp"
#include "map.hpp"
#include "player.hpp"
#include "render/anchors.hpp"
#include "render/sprite_handler.hpp"
#include "render/utilities.hpp"
#include "spawn_point_generator.hpp"
#include "systems/demo_system.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/puzzle/moon_puzzle_system.hpp"
#include "systems/puzzle/music_memory_puzzle_system.hpp"
#include "systems/render_system.hpp"

void Map::initialize() {
    logger = Logger("Map", LoggerCategory::Core);
    init_map();
    init_layer_data();
    load_sortable_tiles();
    init_partial_tiles();
    init_tile_instances();
    init_tile_storage();
    init_tile_hitboxes();
    init_repaired_tile();
    init_repairable_tile();
    load_repaired_tiles();
    load_repairable_tiles();
    load_tile_debug_meshes();
    load_object_locations();
    load_fixed_spawn_locations();
    load_repairable_structs();
    load_spawn_zones();
    load_maze_tiles();

    // TODO(Leave)(Perry): implement tile y-sorting and precise collisions for certain layers and/or tiles
    RenderSystem::get_instance()->pre_render_map(get_map_width(), get_map_height(), tile_instances);
}

bool Map::position_in_bounds(const vec2& pos, const float& left_bound, const float& right_bound, const float& up_bound,
                             const float& down_bound) {
    return (pos.x <= right_bound && pos.x >= left_bound) && (pos.y <= up_bound && pos.y >= down_bound);
}

void Map::init_tile_instances() {
    const cute_tiled_layer_t* layer = map->layers;

    int layer_idx = 0;
    while (layer) {
        if (!layer->data) {
            layer = layer->next;
            continue;
        }

        for (int y = 0; y < map->height; y++) {
            for (int x = 0; x < map->width; x++) {
                const int raw_id = layer->data[y * map->width + x];
                const int gid = strip_flip_flags(raw_id);

                if (gid == 0 || sort_groups.find(gid) != sort_groups.end() ||
                    repairable_tiles.find(gid) != repairable_tiles.end()) {
                    continue;
                }

                constexpr uint32_t H_FLIP_FLAG = 0x80000000u;
                constexpr uint32_t V_FLIP_FLAG = 0x40000000u;
                constexpr uint32_t DIAG_FLIP_FLAG = 0x20000000u;

                // Extract flip flags from highest 3 bits
                const bool h_flip = (static_cast<uint32_t>(raw_id) & H_FLIP_FLAG) != 0;
                const bool v_flip = (static_cast<uint32_t>(raw_id) & V_FLIP_FLAG) != 0;
                const bool diag_flip = (static_cast<uint32_t>(raw_id) & DIAG_FLIP_FLAG) != 0;

                const Tileset* tex_to_use = nullptr;
                for (auto& tex : tilesets) {
                    if (gid >= tex.firstgid && gid < tex.firstgid + tex.tilecount) {
                        tex_to_use = &tex;
                        break;
                    }
                }
                if (!tex_to_use) {
                    continue;
                }

                const int tileset_columns = tex_to_use->tileset_width / map->tilewidth;
                const ivec2 src = {(gid - tex_to_use->firstgid) % tileset_columns * map->tilewidth,
                                   (gid - tex_to_use->firstgid) / tileset_columns * map->tileheight};

                tile_instances.push_back(
                    TileInstance{tex_to_use->texture.get_id(), src, ivec2(map->tilewidth, map->tileheight),
                                 ivec2(x * map->tilewidth, y * map->tileheight), h_flip, v_flip, diag_flip, layer_idx});
            }
        }
        layer_idx++;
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

void Map::init_partial_tiles() {
    for (const cute_tiled_tileset_t* ts = map->tilesets; ts; ts = ts->next) {
        const cute_tiled_tile_descriptor_t* tile = ts->tiles;
        while (tile) {
            const int gid = ts->firstgid + tile->tile_index;

            for (int p = 0; p < tile->property_count; p++) {
                const cute_tiled_property_t& prop = tile->properties[p];

                if (strcmp(prop.name.ptr, "partial_tile") == 0 && prop.data.boolean) {
                    // tile->tile_index is the OFFSET from firstgid, which represents GID of first tile in tileset
                    partial_tiles.push_back(gid);
                    break;
                }
            }
            tile = tile->next;
        }
    }
}

void Map::init_repairable_tile() {
    for (const cute_tiled_tileset_t* ts = map->tilesets; ts; ts = ts->next) {
        const cute_tiled_tile_descriptor_t* tile = ts->tiles;
        while (tile) {
            const int gid = ts->firstgid + tile->tile_index;

            for (int p = 0; p < tile->property_count; p++) {
                const cute_tiled_property_t& prop = tile->properties[p];

                if (strcmp(prop.name.ptr, "repairable_type") == 0 && prop.data.integer) {
                    // tile->tile_index is the OFFSET from firstgid, which represents GID of first tile in tileset
                    const int repair_type = prop.data.integer;
                    repairable_tiles[gid] = repair_type;
                    break;
                }
            }
            tile = tile->next;
        }
    }
}

void Map::init_repaired_tile() {
    for (const cute_tiled_tileset_t* ts = map->tilesets; ts; ts = ts->next) {
        const cute_tiled_tile_descriptor_t* tile = ts->tiles;
        while (tile) {
            const int gid = ts->firstgid + tile->tile_index;

            for (int p = 0; p < tile->property_count; p++) {
                const cute_tiled_property_t& prop = tile->properties[p];
                if (strcmp(prop.name.ptr, "repaired_type") == 0 && prop.data.integer) {
                    // tile->tile_index is the OFFSET from firstgid, which represents GID of first tile in tileset
                    const int repair_type = prop.data.integer;
                    repaired_to[gid] = repair_type;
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
            const int gid = ts->firstgid + tile->tile_index;
            bool is_collidable = false;
            for (int p = 0; p < tile->property_count; p++) {
                const cute_tiled_property_t& prop = tile->properties[p];
                if (strcmp(prop.name.ptr, "collidable") == 0 && prop.data.boolean) {
                    // tile->tile_index is the OFFSET from firstgid, which represents GID of first tile in tileset
                    is_collidable = true;
                    break;
                }
            }

            if (is_collidable) {
                // Parse through collision objects
                const cute_tiled_layer_t* layer = tile->objectgroup;
                // ILL ONLY ENABLE IF RLLY NEEDED, itll RLLY be a pain in the ass and remove all the properties from
                // tiles that shouldn't be collidable if (!layer) {
                //     // If no collision objects found, whole tile is collidable
                //     tile_hitboxes[gid].emplace_back(vec2(map->tilewidth, map->tileheight));
                // }
                while (layer) {
                    const cute_tiled_object_t* obj = layer->objects;
                    while (obj) {
                        // Note: Tiled's y-axis is inverted, (x, y) is top-left of object
                        const float x = obj->x;
                        const float y = invert_tile_y(obj->y);

                        const float center_x = x + obj->width / 2.f;
                        const float center_y = y - obj->height / 2.f;

                        const float offset_x = center_x - static_cast<float>(get_tile_width()) / 2.f;
                        const float offset_y = center_y - static_cast<float>(get_tile_height()) / 2.f;
                        tile_hitboxes[gid].emplace_back(vec2(obj->width, obj->height), true, vec2(offset_x, offset_y));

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

Map::~Map() {
    cute_tiled_free_map(map);
}

const std::vector<TileInstance>& Map::get_tile_instances() {
    return tile_instances;
}

bool Map::in_bounds(const vec2& position) {
    return position.x >= 0.f && position.x < static_cast<float>(get_map_width()) && position.y >= 0.f &&
           position.y < static_cast<float>(get_map_height());
}

bool Map::in_maze(const std::string& maze_name) {
    if (mazes.find(maze_name) == mazes.end()) {
        return false;
    }
    for (const MapRegion& mr : mazes.at(maze_name).map_regions) {
        if (position_in_bounds(g_player.transform().position, mr.left_bound, mr.right_bound, mr.up_bound,
                               mr.down_bound)) {
            return true;
        }
    }
    return false;
}

// might want to pass in transform later
bool Map::is_collidable(AABB hitbox, vec2 position) {
    if (!hitbox.block_movement) {
        return false;
    }
    const Transform transform(position);
    const mat3& model_matrix = to_optimized_model_matrix(transform);
    const AABB box = PhysicsSystem::get_world_aabb(hitbox, model_matrix);

    // Get the four AABB corners to determine which tiles to check.
    const float min_x = std::min({box.top_left.x, box.top_right.x, box.bottom_left.x, box.bottom_right.x});
    const float max_x = std::max({box.top_left.x, box.top_right.x, box.bottom_left.x, box.bottom_right.x});
    const float min_y = std::min({box.top_left.y, box.top_right.y, box.bottom_left.y, box.bottom_right.y});
    const float max_y = std::max({box.top_left.y, box.top_right.y, box.bottom_left.y, box.bottom_right.y});

    // Check all tiles that this query AABB might overlap
    const ivec2 tile_min = get_tile_coords(vec2(min_x, max_y));  // max y in tile_min bc of inverted tile_coords
    const ivec2 tile_max = get_tile_coords(vec2(max_x, min_y));

    if (tile_min.x < 0 || tile_min.x >= map_columns || tile_min.y < 0 || tile_min.y >= map_rows) {
        return false;
    }
    for (int tx = tile_min.x; tx <= tile_max.x; tx++) {
        for (int ty = tile_min.y; ty <= tile_max.y; ty++) {
            // Only iterate until FIRST non-empty tile except when from top to bottom layer
            // If first non-empty tile is part of "Structures" layer, iterate until NEXT non-empty tile
            const int idx = ty * map_columns + tx;
            for (int i = static_cast<int>(layer_data.size()) - 1; i >= 0; i--) {
                const int gid = strip_flip_flags(layer_data[i].second[idx]);
                if (gid != 0) {
                    auto it = tile_hitboxes.find(gid);
                    if (it == tile_hitboxes.end()) {
                        if (layer_data[i].first == "Structures") {
                            continue;
                        }
                        break;
                    }

                    bool use_lower = false;

                    if (layer_data[i].first == "DesertSand" && i >= 1) {
                        for (int j = i - 1; j >= 0; j--) {
                            if (layer_data[j].first == "Water" && strip_flip_flags(layer_data[j].second[idx]) != 0) {
                                break;
                            } else if (layer_data[j].first != "Water") {
                                const int gid_lower = strip_flip_flags(layer_data[j].second[idx]);
                                if (gid_lower == 0) {
                                    continue;
                                }
                                if (tile_hitboxes.find(gid_lower) == tile_hitboxes.end()) {
                                    return false;
                                } else {
                                    use_lower = true;
                                    break;
                                }
                            }
                        }
                    }

                    if (use_lower) {
                        continue;
                    }

                    const vec2 other_pos = get_world_coords(ivec2(tx, ty));
                    const Transform other_transform(other_pos);
                    const mat3& other_model_matrix = to_optimized_model_matrix(other_transform);

                    for (const auto& tile_hitbox : it->second) {
                        const AABB tile_box = PhysicsSystem::get_world_aabb(tile_hitbox, other_model_matrix);
                        if (PhysicsSystem::collides(box, tile_box)) {
                            return true;
                        }
                    }
                    if (layer_data[i].first == "Structures") {
                        continue;
                    }
                    break;
                }
            }
        }
    }

    return false;
}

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
            object_locations[name] = vec2(x, y);

            obj = obj->next;
        }
        layer = layer->next;
    }
}

void Map::load_fixed_spawn_locations() {
    const cute_tiled_layer_t* layer = map->layers;
    while (layer) {
        if (!layer->objects || strcmp(layer->name.ptr, "FixedSpawnObjects") != 0) {
            layer = layer->next;
            continue;
        }
        const cute_tiled_object_t* obj = layer->objects;
        while (obj) {
            const std::string name(obj->name.ptr);
            const auto x = obj->x;
            const float y = static_cast<float>(get_map_height()) - obj->y;

            std::vector<vec2> fixed_spawn_locs = (fixed_object_locations.find(name) != fixed_object_locations.end())
                                                     ? fixed_object_locations[name]
                                                     : std::vector<vec2>{};

            fixed_spawn_locs.emplace_back(x, y);

            fixed_object_locations[name] = fixed_spawn_locs;
            obj = obj->next;
        }
        layer = layer->next;
    }
}

void Map::load_repairable_structs() {
    const cute_tiled_layer_t* layer = map->layers;
    while (layer) {
        if (!layer->objects || strcmp(layer->name.ptr, "RepairableStructs") != 0) {
            layer = layer->next;
            continue;
        }
        const cute_tiled_object_t* obj = layer->objects;
        while (obj) {
            const std::string name(obj->name.ptr);

            const float left_bound = obj->x;
            const float right_bound = left_bound + obj->width;
            const float up_bound = invert_world_y(obj->y);
            const float down_bound = up_bound - obj->height;

            std::string unrepaired_name = "";
            float offset_x = 0.f;
            float offset_y = 0.f;
            for (int p = 0; p < obj->property_count; p++) {
                const cute_tiled_property_t& prop = obj->properties[p];
                if (strcmp(prop.name.ptr, "unrepaired_name") == 0) {
                    unrepaired_name = prop.data.string.ptr;
                } else if (strcmp(prop.name.ptr, "offset_x") == 0) {
                    offset_x = prop.data.floating;
                } else if (strcmp(prop.name.ptr, "offset_y") == 0) {
                    offset_y = prop.data.floating;
                }
            }
            if (name != "") {
                const auto entity = Entity();
                registry.transforms.emplace(
                    entity, vec2(left_bound + offset_x, down_bound + obj->height / 2.f + offset_y), 0.f, vec2(1.f));
                registry.repairables.emplace(entity, REPAIR_REQS[name], unrepaired_name, 800.f, false,
                                             REPAIR_PREREQS[name]);
                std::vector<Entity> repair_tiles = {};

                for (const auto [tile_entity, pos] : tiles_to_repair) {
                    if (position_in_bounds(pos, left_bound, right_bound, up_bound, down_bound)) {
                        repair_tiles.push_back(tile_entity);
                    }
                }

                registry.repairable_structures.emplace(entity, repair_tiles);
                repair_structs[name] = entity;
            }

            obj = obj->next;
        }
        layer = layer->next;
    }
}

vec2 Map::get_object_location(const std::string& name) {
    return object_locations.at(name);
}

Maze Map::get_maze(const std::string& name) {
    if (mazes.find(name) != mazes.end()) {
        return mazes[name];
    }
    return {};
}

std::unordered_map<std::string, std::vector<vec2>> Map::get_fixed_spawn_locations() {
    return fixed_object_locations;
}

void Map::load_spawn_zones() {
    const cute_tiled_layer_t* layer = map->layers;
    while (layer) {
        if (!layer->objects || strstr(layer->name.ptr, "SpawnZones") == nullptr) {
            layer = layer->next;
            continue;
        }
        const cute_tiled_object_t* obj = layer->objects;
        while (obj) {
            if (strcmp(layer->name.ptr, "ResourceSpawnZones") == 0) {
                ResourceZone resource_zone;
                resource_zone.x = obj->x;
                resource_zone.y = invert_world_y(obj->y) - obj->height;  // makes object origin bottom left
                resource_zone.width = obj->width;
                resource_zone.height = obj->height;

                for (int p = 0; p < obj->property_count; p++) {
                    const cute_tiled_property_t& prop = obj->properties[p];
                    if (strcmp(prop.name.ptr, "layers") == 0) {
                        resource_zone.layers = parse_layers_from_string(prop.data.string.ptr);
                    } else if (strcmp(prop.name.ptr, "min_spacing") == 0) {
                        resource_zone.min_spacing = prop.data.integer;
                    } else if (strcmp(prop.name.ptr, "type") == 0) {
                        resource_zone.type = prop.data.string.ptr;
                    } else if (strcmp(prop.name.ptr, "density") == 0) {
                        resource_zone.density = prop.data.floating;
                    }
                }

                SpawnPointGenerator::get_instance()->add_resource_zone(resource_zone);
            } else if (strcmp(layer->name.ptr, "CreatureSpawnZones") == 0) {
                CreatureZone creature_zone;
                creature_zone.x = obj->x;
                creature_zone.y = invert_world_y(obj->y) - obj->height;  // makes object origin bottom left
                creature_zone.width = obj->width;
                creature_zone.height = obj->height;

                for (int p = 0; p < obj->property_count; p++) {
                    const cute_tiled_property_t& prop = obj->properties[p];
                    if (strcmp(prop.name.ptr, "layers") == 0) {
                        creature_zone.layers = parse_layers_from_string(prop.data.string.ptr);
                    } else if (strcmp(prop.name.ptr, "min_spacing") == 0) {
                        creature_zone.min_spacing = prop.data.integer;
                    } else if (strcmp(prop.name.ptr, "type") == 0) {
                        creature_zone.type = prop.data.string.ptr;
                    } else if (strcmp(prop.name.ptr, "max_count") == 0) {
                        creature_zone.max_count = prop.data.integer;
                    }
                }

                SpawnPointGenerator::get_instance()->add_creature_zone(creature_zone);
            }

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

            // Only iterate until FIRST non-empty tile from top to bottom layer
            // If first non-empty tile is part of "Structures" layer, iterate until NEXT non-empty tile
            for (int i = static_cast<int>(layer_data.size()) - 1; i >= 0; i--) {
                const int gid = strip_flip_flags(layer_data[i].second[idx]);
                if (gid != 0) {
                    auto it = tile_hitboxes.find(gid);
                    if (it == tile_hitboxes.end()) {
                        if (layer_data[i].first == "Structures") {
                            continue;
                        }
                        break;
                    }

                    for (const auto& tile_hitbox : it->second) {
                        auto entity = Entity();
                        const auto& t =
                            registry.transforms.emplace(entity, get_world_coords(tile_coords), 0.f, vec2(1.f));
                        const auto& model_matrix = to_optimized_model_matrix(t);
                        registry.static_transforms.insert(entity, {model_matrix});
                        registry.debug_meshes.emplace(entity);
                        const Collider col = {tile_hitbox, {}, true};
                        registry.colliders.insert(entity, col);
                    }
                    if (layer_data[i].first == "Structures") {
                        continue;
                    }
                    break;
                }
            }
        }
    }
}

void Map::load_sortable_tiles() {
    for (const cute_tiled_tileset_t* ts = map->tilesets; ts; ts = ts->next) {
        const cute_tiled_tile_descriptor_t* tile = ts->tiles;
        while (tile) {
            const int gid = ts->firstgid + tile->tile_index;

            for (int p = 0; p < tile->property_count; p++) {
                const cute_tiled_property_t& prop = tile->properties[p];
                if (strcmp(prop.name.ptr, "sort_group") == 0) {
                    const std::string sort_group = prop.data.string.ptr;
                    sort_groups[gid] = sort_group;
                    break;
                }
            }
            tile = tile->next;
        }
    }

    std::unordered_map<std::string, SortableTileGroup> sortable_tiles;

    // constexpr int H_FLIP_FLAG = 0x80000000;
    // constexpr int V_FLIP_FLAG = 0x40000000;
    // constexpr int DIAG_FLIP_FLAG = 0x20000000;

    for (int layer_idx = static_cast<int>(layer_data.size()) - 1; layer_idx >= 0; layer_idx--) {
        std::unordered_set<ivec2, IVec2Hash> visited;
        visited.reserve(static_cast<size_t>(map_columns) * static_cast<size_t>(map_rows));

        for (int tile_x = 0; tile_x < map_columns; tile_x++) {
            for (int tile_y = 0; tile_y < map_rows; tile_y++) {
                const ivec2 tile_coords = {tile_x, tile_y};
                const int idx = tile_coords.y * map_columns + tile_coords.x;
                if (visited.count(tile_coords) != 0) {
                    continue;
                }

                const int raw_gid = layer_data[layer_idx].second[idx];
                const int gid = strip_flip_flags(raw_gid);
                auto group_it = sort_groups.find(gid);
                if (gid == 0 || group_it == sort_groups.end()) {
                    continue;
                }

                const std::string group_name = group_it->second;
                const std::string instance_key = group_name + "_" + std::to_string(cluster_id++);
                std::vector<Entity> cluster_entities;
                float min_bottom_y = FLT_MAX;

                std::queue<ivec2> q;
                visited.insert(tile_coords);
                q.push(tile_coords);

                while (!q.empty()) {
                    const ivec2 curr = q.front();
                    q.pop();

                    if (curr.x < 0 || curr.x >= map_columns || curr.y < 0 || curr.y >= map_rows) {
                        continue;
                    }

                    const int curr_idx = curr.y * map_columns + curr.x;
                    const int curr_raw_gid = layer_data[layer_idx].second[curr_idx];
                    const int curr_gid = strip_flip_flags(curr_raw_gid);

                    auto curr_group_it = sort_groups.find(curr_gid);
                    if (curr_gid == 0 || curr_group_it == sort_groups.end() || curr_group_it->second != group_name) {
                        continue;
                    }

                    sortable_tiles[instance_key].sort_group = group_name;
                    sortable_tiles[instance_key].tiles.push_back(SortableTile{curr_gid, curr});

                    // const bool h_flip = (curr_raw_gid & H_FLIP_FLAG) != 0;
                    // const bool v_flip = (curr_raw_gid & V_FLIP_FLAG) != 0;
                    // const bool diag_flip = (curr_raw_gid & DIAG_FLIP_FLAG) != 0;

                    const Tileset* tex_to_use = nullptr;
                    for (auto& tex : tilesets) {
                        if (curr_gid >= tex.firstgid && curr_gid < tex.firstgid + tex.tilecount) {
                            tex_to_use = &tex;
                            break;
                        }
                    }
                    if (!tex_to_use) {
                        continue;
                    }

                    const int tileset_columns = tex_to_use->tileset_width / map->tilewidth;
                    const int tile_row = (curr_gid - tex_to_use->firstgid) / tileset_columns;
                    const int tile_col = (curr_gid - tex_to_use->firstgid) % tileset_columns;

                    const ivec2 src = {tile_col * map->tilewidth,
                                       tex_to_use->tileset_height - (tile_row + 1) * map->tileheight};

                    Texture tile_texture(tex_to_use->texture, vec2(map->tilewidth, map->tileheight),
                                         ivec2(map->tilewidth, map->tileheight), src);

                    // if (h_flip) {
                    //     scale.x *= -1.f;
                    // }
                    // if (v_flip) {
                    //     scale.y *= -1.f;
                    // }
                    auto entity = Entity();
                    // TODO(Urgent)(Perry): weird ass hack to get it to read the right tile, I gotta figure this out
                    registry.transforms.emplace(entity, get_world_coords(curr), 0.f, vec2(1.0, -1.0));
                    registry.sprites.insert(entity, SpriteHandler::create_sprite(tile_texture, LayerType::OBJECTS));
                    registry.map_sortables.emplace(entity, MapSortable{instance_key, 0.f});
                    cluster_entities.push_back(entity);

                    const vec2 world_pos = get_world_coords(curr);
                    const float tile_bottom_y = world_pos.y - static_cast<float>(map->tileheight) * 0.5f;
                    min_bottom_y = std::min(min_bottom_y, tile_bottom_y);

                    const ivec2 directions[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
                    for (const ivec2& dir : directions) {
                        const ivec2 neighbor = curr + dir;
                        if (neighbor.x < 0 || neighbor.x >= map_columns || neighbor.y < 0 || neighbor.y >= map_rows) {
                            continue;
                        }

                        const int n_idx = neighbor.y * map_columns + neighbor.x;
                        if (visited.count(neighbor) != 0) {
                            continue;
                        }

                        const int n_gid = strip_flip_flags(layer_data[layer_idx].second[n_idx]);
                        auto n_group_it = sort_groups.find(n_gid);
                        if (n_gid != 0 && n_group_it != sort_groups.end() && n_group_it->second == group_name) {
                            visited.insert(neighbor);
                            q.push(neighbor);
                        }
                    }
                }

                if (!cluster_entities.empty()) {
                    for (const Entity& entity : cluster_entities) {
                        registry.map_sortables.get(entity).bottom_y = min_bottom_y;
                    }
                }
            }
        }
    }

    logger.info("Loaded %d sortable groups", static_cast<int>(sortable_tiles.size()));
}

void Map::load_repaired_tiles() {
    for (int layer_idx = static_cast<int>(layer_data.size()) - 1; layer_idx >= 0; layer_idx--) {
        for (int tile_x = 0; tile_x < map_columns; tile_x++) {
            for (int tile_y = 0; tile_y < map_rows; tile_y++) {
                const ivec2 tile_coords = {tile_x, tile_y};
                const int idx = tile_coords.y * map_columns + tile_coords.x;

                const int raw_gid = layer_data[layer_idx].second[idx];
                const int gid = strip_flip_flags(raw_gid);

                auto repair_it = repaired_to.find(gid);

                if (gid == 0 || repair_it == repaired_to.end()) {
                    continue;
                }

                const int repair_type = repair_it->second;

                if (repaired_tex.find(repair_type) != repaired_tex.end()) {
                    continue;
                }

                const Tileset* tex_to_use = nullptr;
                for (auto& tex : tilesets) {
                    if (gid >= tex.firstgid && gid < tex.firstgid + tex.tilecount) {
                        tex_to_use = &tex;
                        break;
                    }
                }
                if (!tex_to_use) {
                    continue;
                }

                const int tileset_columns = tex_to_use->tileset_width / map->tilewidth;
                const int tile_row = (gid - tex_to_use->firstgid) / tileset_columns;
                const int tile_col = (gid - tex_to_use->firstgid) % tileset_columns;

                const ivec2 src = {tile_col * map->tilewidth,
                                   tex_to_use->tileset_height - (tile_row + 1) * map->tileheight};
                const Texture tile_texture(tex_to_use->texture, vec2(map->tilewidth, map->tileheight),
                                           ivec2(map->tilewidth, map->tileheight), src);

                repaired_tex[repair_type] = tile_texture;
            }
        }
    }
}

void Map::load_repairable_tiles() {
    for (int layer_idx = static_cast<int>(layer_data.size()) - 1; layer_idx >= 0; layer_idx--) {
        for (int tile_x = 0; tile_x < map_columns; tile_x++) {
            for (int tile_y = 0; tile_y < map_rows; tile_y++) {
                const ivec2 tile_coords = {tile_x, tile_y};
                const int idx = tile_coords.y * map_columns + tile_coords.x;

                const int raw_gid = layer_data[layer_idx].second[idx];
                const int gid = strip_flip_flags(raw_gid);

                auto repair_it = repairable_tiles.find(gid);

                if (gid == 0 || repair_it == repairable_tiles.end()) {
                    continue;
                }

                const int repair_type = repair_it->second;

                const Tileset* tex_to_use = nullptr;
                for (auto& tex : tilesets) {
                    if (gid >= tex.firstgid && gid < tex.firstgid + tex.tilecount) {
                        tex_to_use = &tex;
                        break;
                    }
                }
                if (!tex_to_use) {
                    continue;
                }

                const int tileset_columns = tex_to_use->tileset_width / map->tilewidth;
                const int tile_row = (gid - tex_to_use->firstgid) / tileset_columns;
                const int tile_col = (gid - tex_to_use->firstgid) % tileset_columns;

                const ivec2 src = {tile_col * map->tilewidth,
                                   tex_to_use->tileset_height - (tile_row + 1) * map->tileheight};
                Texture tile_texture(tex_to_use->texture, vec2(map->tilewidth, map->tileheight),
                                     ivec2(map->tilewidth, map->tileheight), src);

                const auto entity = Entity();

                // TODO(Urgent): weird ass hack to get it to read the right tile, I gotta figure this out
                registry.transforms.emplace(entity, get_world_coords(tile_coords), 0.f, vec2(1.0, -1.0));
                registry.sprites.insert(entity, SpriteHandler::create_sprite(tile_texture, LayerType::OBJECTS));
                registry.colliders.insert(entity, {{}, {}});
                registry.repairable_tiles.emplace(entity, repaired_tex[repair_type], tile_texture);
                tiles_to_repair[entity] = get_world_coords(ivec2(tile_x, tile_y));
            }
        }
    }
}

void Map::load_maze_tiles() {
    const cute_tiled_layer_t* layer = map->layers;
    while (layer) {
        if (!layer->objects || strcmp(layer->name.ptr, "Mazes") != 0) {
            layer = layer->next;
            continue;
        }
        const cute_tiled_object_t* obj = layer->objects;
        while (obj) {
            const std::string name(obj->name.ptr);

            const float left_bound = obj->x;
            const float right_bound = left_bound + obj->width;
            const float up_bound = invert_world_y(obj->y);
            const float down_bound = up_bound - obj->height;

            int entrance_dir = 0;
            int exit_dir = 0;
            int e_c = 8;
            std::string enemy = "SKELETON";
            for (int p = 0; p < obj->property_count; p++) {
                const cute_tiled_property_t& prop = obj->properties[p];
                if (strcmp(prop.name.ptr, "entrance_orientation") == 0) {
                    entrance_dir = prop.data.integer;
                } else if (strcmp(prop.name.ptr, "exit_orientation") == 0) {
                    exit_dir = prop.data.integer;
                } else if (strcmp(prop.name.ptr, "enemy_amount") == 0) {
                    e_c = prop.data.integer;
                } else if (strcmp(prop.name.ptr, "enemy_type") == 0) {
                    enemy = to_upper_case(prop.data.string.ptr);
                }
            }
            if (name != "") {
                std::unordered_map<vec2, bool> tile_states = {};
                for (int tile_x = 0; tile_x < map_columns; tile_x++) {
                    for (int tile_y = 0; tile_y < map_rows; tile_y++) {
                        const ivec2 tile_coords = {tile_x, tile_y};
                        const vec2 world_pos = get_world_coords(tile_coords);

                        if (position_in_bounds(world_pos, left_bound, right_bound, up_bound, down_bound)) {
                            tile_states[world_pos] = true;
                        }
                    }
                }

                const std::vector<MapRegion> map_regions = {{left_bound, right_bound, up_bound, down_bound}};

                mazes[name] = {entrance_dir, exit_dir, tile_states, map_regions, e_c, enemy};
            }

            obj = obj->next;
        }
        layer = layer->next;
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

std::string Map::get_tile_layer(vec2 pos) {
    const ivec2 tile_coords = get_tile_coords(pos);
    const int idx = tile_coords.y * map_columns + tile_coords.x;
    for (int i = static_cast<int>(layer_data.size()) - 1; i >= 0; i--) {
        const int gid = strip_flip_flags(layer_data[i].second[idx]);
        if (gid != 0) {
            return layer_data[i].first;
        }
    }
    return layer_data[0].first;
}

bool Map::check_partial(const vec2& tile_coords) {
    const int idx = static_cast<int>(tile_coords.y) * map_columns + static_cast<int>(tile_coords.x);
    for (int i = static_cast<int>(layer_data.size()) - 1; i >= 0; i--) {
        const int gid = strip_flip_flags(layer_data[i].second[idx]);
        if (gid != 0) {
            return find(partial_tiles.begin(), partial_tiles.end(), gid) != partial_tiles.end();
        }
    }

    return false;
}

void Map::update_repair_status(const std::string& struct_name, const bool repair_state) {
    {
        if (repair_structs.find(struct_name) != repair_structs.end()) {
            const Entity& repair_entity = repair_structs[struct_name];
            if (registry.repairables.has(repair_entity)) {
                registry.repairables.get(repair_entity).repaired = repair_state;
            }
        }
    }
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

float Map::invert_tile_y(float y) const {
    return static_cast<float>(get_tile_height()) - y;
}

int Map::invert_rows(int y) const {
    return map_rows - y;
}

ivec2 Map::get_tile_coords(vec2 pos) {
    return {static_cast<int>(pos.x / static_cast<float>(map->tilewidth)),
            static_cast<int>(static_cast<float>(invert_world_y(pos.y)) / static_cast<float>(map->tileheight))};
}

vec2 Map::get_world_coords(ivec2 tile_coords) {
    // Tile coordinates are indexed from the map's top-left, while world space uses bottom-left origin.
    const float world_x = (static_cast<float>(tile_coords.x) + 0.5f) * static_cast<float>(map->tilewidth);
    const float world_y = (static_cast<float>(invert_rows(tile_coords.y)) - 0.5f) * static_cast<float>(map->tileheight);
    return {world_x, world_y};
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

void Map::reset() {
    // registry.repairable_structures.for_each([&](const Entity& e, const RepairableStruct& rs) {
    //     for (const Entity& tile_e : rs.repair_tiles) {
    //         registry.remove_all_components_of(tile_e);
    //     }
    //     registry.remove_all_components_of(e);
    // });
    // load_repairable_tiles();
    // load_repairable_structs();
}
