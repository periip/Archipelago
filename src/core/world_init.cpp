#include "world_init.hpp"

#include "ecs/registry.hpp"
#include "render/sprite_handler.hpp"
#include "systems/physics/physics_system.hpp"

void create_tween_entity(const Entity& parent, bool delete_on_death, const std::vector<Keyframe>& frames, bool loop) {
    const auto tween_entity = Entity();
    registry.sprites.insert(tween_entity,
                            SpriteHandler::create_sprite(registry.sprites.get(parent), LayerType::EFFECTS));
    const auto& nearest_item_transform = registry.transforms.get(parent);
    registry.transforms.emplace(tween_entity, nearest_item_transform.position, nearest_item_transform.rotation,
                                nearest_item_transform.scale);
    registry.tweens.emplace(tween_entity, delete_on_death, frames, loop);
}

void create_ground_item(const ItemType& item, const vec2& pos, const std::string& texture_name, const int variants,
                        float scale) {
    const auto entity = Entity();
    registry.interactables.emplace(entity);
    registry.items.insert(entity, {item});
    registry.transforms.emplace(entity, pos, Randomizer::get_random_float(0.f, 360.f), vec2(scale));
    registry.proximities.insert(entity, {TILE_SIZE});
    std::string texture = texture_name;
    if (variants > 1) {
        const int rand = Randomizer::get_random_int(1, variants);
        texture = rand > 1 ? texture_name + "_" + std::to_string(rand) : texture;
    }
    registry.sprites.insert(entity, SpriteHandler::create_sprite(texture, LayerType::GROUND_OBJECTS));
}

void create_resource_node(const ItemType& item, const vec2& pos, float scale, const int min_drops, const int max_drops,
                          const int hp, const std::string& texture, const std::string& mesh,
                          const std::vector<Keyframe>& death_frames) {
    const auto entity = Entity();
    registry.items.insert(entity, {item, Randomizer::get_random_int(min_drops, max_drops)});
    registry.healths.insert(entity, {hp});
    registry.transforms.emplace(entity, vec2(pos), 0.f, vec2(scale));

    const Sprite& sp = registry.sprites.insert(entity, SpriteHandler::create_sprite(texture, LayerType::OBJECTS));
    auto aabb = AABB();
    std::unordered_map<CollisionType, TriangleMesh> mesh_bounds = {};
    if (mesh != "") {
        const TriangleMesh& entity_mesh = PhysicsSystem::get_instance()->get_new_coll_mesh(mesh, sp.texture);
        aabb = PhysicsSystem::generate_aabb_from_mesh(entity_mesh);

        // enable the line below to render mesh to screen
        registry.debug_meshes.emplace(entity);
        mesh_bounds[MOVEMENT] = entity_mesh;
    }
    const Collider col = {aabb, mesh_bounds};
    registry.colliders.insert(entity, col);

    if (death_frames.size() > 0) {
        registry.death_tweens.insert(entity, {death_frames});
    }
}
