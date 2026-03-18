#include "core/ecs/registry.hpp"
#include "core/glad.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "json/common.hpp"
#include "render/utilities.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/render_system.hpp"

// Render Single Sprite (Core Drawing Function):
void RenderSystem::render_sprite(const Sprite& sprite, const mat4& model_matrix, const mat4& view_matrix,
                                 const mat4& projection_matrix, const vec4& color, const bool shape_only) {
    // 1. Bind buffer
    glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo_id);

    // 2. Choose shader
    auto program = shaders.at("sprite");
    glUseProgram(program);

    // 3. Enable position and texCoord input (tells OpenGL how to read vertex
    // positions from the buffer)
    bind_vertices(program, "inPosition", 3, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), 0);
    bind_vertices(program, "inTexCoord", 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex),
                  offsetof(SpriteVertex, tex_coord));

    // 4. Bind texture to shader
    bind_texture(program, "sampleTexture", sprite.texture.get_id(), 0);

    // 5. Bind uniforms (specifically modelMatrix) to shader
    bind_uniform(program, "modelMatrix", model_matrix);
    bind_uniform(program, "viewMatrix", view_matrix);
    bind_uniform(program, "projectionMatrix", projection_matrix);
    bind_uniform(program, "sampleTextureSize", sprite.texture.get_size());
    bind_uniform(program, "worldSize", sprite.texture.get_size());
    bind_uniform(program, "anchor", sprite.anchor);
    bind_uniform(program, "spriteColor", color);
    bind_uniform(program, "imageSize", sprite.texture.get_tex_size());
    bind_uniform(program, "subspacePosition", sprite.texture.get_img_loc());
    bind_uniform(program, "textureSize", sprite.texture.get_img_size());
    bind_uniform(program, "shapeOnly", shape_only);
    bind_uniform(program, "margin", sprite.texture.get_margin());

    // 6. Draw
    glDrawElements(GL_TRIANGLES, static_cast<int>(sprite_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

// Render Multiple Sprites Instanced (Single Rendering Call):
void RenderSystem::render_sprites_instanced(const std::vector<InstanceData>& instances, const Sprite& sprite,
                                            const mat4& view_matrix, const mat4& projection_matrix,
                                            const bool shape_only) {
    if (instances.empty()) {
        return;
    }

    // Bind the instanced VAO
    glBindVertexArray(instanced_vao);

    auto program = shaders.at("sprite_instanced");
    glUseProgram(program);

    // 1. Bind base geometry
    glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo_id);

    // 3. Enable position and texCoord input (tells OpenGL how to read vertex
    // positions from the buffer)
    bind_vertices(program, "inPosition", 3, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), 0);
    bind_vertices(program, "inTexCoord", 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex),
                  offsetof(SpriteVertex, tex_coord));

    // 3. Create and bind instance VBO
    GLuint instance_vbo;
    glGenBuffers(1, &instance_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, instance_vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(instances.size() * sizeof(InstanceData)), instances.data(),
                 GL_DYNAMIC_DRAW);

    // 4. Setup instance attributes (different for each instance)
    bind_instance_mat4(program, "inModelMatrix", sizeof(InstanceData), 0);
    bind_vertices(program, "inColor", 4, GL_FLOAT, GL_FALSE, sizeof(InstanceData), offsetof(InstanceData, color), true);
    bind_vertices(program, "inSubspacePosition", 2, GL_INT, GL_FALSE, sizeof(InstanceData),
                  offsetof(InstanceData, subspace_position), true);

    // 5. Bind shared uniforms (same for all instances in batch)
    bind_texture(program, "sampleTexture", sprite.texture.get_id(), 0);
    bind_uniform(program, "viewMatrix", view_matrix);
    bind_uniform(program, "projectionMatrix", projection_matrix);
    bind_uniform(program, "sampleTextureSize", sprite.texture.get_size());
    bind_uniform(program, "worldSize", sprite.texture.get_size());
    bind_uniform(program, "anchor", sprite.anchor);
    bind_uniform(program, "imageSize", sprite.texture.get_tex_size());
    bind_uniform(program, "textureSize", sprite.texture.get_img_size());
    bind_uniform(program, "shapeOnly", shape_only);
    bind_uniform(program, "margin", sprite.texture.get_margin());

    // 6. Draw all instances
    glDrawElementsInstanced(GL_TRIANGLES, static_cast<int>(sprite_ibo.size()), GL_UNSIGNED_SHORT, nullptr,
                            static_cast<int>(instances.size()));

    glDeleteBuffers(1, &instance_vbo);
    gl_has_errors();
    glBindVertexArray(vao);
}

void RenderSystem::render_outline(const Sprite& sprite, const mat4& model_matrix, const mat4& view_matrix,
                                  const mat4& projection_matrix, const Outline& outline) {
    // 1. Bind buffer
    glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo_id);

    // 2. Choose shader
    auto program = shaders.at("outline");
    glUseProgram(program);

    // 3. Enable position and texCoord input (tells OpenGL how to read vertex
    // positions from the buffer)
    bind_vertices(program, "inPosition", 3, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), 0);
    bind_vertices(program, "inTexCoord", 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex),
                  offsetof(SpriteVertex, tex_coord));

    // 4. Bind texture to shader
    bind_texture(program, "sampleTexture", sprite.texture.get_id(), 0);

    // 5. Bind uniforms (specifically modelMatrix) to shader
    bind_uniform(program, "modelMatrix", model_matrix);
    bind_uniform(program, "viewMatrix", view_matrix);
    bind_uniform(program, "projectionMatrix", projection_matrix);
    bind_uniform(program, "sampleTextureSize", sprite.texture.get_size());
    bind_uniform(program, "worldSize", sprite.texture.get_size());
    bind_uniform(program, "anchor", sprite.anchor);
    bind_uniform(program, "outlineColor", outline.color);
    bind_uniform(program, "outlineSize", outline.size);
    bind_uniform(program, "screenResolution", vec2(width, height));
    bind_uniform(program, "imageSize", sprite.texture.get_tex_size());
    bind_uniform(program, "subspacePosition", sprite.texture.get_img_loc());
    bind_uniform(program, "textureSize", sprite.texture.get_img_size());

    // 6. Draw
    glDrawElements(GL_TRIANGLES, static_cast<int>(sprite_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

bool RenderSystem::distance_check(const mat4& model_matrix) {
    const vec2 player_position = g_player.transform().position;
    const vec2 object_position = vec2(model_matrix[3]);
    const float distance_2 = glm::length2(player_position - object_position);
    // Should based on the fov of the player
    const float max_distance_2 = g_player.fov() * g_player.fov();
    return distance_2 <= max_distance_2;
}

void RenderSystem::render_debug_mesh(const TriangleMesh& mesh, const mat4& view_matrix, const mat4& projection_matrix,
                                     const vec4& color) {
    auto program = shaders.at("debug_mesh");
    glUseProgram(program);

    std::vector<vec2> vertices;
    for (const auto& triangle : mesh.trigs) {
        for (const auto& point : triangle.points) {
            vertices.push_back(point);
        }
    }

    if (vertices.empty()) {
        return;
    }

    GLuint debug_vbo;
    glGenBuffers(1, &debug_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, debug_vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(vec2), vertices.data(), GL_STREAM_DRAW);  // NOLINT

    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(vec2), 0);
    bind_uniform(program, "viewMatrix", view_matrix);
    bind_uniform(program, "projectionMatrix", projection_matrix);
    bind_uniform(program, "debugColor", color);

    for (size_t i = 0; i < mesh.trigs.size(); ++i) {
        glDrawArrays(GL_LINE_LOOP, static_cast<int>(i) * 3, 3);
    }
    // glDrawArrays(GL_LINE_LOOP, 0, static_cast<int>(vertices.size()));

    glDeleteBuffers(1, &debug_vbo);
    gl_has_errors();
}

void RenderSystem::render_text(const Text& text, const mat4& model_matrix, const mat4& view_matrix,
                               const mat4& projection_matrix, const vec4& color) {
    auto program = shaders.at("text");
    glUseProgram(program);
    glBindVertexArray(text_vao);

    bind_uniform(program, "modelMatrix", model_matrix);
    bind_uniform(program, "viewMatrix", view_matrix);
    bind_uniform(program, "projectionMatrix", projection_matrix);
    bind_uniform(program, "textColor", color);

    // 2D cumulative offset in local space
    vec2 cum_offset(0, 0);

    for (const auto c : text.data) {
        const auto ch = fonts.at(text.font_name)[c];
        const auto curr_offset = vec2(static_cast<float>(ch.bearing.x), -static_cast<float>(ch.size.y - ch.bearing.y));

        bind_uniform(program, "offset", cum_offset + curr_offset);
        bind_uniform(program, "size", vec2(ch.size));
        bind_texture(program, "text", ch.texture_id, 0);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        cum_offset.x += static_cast<float>(ch.advance >> 6);
    }

    glBindVertexArray(vao);
}

void RenderSystem::render_collision_debug() {
    auto* tmap = Map::get_instance();
    const auto tiles = tmap->get_collidable_tile_coords();
    // const int tw = tmap->get_tile_width();
    // const int th = tmap->get_tile_height();
    // const auto map_h = static_cast<float>(tmap->get_map_height());

    auto view = g_player.get_view_matrix();
    auto proj = g_player.get_projection_matrix(aspect_ratio);

    static const float verts[] = {-1.f, -1.f, 1.f, -1.f, 1.f, 1.f, -1.f, 1.f};
    static const uint16_t idx[] = {0, 1, 2, 0, 2, 3};

    GLuint vbo, ibo;
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ibo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STREAM_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STREAM_DRAW);

    auto program = shaders.at("debug_collision");
    glUseProgram(program);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), 0);
    bind_uniform(program, "viewMatrix", view);
    bind_uniform(program, "projectionMatrix", proj);

    // Draw collision tiles (red), commented out for now because it's laggy asf and don't need it
    // bind_uniform(program, "tileSize", vec2(static_cast<float>(tw), static_cast<float>(th)));
    // bind_uniform(program, "debugColor", vec4(1.f, 0.f, 0.f, 0.35f));

    // for (const auto& tile : tiles) {
    //     const float world_x = static_cast<float>(tile.x * tw) + static_cast<float>(tw) * 0.5f;
    //     const float world_y = map_h - (static_cast<float>(tile.y * th) + static_cast<float>(th) * 0.5f);
    //     bind_uniform(program, "tileOffset", vec2(world_x, world_y));
    //     glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr);
    // }

    // Draw entity position markers (cyan circles, small)
    const float marker_size = 8.f;
    bind_uniform(program, "tileSize", vec2(marker_size, marker_size));
    bind_uniform(program, "debugColor", vec4(0.f, 1.f, 1.f, 0.7f));

    for (const Transform& transform : registry.transforms.components) {
        bind_uniform(program, "tileOffset", transform.position);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr);
    }

    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ibo);
}

// Render all layers
void RenderSystem::render() {
    auto game_view_matrix = g_player.get_view_matrix();                          // Camera transform
    auto game_projection_matrix = g_player.get_projection_matrix(aspect_ratio);  // Orthographic (2D, no perspective)

    // Render static objects from scene
    auto layers = scenes.at("test_scene").get<std::vector<std::vector<SceneObject>>>("layers");
    if (layers.size() > static_cast<size_t>(max_layers)) {
        logger.fatal("Number of layers is larger than maximum layers, quitting");
        assert(false);
    }

    for (int layer_idx = 0; layer_idx < max_layers; layer_idx++) {
        // Determine whether it should be flat projection or game projection (projection that follows camera movement)
        const bool is_flat_layer =
            std::find(flat_view_layers.begin(), flat_view_layers.end(), layer_idx) != flat_view_layers.end();
        const bool is_distance_check_layer = std::find(distance_check_layers.begin(), distance_check_layers.end(),
                                                       layer_idx) != distance_check_layers.end();
        mat4 view_matrix, projection_matrix;
        if (is_flat_layer) {
            view_matrix = flat_view_matrix;
            projection_matrix = flat_projection_matrix;
        } else {
            view_matrix = game_view_matrix;
            projection_matrix = game_projection_matrix;
        }

        // Binds layer i's framebuffer (render to texture, not screen)
        glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers[layer_idx].first);
        glBindRenderbuffer(GL_RENDERBUFFER, render_buffers[layer_idx]);
        glClearColor(0.f, 0.f, 0.f, 0.f);  // Clears to transparent black
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

        // Check if we should do depth test for this layer
        if (std::find(depth_test_layers.begin(), depth_test_layers.end(), layer_idx) != depth_test_layers.end()) {
            glEnable(GL_DEPTH_TEST);
            glDisable(GL_BLEND);
        } else {
            glDisable(GL_DEPTH_TEST);
            glEnable(GL_BLEND);
        }

        auto& scene_objects = layers[layer_idx];
        // Renders each scene object in this layer
        for (const auto& scene_object : scene_objects) {
            Transform scene_transform = scene_object.transform;
            if (is_flat_layer) {
                scene_transform.position = normalized_to_screen_position(scene_transform.position);
            }
            const auto screen_sprite =
                SpriteHandler::create_sprite(scene_object.sprite_name, static_cast<LayerType>(layer_idx),
                                             Anchors::string_to_anchor(scene_object.anchor));
            const auto model_matrix = to_model_matrix(scene_transform);

            if (!is_distance_check_layer || distance_check(model_matrix)) {
                render_sprite(screen_sprite, model_matrix, view_matrix, projection_matrix);
            }
        }

        std::unordered_map<GLuint, std::pair<Sprite, std::vector<InstanceData>>> sprite_batches;
        registry.sprites.for_each([&](const Entity& entity, const Sprite& sprite) {
            // Check if it is our current layer target
            if (static_cast<int>(sprite.layer) != layer_idx) {
                return;
            }

            if (!registry.transforms.has(entity)) {
                logger.error("Entity %d does not have transform data, cannot be rendered", entity.id());
                return;
            }

            auto transform = registry.transforms.get(entity);
            vec4 color(1.f);
            if (registry.tweens.has(entity)) {
                auto& tween = registry.tweens.get(entity);
                transform.position += tween.curr_state.transform.position;
                transform.scale *= tween.curr_state.transform.scale;
                transform.rotation += tween.curr_state.transform.rotation;
                color = tween.curr_state.color;
            }

            const bool is_particle = registry.particles.has(entity);

            // TODO(Alex): should we apply normalized_to_screen_position for entities on flat layers?
            auto model_matrix = to_model_matrix(transform);

            if (!is_particle && (!is_distance_check_layer || distance_check(model_matrix))) {
                render_sprite(sprite, model_matrix, view_matrix, projection_matrix, color);
            } else if (is_particle) {  // no distance check since same particles are just one GPU call
                const GLuint texture_id = sprite.texture.get_id();
                sprite_batches[texture_id].first = sprite;
                sprite_batches[texture_id].second.push_back({model_matrix, color, sprite.texture.get_img_loc()});
            }
        });

        for (auto& [texture_id, batch] : sprite_batches) {
            const Sprite& sprite = batch.first;
            const auto& instances = batch.second;
            render_sprites_instanced(instances, sprite, view_matrix, projection_matrix);
        }

        registry.texts.for_each([&](const Entity& entity, const Text& text) {
            // Check if it is our current layer target
            if (static_cast<int>(text.layer) != layer_idx) {
                return;
            }

            if (!registry.transforms.has(entity)) {
                logger.error("Entity %d does not have transform data, cannot be rendered", entity.id());
                return;
            }

            auto transform = registry.transforms.get(entity);
            vec4 color = text.color;
            if (registry.tweens.has(entity)) {
                auto& tween = registry.tweens.get(entity);
                transform.position += tween.curr_state.transform.position;
                transform.scale *= tween.curr_state.transform.scale;
                transform.rotation += tween.curr_state.transform.rotation;
                color = tween.curr_state.color;
            }

            if (is_flat_layer) {
                transform.position = normalized_to_screen_position(transform.position);
            }

            auto model_matrix = to_model_matrix(transform);

            render_text(text, model_matrix, view_matrix, projection_matrix, color);
        });
    }

    if (debug_render) {
        registry.debug_meshes.for_each([&](const Entity& entity, DebugMesh&) {
            if (registry.colliders.has(entity)) {
                assert(registry.transforms.has(entity));
                auto transform = registry.transforms.get(entity);
                const Collider col = registry.colliders.get(entity);
                for (const auto& [type, mesh] : col.mesh_bounds) {
                    render_debug_mesh(PhysicsSystem::get_world_mesh(mesh, to_optimized_model_matrix(transform)),
                                      game_view_matrix, game_projection_matrix,
                                      type == CollisionType::MOVEMENT ? vec4(1, 0, 0, 1) : vec4(0, 0, 1, 0));
                }
                const TriangleMesh aabb_mesh{
                    std::vector{Triangle({col.box.top_left, col.box.top_right, col.box.bottom_left}),
                                Triangle({col.box.top_right, col.box.bottom_left, col.box.bottom_right})}};
                render_debug_mesh(PhysicsSystem::get_world_mesh(aabb_mesh, to_optimized_model_matrix(transform)),
                                  game_view_matrix, game_projection_matrix, vec4(1, 1, 0, 1));
            }
        });
    }
}
