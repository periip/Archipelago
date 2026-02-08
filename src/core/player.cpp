#include "player.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/mat4x4.hpp>

#include "ecs/registry.hpp"
#include "systems/render_system.hpp"

using glm::mat4;
using glm::ortho;
using glm::translate;

void GlobalPlayer::initialize() {
    _entity = Entity();
    registry.players.emplace(_entity);
    registry.motions.emplace(_entity, WORLD_SPAWN, 0, vec2(0.f), vec2(1.f));
    // Temporary value, adjustable
    _hfov = 32.f;
    registry.textures.emplace(
        _entity, RenderSystem::get_instance()->query_texture("green_dead"));
}

Entity GlobalPlayer::entity() {
    return _entity;
}

Motion& GlobalPlayer::motion() const {
    return registry.motions.get(_entity);
}

mat4 GlobalPlayer::get_view_matrix() {
    // Get player position
    auto& self_motion = motion();
    mat4 camera = mat4(1.f);

    // Translate to player position (set player position as origin)
    camera = translate(camera, -vec3(self_motion.position, 0.f));
    return camera;
}

mat4 GlobalPlayer::get_projection_matrix(float aspect_ratio) {
    // First determine the left and right boundary (since the fov is set as
    // horizontal), then calculate vertical bound using the aspect ratio
    return ortho(_hfov / -2.f, _hfov / 2.f, _hfov / aspect_ratio / -2.f,
                 _hfov / aspect_ratio / 2.f, (float)-1e9, (float)1e9);
}

GlobalPlayer g_player;
