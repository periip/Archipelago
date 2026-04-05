#include <tuple>

#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "core/glad.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "json/common.hpp"
#include "render/utilities.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/render_system.hpp"
#include "vertices.hpp"

namespace {
float get_visual_bottom_y(const Sprite& sprite, const mat3& model_matrix) {
    const ivec2 image_size = sprite.texture.get_tex_size();
    if (image_size.x <= 0 || image_size.y <= 0) {
        return model_matrix[2].y;
    }

    const vec2 world_size = sprite.texture.get_size();
    const vec4 margin = sprite.texture.get_margin();
    const vec4 margin_offset = vec4(margin.x, margin.y, margin.z, margin.w) / vec4(image_size, image_size);

    const vec2 bottom_left_local = vec2(-0.5f + margin_offset.x, -0.5f + margin_offset.y) * world_size;
    const vec2 bottom_right_local = vec2(0.5f - margin_offset.z, -0.5f + margin_offset.y) * world_size;
    const vec2 top_left_local = vec2(-0.5f + margin_offset.x, 0.5f - margin_offset.w) * world_size;
    const vec2 top_right_local = vec2(0.5f - margin_offset.z, 0.5f - margin_offset.w) * world_size;
    const vec3 bottom_left = model_matrix * vec3(bottom_left_local, 1.f);
    const vec3 bottom_right = model_matrix * vec3(bottom_right_local, 1.f);
    const vec3 top_left = model_matrix * vec3(top_left_local, 1.f);
    const vec3 top_right = model_matrix * vec3(top_right_local, 1.f);
    return std::min({bottom_left.y, bottom_right.y, top_left.y, top_right.y});
}
}  // namespace

// Render Single Sprite (Core Drawing Function):
void RenderSystem::render_sprite(const Sprite& sprite, const mat3& model_matrix, const mat3& view_matrix,
                                 const mat4& projection_matrix, const float bottom_y, const vec4& color,
                                 const bool shape_only) {
    // 1. Bind buffer
    glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo_id);

    // 2. Choose shader
    auto program = shaders.at("sprite");
    glUseProgram(program);

    // 3. Enable position and texCoord input (tells OpenGL how to read vertex
    // positions from the buffer)
    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), 0);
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
    bind_uniform(program, "bottomY", bottom_y);

    // 6. Draw
    glDrawElements(GL_TRIANGLES, static_cast<int>(sprite_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
    gl_has_errors();
}

// Render Multiple Sprites Instanced (Single Rendering Call):
void RenderSystem::render_sprites_instanced(const std::vector<InstanceData>& instances, const GLuint texture_id,
                                            const mat3& view_matrix, const mat4& projection_matrix,
                                            const bool shape_only) {
    if (instances.empty()) {
        return;
    }

    // Bind the instanced VAO
    glBindVertexArray(instance_vao);

    auto program = shaders.at("sprite_instanced");
    glUseProgram(program);

    // 1. Bind base geometry
    glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo_id);

    // 2. Bind and upload instance buffer
    glBindBuffer(GL_ARRAY_BUFFER, instance_vbo_id);
    const auto required_bytes = static_cast<GLsizeiptr>(instances.size() * sizeof(InstanceData));
    if (required_bytes > static_cast<GLsizeiptr>(instance_vbo_capacity_bytes)) {
        glBufferData(GL_ARRAY_BUFFER, required_bytes, nullptr, GL_STREAM_DRAW);
        instance_vbo_capacity_bytes = static_cast<size_t>(required_bytes);
    }
    glBufferSubData(GL_ARRAY_BUFFER, 0, required_bytes, instances.data());

    if (!instance_sprite_attributes_initialized) {
        // Base geometry attributes
        glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
        bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), 0);
        bind_vertices(program, "inTexCoord", 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex),
                      offsetof(SpriteVertex, tex_coord));

        // Per-instance attributes
        glBindBuffer(GL_ARRAY_BUFFER, instance_vbo_id);
        bind_instance_mat3(program, "inModelMatrix", sizeof(InstanceData), 0);
        bind_vertices(program, "inColor", 4, GL_FLOAT, GL_FALSE, sizeof(InstanceData), offsetof(InstanceData, color),
                      true);
        bind_vertices(program, "inSubspacePosition", 2, GL_INT, GL_FALSE, sizeof(InstanceData),
                      offsetof(InstanceData, subspace_position), true);
        bind_vertices(program, "inWorldSize", 2, GL_FLOAT, GL_FALSE, sizeof(InstanceData),
                      offsetof(InstanceData, world_size), true);
        bind_vertices(program, "inAnchor", 2, GL_FLOAT, GL_FALSE, sizeof(InstanceData), offsetof(InstanceData, anchor),
                      true);
        bind_vertices(program, "inImageSize", 2, GL_INT, GL_FALSE, sizeof(InstanceData),
                      offsetof(InstanceData, image_size), true);
        bind_vertices(program, "inTextureSize", 2, GL_INT, GL_FALSE, sizeof(InstanceData),
                      offsetof(InstanceData, texture_size), true);
        bind_vertices(program, "inBottomY", 1, GL_FLOAT, GL_FALSE, sizeof(InstanceData),
                      offsetof(InstanceData, bottom_y), true);
        instance_sprite_attributes_initialized = true;
    }

    // 5. Bind shared uniforms (same for all instances in batch)
    bind_texture(program, "sampleTexture", texture_id, 0);
    bind_uniform(program, "viewMatrix", view_matrix);
    bind_uniform(program, "projectionMatrix", projection_matrix);
    bind_uniform(program, "shapeOnly", shape_only);

    // 6. Draw all instances
    glDrawElementsInstanced(GL_TRIANGLES, static_cast<int>(sprite_ibo.size()), GL_UNSIGNED_SHORT, nullptr,
                            static_cast<int>(instances.size()));

    gl_has_errors();
    glBindVertexArray(vao);
}

void RenderSystem::render_outline(const Sprite& sprite, const mat3& model_matrix, const mat3& view_matrix,
                                  const mat4& projection_matrix, const Outline& outline) {
    // 1. Bind buffer
    glBindBuffer(GL_ARRAY_BUFFER, sprite_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sprite_ibo_id);

    // 2. Choose shader
    auto program = shaders.at("outline");
    glUseProgram(program);

    // 3. Enable position and texCoord input (tells OpenGL how to read vertex
    // positions from the buffer)
    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(SpriteVertex), 0);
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

bool RenderSystem::distance_check(const mat3& model_matrix) {
    const vec2 player_position = g_player.transform().position;
    const vec2 object_position = vec2(model_matrix[2]);
    const float distance_2 = glm::length2(player_position - object_position);
    const float cull_radius = get_culling_radius();
    const float max_distance_2 = cull_radius * cull_radius;
    return distance_2 <= max_distance_2;
}

void RenderSystem::render_debug_mesh(const TriangleMesh& mesh, const mat3& model_matrix, const mat3& view_matrix,
                                     const mat4& projection_matrix, const vec4& color) {
    auto program = shaders.at("debug_mesh");
    glUseProgram(program);

    GLuint debug_vao, debug_vbo;
    if (mesh_to_vao_vbo.count(mesh.mesh_name)) {
        std::tie(debug_vao, debug_vbo) = mesh_to_vao_vbo.at(mesh.mesh_name);
        glBindVertexArray(debug_vao);
        glBindBuffer(GL_ARRAY_BUFFER, debug_vbo);
    } else {
        std::vector<vec2> vertices;
        for (const auto& triangle : mesh.trigs) {
            for (const auto& point : triangle.points) {
                vertices.push_back(point);
            }
        }

        if (vertices.empty()) {
            return;
        }

        glGenVertexArrays(1, &debug_vao);
        glGenBuffers(1, &debug_vbo);
        mesh_to_vao_vbo[mesh.mesh_name] = std::make_pair(debug_vao, debug_vbo);

        glBindVertexArray(debug_vao);
        glBindBuffer(GL_ARRAY_BUFFER, debug_vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(vec2), vertices.data(), GL_STATIC_DRAW);  // NOLINT
    }

    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(vec2), 0);
    bind_uniform(program, "modelMatrix", model_matrix);
    bind_uniform(program, "viewMatrix", view_matrix);
    bind_uniform(program, "projectionMatrix", projection_matrix);
    bind_uniform(program, "debugColor", color);

    GLint buf_size_bytes = 0;
    glGetBufferParameteriv(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &buf_size_bytes);
    gl_has_errors();

    const GLsizei count = buf_size_bytes / static_cast<GLint>(sizeof(vec2));

    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glDrawArrays(GL_TRIANGLES, 0, count);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    gl_has_errors();

    glBindVertexArray(vao);
    gl_has_errors();
}

void RenderSystem::render_debug_mesh(const AABB& aabb, const mat3& model_matrix, const mat3& view_matrix,
                                     const mat4& projection_matrix, const vec4& color) {
    const auto program = shaders.at("debug_aabb");
    glUseProgram(program);
    glBindVertexArray(text_vao);

    const mat4x3 box = {vec3(aabb.top_left, 1.f), vec3(aabb.top_right, 1.f), vec3(aabb.bottom_left, 1.f),
                        vec3(aabb.bottom_right, 1.f)};

    bind_uniform(program, "aabb", box);
    bind_uniform(program, "modelMatrix", model_matrix);
    bind_uniform(program, "viewMatrix", view_matrix);
    bind_uniform(program, "projectionMatrix", projection_matrix);
    bind_uniform(program, "debugColor", color);
    gl_has_errors();

    glDrawArrays(GL_LINE_LOOP, 0, 6);
    glBindVertexArray(vao);

    gl_has_errors();
}

void RenderSystem::render_text(const Text& text, const mat3& model_matrix, const mat3& view_matrix,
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
    const float line_height = static_cast<float>(fonts.at(text.font_name)['H'].size.y) * 1.4f;

    for (const auto c : text.data) {
        // check for new line
        if (c == '\n') {
            cum_offset.x = 0.f;
            cum_offset.y -= line_height;  // negative because y-down in glyph space
            continue;
        }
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

void RenderSystem::render_transform_positions() {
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

    // Draw entity position markers (cyan circles, small)
    const float marker_size = 4.f;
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
            const auto model_matrix = to_optimized_model_matrix(scene_transform);

            if (!is_distance_check_layer || distance_check(model_matrix)) {
                // not sure what to pass in to get_bottom_y here...
                render_sprite(screen_sprite, model_matrix, view_matrix, projection_matrix, model_matrix[2].y);
            }
        }

        struct SpriteBatchRun {
            GLuint texture_id;
            std::vector<InstanceData> instances;
        };

        std::vector<SpriteBatchRun> sprite_batch_runs;
        registry.sprites.for_each([&](const Entity& entity, const Sprite& sprite) {
            // Check if it is our current layer target
            if (static_cast<int>(sprite.layer) != layer_idx) {
                return;
            }

            if (!registry.transforms.has(entity)) {
                logger.error("Entity %d does not have transform data, cannot be rendered", entity.id());
                return;
            }

            vec4 color(1.f);
            auto model_matrix = registry.static_transforms.has(entity)
                                    ? registry.static_transforms.get(entity).model_matrix
                                    : to_optimized_model_matrix(registry.transforms.get(entity));
            if (registry.tweens.has(entity)) {
                auto& tween = registry.tweens.get(entity);
                model_matrix = tween.curr_state.post_model * model_matrix * tween.curr_state.pre_model;
                color = tween.curr_state.color;
            }

            const bool is_particle = registry.particles.has(entity);

            // TODO(Leave)(Alex): should we apply normalized_to_screen_position for entities on flat layers?

            if (!is_particle && is_distance_check_layer && !distance_check(model_matrix)) {
                return;
            }

            float bottom_y = model_matrix[2].y;
            if (!is_particle) {
                const bool is_map_sortable = registry.map_sortables.has(entity);
                bottom_y =
                    is_map_sortable ? registry.map_sortables.get(entity).bottom_y : get_bottom_y(entity, model_matrix);
            } else {
                bottom_y = get_visual_bottom_y(sprite, model_matrix);
            }

            const GLuint texture_id = sprite.texture.get_id();
            if (sprite_batch_runs.empty() || sprite_batch_runs.back().texture_id != texture_id) {
                sprite_batch_runs.push_back({texture_id, {}});
            }
            sprite_batch_runs.back().instances.push_back(
                {model_matrix, color, sprite.texture.get_img_loc(), sprite.texture.get_size(), sprite.anchor,
                 sprite.texture.get_tex_size(), sprite.texture.get_img_size(), bottom_y});
        });

        for (auto& batch_run : sprite_batch_runs) {
            render_sprites_instanced(batch_run.instances, batch_run.texture_id, view_matrix, projection_matrix);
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

            vec4 color = text.color;
            auto transform = registry.transforms.get(entity);
            if (is_flat_layer) {
                transform.position = normalized_to_screen_position(transform.position);
            }
            auto model_matrix = to_optimized_model_matrix(transform);
            if (registry.tweens.has(entity)) {
                auto& tween = registry.tweens.get(entity);
                model_matrix = tween.curr_state.post_model * model_matrix * tween.curr_state.pre_model;
                color = tween.curr_state.color;
            }

            render_text(text, model_matrix, view_matrix, projection_matrix, color);
        });
    }

    if (debug_render) {
#ifndef NDEBUG
        // The collision mesh consideres flipping on creatures, which in reality it didn't counter that
        registry.debug_meshes.for_each([&](const Entity& entity, DebugMesh&) {
            if (registry.colliders.has(entity)) {
                assert(registry.transforms.has(entity));
                const Collider col = registry.colliders.get(entity);
                const auto& model_matrix = registry.static_transforms.has(entity)
                                               ? registry.static_transforms.get(entity).model_matrix
                                               : to_optimized_model_matrix(registry.transforms.get(entity));
                if (distance_check(model_matrix)) {
                    for (const auto& [type, mesh] : col.mesh_bounds) {
                        render_debug_mesh(mesh, model_matrix, game_view_matrix, game_projection_matrix,
                                          type == CollisionType::MOVEMENT ? vec4(1, 0, 0, 1) : vec4(0, 0, 1, 1));
                    }
                    render_debug_mesh(col.box, model_matrix, game_view_matrix, game_projection_matrix,
                                      vec4(1, 1, 0, 1));
                }
            }
        });
#endif
    }
}
