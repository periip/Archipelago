#include "systems/render_system.hpp"

#include <algorithm>
#include <cctype>
#include <functional>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <optional>

#include "core/common.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/glad.hpp"
#include "core/logger.hpp"
#include "core/player.hpp"
#include "core/tiled_map.hpp"
#include "json/common.hpp"
#include "render/common.hpp"
#include "render/layers.hpp"
#include "render/utilities.hpp"
#include "render/vertices.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/time_system.hpp"

// Cleans up GLFW when RenderSystem is destroyed
RenderSystem::~RenderSystem() {
    if (key_listener_id != -1) {
        on_key_pressed.remove(key_listener_id);
        key_listener_id = -1;
    }
    if (resize_listener_id != -1) {
        on_resize.remove(resize_listener_id);
        resize_listener_id = -1;
    }
    glfwDestroyWindow(window);
}

void RenderSystem::initialize(Config a_config) {
    logger = Logger("RenderSystem", LoggerCategory::Render);
    config = std::move(a_config);
    key_listener_id = -1;
    resize_listener_id = -1;
    resize_pending = false;
    pending_width = 0;
    pending_height = 0;
    toggle_fps = false;
    time_passed = 0;
    fps = -1;
    frame_time = -1;
    one_percent_low = -1;

    gl_initialize();

    // Initialize the user interface
    ui.initialize(window);

    // Initialize fonts
    font_renderer.initialize();

    const int a_priority = config.get<int>("priority");
    GameSystem::initialize(a_priority);
    key_listener_id = on_key_pressed.listen(this, &RenderSystem::on_key);
    resize_listener_id = on_resize.listen(this, &RenderSystem::on_framebuffer_resize);
}

void RenderSystem::on_key(const int key, int, const int action, int) {
    if (action != GLFW_RELEASE) {
        return;
    }

    switch (key) {
        case GLFW_KEY_F:
            toggle_fps = !toggle_fps;
            break;
        case GLFW_KEY_R:
            debug_collision = !debug_collision;
            break;
        default:
            break;
    }
}

void RenderSystem::render_performance_metrics() {
    const vec3 white = vec3(1, 1, 1);  // probably should make color constants
    const float scale = 0.75f;
    const float x = 25;
    const float y = static_cast<float>(get_window_height()) - 75 * scale;

    font_renderer.render_text("FPS: " + std::to_string(fps), x, y, scale, white);
    font_renderer.render_text("Frame time: " + std::to_string(static_cast<int>(frame_time)) + "ms", x, y - 75 * scale,
                              scale, white);
    font_renderer.render_text("1% low FPS: " + std::to_string(static_cast<int>(one_percent_low)), x, y - 150 * scale,
                              scale, white);
}

void RenderSystem::calculate_performance_metrics(float dt) {
    const int UPDATE_RATE = 250;
    time_passed += dt;

    if (fps == -1) {
        fps = static_cast<int>(1000 / time_passed);
        frame_time = dt;
        one_percent_low = static_cast<float>(fps);
    }

    // maintains running frame times
    frame_times.push_back(dt);
    if (time_passed < UPDATE_RATE) {  // update main values every 250ms or else too jittery
        frame_times.pop_front();
        return;
    }

    time_passed = 0;

    float sum = 0;
    for (const float t : frame_times) {
        sum += t;
    }

    frame_time = sum / static_cast<float>(frame_times.size());
    fps = static_cast<int>(1000 / frame_time);

    one_percent_low = 0;

    std::vector<float> sorted(frame_times.begin(), frame_times.end());  // copy so original is unmodified
    std::sort(sorted.begin(), sorted.end(), std::greater<float>());     // sort by slowest
    const int one_percent_idx =
        max(1, static_cast<int>(static_cast<float>(sorted.size()) * 0.01f));  // index of lowest 1% frames
    for (int i = 0; i < one_percent_idx; i++) {
        one_percent_low += sorted[i];
    }
    one_percent_low /= static_cast<float>(one_percent_idx);
    one_percent_low = 1000.0f / one_percent_low;  // convert to fps
}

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
    const float max_distance_2 = 170.f * 170.f;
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

            auto model_matrix = to_model_matrix(transform);

            if (!is_distance_check_layer || distance_check(model_matrix)) {
                render_sprite(sprite, model_matrix, view_matrix, projection_matrix, color);
            }
        });
    }

    if (debug_render) {
        registry.debug_meshes.for_each([&](const Entity& entity, DebugMesh&) {
            if (registry.colliders.has(entity)) {
                assert(registry.transforms.has(entity));
                auto transform = registry.transforms.get(entity);
                const Collider col = registry.colliders.get(entity);
                for (const auto& [type, mesh] : col.mesh_bounds) {
                    render_debug_mesh(PhysicsSystem::get_world_mesh(mesh, to_model_matrix(transform)), game_view_matrix,
                                      game_projection_matrix,
                                      type == CollisionType::MOVEMENT ? vec4(1, 0, 0, 1) : vec4(0, 0, 1, 0));
                }
            }
        });
    }
}

void RenderSystem::post_processing_daynight() {
    for (const auto& layer_idx : daynight_layers) {
        glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers.back().first);
        glBindRenderbuffer(GL_RENDERBUFFER, render_buffers.back());
        glClearColor(0.f, 0.f, 0.f, 0.f);  // Clears to transparent black
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,
                    GL_ONE_MINUS_SRC_ALPHA);  // Alpha blending: Allows transparency
        auto program = shaders.at("daynight");
        glUseProgram(program);
        glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);
        bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(ScreenVertex), 0);
        bind_uniform(program, "timePercentage", TimeSystem::get_instance()->get_time_percentage());
        bind_texture(program, "screenTexture", frame_buffers[layer_idx].second, 0);
        glDrawElements(GL_TRIANGLES, static_cast<int>(screen_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
        gl_has_errors();

        std::swap(frame_buffers[layer_idx], frame_buffers.back());
    }
}

void RenderSystem::post_processing_outline() {
    auto game_view_matrix = g_player.get_view_matrix();                          // Camera transform
    auto game_projection_matrix = g_player.get_projection_matrix(aspect_ratio);  // Orthographic (2D, no perspective)

    // 1. Clear stencil bits, sprite -> current stencil buffer
    glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers[static_cast<int>(LayerType::EFFECTS)].first);
    glBindRenderbuffer(GL_RENDERBUFFER, render_buffers[static_cast<int>(LayerType::EFFECTS)]);

    // See https://learnopengl.com/Advanced-OpenGL/Stencil-testing for more details
    glEnable(GL_STENCIL_TEST);
    glDisable(GL_DEPTH_TEST);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glStencilMask(0xFF);
    glClear(GL_STENCIL_BUFFER_BIT);
    // Avoid drawing the sprite since we only want to write to stencil buffer
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    gl_has_errors();

    registry.outlines.for_each([&](const Entity& entity, const Outline& outline) {
        const auto& sprite = registry.sprites.get(entity);
        auto transform = registry.transforms.get(entity);
        if (registry.tweens.has(entity)) {
            auto& tween = registry.tweens.get(entity);
            transform.position += tween.curr_state.transform.position;
            transform.scale *= tween.curr_state.transform.scale;
            transform.rotation += tween.curr_state.transform.rotation;
        }
        const auto& model_matrix = to_model_matrix(transform);
        render_sprite(sprite, model_matrix, game_view_matrix, game_projection_matrix, outline.color, true);
    });

    // 2. Render outline with stencil mask
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glStencilMask(0x00);
    glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
    glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);
    gl_has_errors();

    registry.outlines.for_each([&](const Entity& entity, const Outline& outline) {
        const auto& sprite = registry.sprites.get(entity);
        auto transform = registry.transforms.get(entity);
        if (registry.tweens.has(entity)) {
            auto& tween = registry.tweens.get(entity);
            transform.position += tween.curr_state.transform.position;
            transform.scale *= tween.curr_state.transform.scale;
            transform.rotation += tween.curr_state.transform.rotation;
        }
        transform.scale *= (1.f + outline.size);
        const bool is_flat_view = std::find(flat_view_layers.begin(), flat_view_layers.end(),
                                            static_cast<int>(sprite.layer)) != flat_view_layers.end();
        const auto& model_matrix = to_model_matrix(transform);
        const auto& view_matrix = is_flat_view ? flat_view_matrix : game_view_matrix;
        const auto& projection_matrix = is_flat_view ? flat_view_matrix : game_projection_matrix;

        render_outline(sprite, model_matrix, view_matrix, projection_matrix, outline);
    });

    glDisable(GL_STENCIL_TEST);
    gl_has_errors();
}

void RenderSystem::post_processing() {
    post_processing_daynight();
    post_processing_outline();
}

// Composite Layers to Screen
void RenderSystem::draw() {
    // Bind frame buffer to default screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glViewport(0, 0, width, height);
    glClearColor(0.f, 1.f, 0.f, 1.f);  // Clears screen to green
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);
    // Uses "screen" shader and fullscreen triangle geometry
    auto program = shaders.at("screen");
    glUseProgram(program);

    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(ScreenVertex), 0);

    for (int i = 0; i < max_layers; i++) {  // Background -> Objects -> UI
        // Draws each layer's texture as a fullscreen quad
        bind_texture(program, "screenTexture", frame_buffers[i].second, 0);
        glDrawElements(GL_TRIANGLES, static_cast<int>(screen_ibo.size()), GL_UNSIGNED_SHORT, nullptr);
        gl_has_errors();
    }
}

// Called every frame
void RenderSystem::step(float dt) {
    apply_pending_resize();
    render();                           // Render all layers to framebuffers
    post_processing();                  // Perform post-processing to any framebuffers
    draw();                             // Composite layers to screen
    ui.render();                        // UI on top of everything
    calculate_performance_metrics(dt);  // Calculates fps, frame time, and 1% lowest
    if (toggle_fps) {
        render_performance_metrics();  // Renders the metrics on top left on window
    }
    if (debug_collision) {
        render_collision_debug();
    }

    glfwSwapBuffers(window);  // Present the final image to display
}

GLFWwindow* RenderSystem::get_window() {
    return window;
}

Texture& RenderSystem::query_texture(const std::string& sprite_name) {
    if (textures.find(to_lower_case(sprite_name)) == textures.end()) {
        logger.error("Texture name '%s' cannot be found", sprite_name);
        return textures.at("error");
    }
    return textures.at(to_lower_case(sprite_name));
}

GLuint RenderSystem::query_shader(const std::string& shader_name) {
    if (shaders.find(shader_name) == shaders.end()) {
        logger.error("Texture name '%s' cannot be found", shader_name);
        return shaders.at("error");
    }
    return shaders.at(shader_name);
}

std::string RenderSystem::get_system_name() {
    return "RenderSystem";
}

GLuint RenderSystem::pre_render_map(const Texture& map) {
    const int map_width = static_cast<int>(map.get_width()), map_height = static_cast<int>(map.get_height());
    // Make use of the backup frame buffer for rendering textures to map
    glBindFramebuffer(GL_FRAMEBUFFER, frame_buffers.back().first);

    // Bind the frame buffer to our own rendered texture
    GLuint world_texture_id;
    glGenTextures(1, &world_texture_id);
    glBindTexture(GL_TEXTURE_2D, world_texture_id);
    // Set size equal to our map size
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, map_width, map_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    // Bind the texture to the frame buffer to render to our own target
    glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, world_texture_id, 0);
    gl_has_errors();

    // Render with map shader
    // Initialize our frame buffer
    glViewport(0, 0, map_width, map_height);
    glClearColor(1.f, 1.f, 1.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Reuse the screen vertices
    glBindBuffer(GL_ARRAY_BUFFER, screen_vbo_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, screen_ibo_id);
    auto program = shaders.at("map");
    glUseProgram(program);

    // Bind vertices
    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, sizeof(ScreenVertex), 0);

    // Bind uniforms
    bind_uniform(program, "grassTileColor", tile_list[static_cast<int>(TileType::GRASS)].color / 255.f);
    bind_texture(program, "mapTexture", map.get_id(), 0);
    bind_texture(program, "grassTexture", query_texture("grass_block_top").get_id(), 1);

    // Render textured map
    glDrawElements(GL_TRIANGLES, static_cast<int>(screen_ibo.size()), GL_UNSIGNED_SHORT, nullptr);

    // Restore the frame buffer texture to the original one
    glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, frame_buffers.back().second, 0);

    // For now, let's set the "island.png" texture to the new texture
    textures["island"].set_id(world_texture_id);
    return world_texture_id;
}

GLuint RenderSystem::pre_render_map(int map_width, int map_height) {
    GLint max_tex_size;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &max_tex_size);
    logger.info("Max texture size: %d, map size: %dx%d", max_tex_size, map_width, map_height);
    if (map_width > max_tex_size || map_height > max_tex_size) {
        logger.error("Map size exceeds GL_MAX_TEXTURE_SIZE (%d)!", max_tex_size);
    }

    const auto& instances = TiledMap::get_instance()->get_tile_instances();

    const std::vector<float> quad_verts = {-1.f, -1.f, 1.f, -1.f, 1.f, 1.f, -1.f, 1.f};
    const std::vector<uint16_t> quad_indices = {0, 1, 2, 0, 2, 3};

    GLuint tile_vbo, tile_ibo;
    glGenBuffers(1, &tile_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, tile_vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(quad_verts.size() * sizeof(float)), quad_verts.data(),
                 GL_STATIC_DRAW);
    glGenBuffers(1, &tile_ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, tile_ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(quad_indices.size() * sizeof(uint16_t)),
                 quad_indices.data(), GL_STATIC_DRAW);

    // Create dedicated FBO for map rendering
    GLuint map_fbo;
    glGenFramebuffers(1, &map_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, map_fbo);

    GLuint world_texture_id;
    glGenTextures(1, &world_texture_id);
    glBindTexture(GL_TEXTURE_2D, world_texture_id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, map_width, map_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, world_texture_id, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        logger.error("Map FBO not complete");
    }
    gl_has_errors();

    glViewport(0, 0, map_width, map_height);
    glClearColor(0.f, 0.f, 0.f, 0.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    auto program = shaders.at("map");
    glUseProgram(program);
    glBindBuffer(GL_ARRAY_BUFFER, tile_vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, tile_ibo);
    bind_vertices(program, "inPosition", 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), 0);

    bind_uniform(program, "mapSize", vec2(map_width, map_height));
    for (const auto& tile : instances) {
        bind_texture(program, "mapTexture", tile.texture_id, 0);
        bind_uniform(program, "tileOffset", vec2(tile.dst_pos.x, tile.dst_pos.y));
        bind_uniform(program, "tileSize", vec2(tile.size.x, tile.size.y));
        bind_uniform(program, "srcOffset", vec2(tile.src_pos.x, tile.src_pos.y));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr);
    }

    // Restore default framebuffer and clean up
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &map_fbo);
    glDeleteBuffers(1, &tile_vbo);
    glDeleteBuffers(1, &tile_ibo);

    textures["island"].set_id(world_texture_id);
    return world_texture_id;
}

int RenderSystem::get_window_width() {
    return width;
}

int RenderSystem::get_window_height() {
    return height;
}

void RenderSystem::on_framebuffer_resize(const int new_width, const int new_height) {
    if (new_width <= 0 || new_height <= 0) {
        return;
    }

    pending_width = new_width;
    pending_height = new_height;
    resize_pending = true;
}

void RenderSystem::apply_pending_resize() {
    if (!resize_pending) {
        return;
    }

    resize_pending = false;
    width = pending_width;
    height = pending_height;
    aspect_ratio = static_cast<float>(width) / static_cast<float>(height);
    flat_projection_matrix = ortho(0.f, static_cast<float>(width), 0.f, static_cast<float>(height), -10000.f, 10000.f);

    glViewport(0, 0, width, height);
    gl_create_layer_buffers();
    logger.info("Resized framebuffer to (%d, %d)", width, height);
}

vec2 RenderSystem::get_world_size(vec2 curr_size, float image_aspect_ratio) {
    // If there are no given parameters, use default size loaded from config
    if (curr_size == vec2(-1.f)) {
        curr_size = default_size;
    }

    // Construct the missing parameters (i.e: -1.f) based on aspect ratio
    vec2 size;
    size.x = curr_size.x == -1.f ? curr_size.y * image_aspect_ratio : curr_size.x;
    size.y = curr_size.y == -1.f ? curr_size.x / image_aspect_ratio : curr_size.y;
    return size;
}

void RenderSystem::render_collision_debug() {
    auto* tmap = TiledMap::get_instance();
    const auto tiles = tmap->get_collidable_tile_coords();
    const int tw = tmap->get_tile_width();
    const int th = tmap->get_tile_height();
    const auto map_h = static_cast<float>(tmap->get_map_height_px());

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
    bind_uniform(program, "tileSize", vec2(static_cast<float>(tw), static_cast<float>(th)));
    bind_uniform(program, "debugColor", vec4(1.f, 0.f, 0.f, 0.35f));

    for (const auto& tile : tiles) {
        const float world_x = static_cast<float>(tile.x * tw) + static_cast<float>(tw) * 0.5f;
        const float world_y = map_h - (static_cast<float>(tile.y * th) + static_cast<float>(th) * 0.5f);
        bind_uniform(program, "tileOffset", vec2(world_x, world_y));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr);
    }

    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ibo);
}

vec2 RenderSystem::normalized_to_screen_position(const vec2& normalized_position) const {
    return {normalized_position.x * static_cast<float>(width), normalized_position.y * static_cast<float>(height)};
}

vec2 RenderSystem::get_default_size() {
    return default_size;
}

void RenderSystem::toggle_debug_render() {
    debug_render = !debug_render;
}
