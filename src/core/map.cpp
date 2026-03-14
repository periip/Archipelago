#define CUTE_TILED_IMPLEMENTATION
#include "map.hpp"

#include <sstream>

#include "core/ecs/registry.hpp"
#include "core/randomizer.hpp"
#include "player.hpp"
#include "render/anchors.hpp"
#include "render/sprite_handler.hpp"
#include "spawn_point_generator.hpp"
#include "systems/demo_system.hpp"
#include "systems/puzzle/music_memory_puzzle_system.hpp"
#include "systems/render_system.hpp"

void Map::initialize() {
    logger = Logger("Map", LoggerCategory::Core);
    init_map();
    init_tile_instances();
    init_collidable_set();
    init_tile_storage();
    init_layer_data();
    load_object_locations();
    load_spawn_zones();

    // TODO(Perry): going to replace add_tiles_to_objects() with a better way of tile y-sorting in another PR
    // add_tiles_to_objects();
    RenderSystem::get_instance()->pre_render_map(map->width * map->tilewidth, map->height * map->tileheight);
}

void Map::add_tiles_to_objects() {
    const cute_tiled_layer_t* layer = map->layers;
    while (layer) {
        if (!layer->data || strcmp(layer->name.ptr, "Depth") != 0) {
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
                const int tile_row = (tile_id - tex_to_use->firstgid) / tileset_columns;
                const int tile_col = (tile_id - tex_to_use->firstgid) % tileset_columns;

                // Flip Y coordinate: calculate from bottom instead of top
                const ivec2 src = {tile_col * map->tilewidth,
                                   tex_to_use->tileset_height - (tile_row + 1) * map->tileheight};

                // Create a subtexture from the spritesheet for this individual sprite
                Texture sprite_texture(tex_to_use->texture, vec2(map->tilewidth, map->tileheight),
                                       ivec2(map->tilewidth, map->tileheight), src, false);

                const auto entity = Entity();
                const float world_x = static_cast<float>(j * map->tilewidth) + static_cast<float>(map->tilewidth) / 2.f;
                const float world_y = static_cast<float>((map_height - i - 1) * map->tileheight) +
                                      static_cast<float>(map->tileheight) / 2.f;
                ;
                registry.transforms.emplace(entity, vec2(world_x, world_y), 0, vec2(1.0, -1.0));
                registry.sprites.insert(
                    entity, SpriteHandler::create_sprite(sprite_texture, LayerType::OBJECTS, Anchors::CENTER, 0, 0));
            }
        }

        layer = layer->next;
    }
}

void Map::init_tile_instances() {
    const cute_tiled_layer_t* layer = map->layers;

    while (layer) {
        if (!layer->data || strcmp(layer->name.ptr, "Depth") == 0) {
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

                // Extract flip flags from high bits (Tiled format)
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
                                 ivec2(j * map->tilewidth, i * map->tileheight), h_flip, v_flip, diag_flip});
            }
        }

        layer = layer->next;
    }
}

void Map::init_tile_storage() {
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
                    tile_storage[layer_name].emplace_back(world_x, world_y);
                }
            }
        }

        layer = layer->next;
    }
}

void Map::init_layer_data() {
    const cute_tiled_layer_t* layer = map->layers;
    while (layer) {
        if (!layer->data) {
            layer = layer->next;
            continue;
        }

        const std::string layer_name(layer->name.ptr);
        layer_data.emplace_back(
            layer_name, std::vector<int>(layer->data, layer->data + static_cast<ptrdiff_t>(map->width * map->height)));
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
                    // tile->tile_index is the OFFSET from firstgid, which represents GID of first tile in  tileset
                    collidable_gids.insert(ts->firstgid + tile->tile_index);
                    break;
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

    map_width = map->width;
    map_height = map->height;
}

const std::vector<TileInstance>& Map::get_tile_instances() {
    return tile_instances;
}

bool Map::is_tile_collidable_at(ivec2 tile_coords) const {
    if (tile_coords.x < 0 || tile_coords.x >= map_width || tile_coords.y < 0 || tile_coords.y >= map_height) {
        return true;
    }

    // Offsets by y map_width rows and x columns, getting tile within layer_data
    const int idx = tile_coords.y * map_width + tile_coords.x;
    for (int i = static_cast<int>(layer_data.size()) - 1; i >= 0; i--) {
        const int gid = layer_data[i].second[idx] & 0x1FFFFFFF;  // strip tile orientation flags
        if (gid != 0) {
            return collidable_gids.count(gid) > 0;  // checks if gid is collidable
        }
    }

    return false;
}

bool Map::in_bounds(const vec2& position) {
    return position.x >= 0.f && position.x < static_cast<float>(map_width * map->tilewidth) && position.y >= 0.f &&
           position.y < static_cast<float>(map_height * map->tileheight);
}

bool Map::is_collidable_at(vec2 position) {
    // Flip Y: world has (0,0) at bottom-left, Tiled has (0,0) at top-left
    const auto map_height_pixels = get_map_height_px();
    const ivec2 tile_coords(
        static_cast<int>(glm::floor(position.x / static_cast<float>(map->tilewidth))),
        static_cast<int>(glm::floor((map_height_pixels - position.y) / static_cast<float>(map->tileheight))));
    return is_tile_collidable_at(tile_coords);
}

bool Map::is_collidable(vec2 hitbox_size, vec2 position) {
    const vec2 tl = position + vec2(-hitbox_size.x / 2.f, hitbox_size.y / 2.f);
    const vec2 tr = position + vec2(hitbox_size.x / 2.f, hitbox_size.y / 2.f);
    const vec2 bl = position + vec2(-hitbox_size.x / 2.f, -hitbox_size.y / 2.f);
    const vec2 br = position + vec2(hitbox_size.x / 2.f, -hitbox_size.y / 2.f);

    if (!in_bounds(tl) || !in_bounds(tr) || !in_bounds(bl) || !in_bounds(br)) {
        return true;
    }

    return is_collidable_at(tl) || is_collidable_at(tr) || is_collidable_at(bl) || is_collidable_at(br);
}

vec2 Map::get_random_valid_position(vec2 hitbox_size) {
    std::unordered_set<vec2, Vec2Hash> valid_set;

    // Valid tiles are only grass ground and dirt ground, subject to change
    std::vector<vec2> valid_grass = get_valid_tiles("Grass");
    std::vector<vec2> valid_dirt = get_valid_tiles("Beach");

    // Insert into set to remove duplicates
    valid_set.insert(valid_grass.begin(), valid_grass.end());
    valid_set.insert(valid_dirt.begin(), valid_dirt.end());

    // Turn back into vector to access by index
    std::vector<vec2> valid_pos(valid_set.begin(), valid_set.end());
    for (int i = 0; i < 25; i++) {
        auto test = valid_pos[Randomizer::get_random_int(0, static_cast<int>(valid_pos.size()) - 1)];
        if (is_collidable(hitbox_size, test)) {
            continue;
        }
        bool may_collide = false;
        registry.colliders.for_each([&](const auto& entity, const auto&) {
            if (registry.transforms.has(entity)) {
                const auto& transform = registry.transforms.get(entity);
                if (glm::length2(transform.position - test) < 128.f * 128.f) {
                    may_collide = true;
                    return;
                }
            }
        });
        if (!may_collide) {
            return test;
        }
    }

    return {-1, -1};
}

std::vector<ivec2> Map::get_collidable_tile_coords() const {
    std::vector<ivec2> result;
    for (int y = 0; y < map_height; y++) {
        for (int x = 0; x < map_width; x++) {
            if (is_tile_collidable_at({x, y})) {
                result.emplace_back(x, y);
            }
        }
    }
    return result;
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
            const auto x = static_cast<float>(obj->x);
            const float y = get_map_height_px() - static_cast<float>(obj->y);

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
        if (!layer->objects || strcmp(layer->name.ptr, "ResourceZones") != 0) {
            layer = layer->next;
            continue;
        }
        const cute_tiled_object_t* obj = layer->objects;
        while (obj) {
            SpawnZone spawn_zone;

            // Set position and size from the Tiled object
            spawn_zone.x = obj->x;
            spawn_zone.y = get_map_height_px() - (obj->y + obj->height);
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

std::vector<std::string> Map::parse_layers_from_string(std::string layers_string) {
    std::vector<std::string> layers;
    std::stringstream ss(layers_string);
    std::string token;

    while (std::getline(ss, token, ',')) {
        layers.push_back(token);
    }

    return layers;
}

std::string Map::get_tile_layer(vec2 tile_coords) {
    const int idx = static_cast<int>(tile_coords.y) * map_width + static_cast<int>(tile_coords.x);
    for (int i = static_cast<int>(layer_data.size()) - 1; i >= 0; i--) {
        const int gid = layer_data[i].second[idx] & 0x1FFFFFFF;  // strip tile orientation flags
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

int Map::get_map_height_px() const {
    return map ? map_height * map->tileheight : 0;
}

ivec2 Map::convert_to_tile_coords(vec2 pos) {
    return ivec2(static_cast<int>(glm::floor(pos.x / static_cast<float>(map->tilewidth))),
                 static_cast<int>(glm::floor((get_map_height_px() - pos.y) / static_cast<float>(map->tileheight))));
}

vec2 Map::get_closest_valid_position(vec2 position) {
    if (!is_collidable(vec2(1.f, 1.f), position)) {
        return position;
    }
    constexpr int MAX_RADIUS = 5;
    for (int radius = 1; radius <= MAX_RADIUS; radius++) {
        for (int dx = -radius; dx <= radius; dx++) {
            for (int dy = -radius; dy <= radius; dy++) {
                const vec2 candidate_position = position + vec2(dx, dy);
                if (!is_collidable(vec2(1.f, 1.f), candidate_position)) {
                    return candidate_position;
                }
            }
        }
    }
    return position;
}
